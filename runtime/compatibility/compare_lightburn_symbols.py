"""Compare native entry points using exact-name symbols from matching PDBs."""

from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass
from difflib import SequenceMatcher
import json
from pathlib import Path
import re
from struct import Struct, error as StructError, unpack_from
import subprocess
from uuid import UUID

from check_lightburn import Image, read_profiles, guard_matches


MSF_MAGIC = b"Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0"
DEBUG_ENTRY = Struct("<IIHHIIII")
ABSENT_STREAM = 0xFFFFFFFF
PUBLIC = 0x110E
PROCEDURES = frozenset((0x110F, 0x1110, 0x1146, 0x1147))
DATA_WITNESSES = (
    "?Update@TaperWarpDialog@@QEAAXXZ",
    "??0TaperWarpDialog@@QEAA@PEAVQWidget@@@Z",
    "?qt_static_metacall@MainWindow@@CAXPEAVQObject@@W4Call@QMetaObject@@HPEAPEAX@Z",
)


@dataclass(frozen=True)
class Symbol:
    name: str
    rva: int
    size: int | None
    public: bool


def u16(data, offset):
    return unpack_from("<H", data, offset)[0]


def u32(data, offset):
    return unpack_from("<I", data, offset)[0]


def codeview_identity(image):
    if len(image.directories) <= 6:
        raise ValueError("PE has no debug directory.")
    rva, size = image.directories[6]
    debug = image.read_rva(rva, size)
    if not debug or size % DEBUG_ENTRY.size:
        raise ValueError("PE has an invalid debug directory.")
    identities = set()
    for _, _, _, _, kind, length, _, offset in DEBUG_ENTRY.iter_unpack(debug):
        if kind == 2 and length >= 24 and offset + length <= len(image.data):
            record = image.data[offset:offset + length]
            if record.startswith(b"RSDS"):
                identities.add((UUID(bytes_le=record[4:20]), u32(record, 20)))
    if len(identities) != 1:
        raise ValueError("PE has no unique RSDS identity.")
    return identities.pop()


class Pdb:
    """Read the MSF directory and the CodeView symbol streams used by MSVC."""

    def __init__(self, path, image):
        self.data = path.read_bytes()
        if not self.data.startswith(MSF_MAGIC):
            raise ValueError("Expected an MSF 7.00 PDB.")
        self.block_size, _, block_count, size, _, block_map = unpack_from("<6I", self.data, 32)
        if self.block_size not in (512, 1024, 2048, 4096, 8192, 16384, 32768) or block_count * self.block_size != len(self.data):
            raise ValueError("Invalid MSF block geometry.")
        directory = self.read_blocks(self.data, block_map * self.block_size, size)
        count = u32(directory, 0)
        if count > (len(directory) - 4) // 4:
            raise ValueError("Invalid MSF stream directory.")
        self.sizes = unpack_from(f"<{count}I", directory, 4)
        self.directory = directory
        self.stream_offsets = []
        offset = 4 + 4 * count
        for length in self.sizes:
            self.stream_offsets.append(offset)
            if length != ABSENT_STREAM:
                offset += 4 * self.block_count(length)
        if offset > len(directory):
            raise ValueError("Incomplete MSF stream directory.")

        info = self.stream(1)
        self.identity = (UUID(bytes_le=info[12:28]), u32(info, 8))
        if self.identity != codeview_identity(image):
            raise ValueError("The PDB GUID and age do not match the executable.")
        self.image = image

    def block_count(self, size):
        return (size + self.block_size - 1) // self.block_size

    def read_blocks(self, table, offset, size):
        blocks = unpack_from(f"<{self.block_count(size)}I", table, offset)
        block_size = self.block_size
        if any((block + 1) * block_size > len(self.data) for block in blocks):
            raise ValueError("MSF block referenced outside the file.")
        return b"".join(self.data[block * block_size:(block + 1) * block_size] for block in blocks)[:size]

    def stream(self, index):
        if index >= len(self.sizes) or self.sizes[index] == ABSENT_STREAM:
            return b""
        return self.read_blocks(self.directory, self.stream_offsets[index], self.sizes[index])

    def records(self, data, start=0):
        offset = start
        while offset + 4 <= len(data):
            size, kind = unpack_from("<HH", data, offset)
            end = offset + size + 2
            if size < 2 or end > len(data):
                raise ValueError("Malformed CodeView record.")
            record = data[offset + 4:end]
            offset = end
            if kind == PUBLIC and len(record) >= 10:
                name, segment, relative, length = record[10:], u16(record, 8), u32(record, 4), None
            elif kind in PROCEDURES and len(record) >= 35:
                name, segment, relative, length = record[35:], u16(record, 32), u32(record, 28), u32(record, 12)
            else:
                continue
            if 1 <= segment <= len(self.image.sections):
                section = self.image.sections[segment - 1]
                decoded = name.partition(b"\0")[0].decode("utf-8", "replace")
                if decoded:
                    yield Symbol(decoded, section[0] + relative, length, kind == PUBLIC)

    def symbols(self):
        dbi = self.stream(3)
        yield from self.records(self.stream(u16(dbi, 20)))
        offset = 64
        end = offset + u32(dbi, 24)
        if end > len(dbi):
            raise ValueError("Invalid PDB module directory.")
        while offset + 64 <= end:
            stream_index = u16(dbi, offset + 34)
            size = u32(dbi, offset + 36)
            first = dbi.index(0, offset + 64, end)
            last = dbi.index(0, first + 1, end)
            offset = (last + 4) & ~3
            if size > 4 and stream_index != 0xFFFF:
                yield from self.records(self.stream(stream_index)[:size], 4)


def function_ends(image):
    if len(image.directories) <= 3:
        return {}
    table = image.read_rva(*image.directories[3])
    if not table or len(table) % 12:
        return {}
    return {start: end for start, end, _ in Struct("<III").iter_unpack(table) if start < end}


def compare_bindings(image, reference, image_pdb, reference_pdb, rvas):
    source_symbols = defaultdict(set)
    wanted = set(rvas.values())
    for symbol in reference_pdb.symbols():
        if symbol.rva in wanted:
            source_symbols[symbol.rva].add(symbol)

    names = {s.name for symbols in source_symbols.values() for s in symbols}
    target_symbols = defaultdict(set)
    for symbol in image_pdb.symbols():
        if symbol.name in names:
            target_symbols[symbol.name].add(symbol)

    reference_ends = function_ends(reference)
    target_ends = function_ends(image)
    report = {}
    for binding, old_rva in rvas.items():
        original = source_symbols[old_rva]
        public_candidates = {
            symbol.rva
            for source in original if source.public
            for symbol in target_symbols[source.name] if symbol.public
        }
        candidates = public_candidates or {
            symbol.rva
            for source in original
            for symbol in target_symbols[source.name]
        }
        old_sizes = {s.size for s in original if s.size}
        entry = {
            "reference_rva": hex(old_rva),
            "matching_rvas": [hex(rva) for rva in sorted(candidates)],
            "confirmed_public_name": len(public_candidates) == 1,
            "sampled_names": sorted({s.name for s in original}),
        }
        if len(candidates) == 1:
            new_rva = next(iter(candidates))
            matches = {s for source in original for s in target_symbols[source.name] if s.rva == new_rva}
            sizes = {s.size for s in matches if s.size}
            if not old_sizes and old_rva in reference_ends:
                old_sizes.add(reference_ends[old_rva] - old_rva)
            if not sizes and new_rva in target_ends:
                sizes.add(target_ends[new_rva] - new_rva)
            entry["reference_procedure_sizes"] = sorted(old_sizes)
            entry["target_procedure_sizes"] = sorted(sizes)
            comparable_size = next(iter(old_sizes)) if sizes == old_sizes and len(sizes) == 1 else None
            if comparable_size:
                before = reference.read_rva(old_rva, comparable_size, code_only=True)
                after = image.read_rva(new_rva, comparable_size, code_only=True)
                entry["identical_procedure_bytes"] = before == after if before is not None and after is not None else None
        report[binding] = entry
    return report


def instructions(objdump, path, image, entry, end):
    if not entry < end or end - entry > 0x10000:
        return []
    dump = subprocess.check_output([
        objdump, "-d", "-Mintel", f"--start-address={image.image_base + entry}",
        f"--stop-address={image.image_base + end}", str(path),
    ], text=True, encoding="utf-8", errors="replace")
    result = []
    for line in dump.splitlines():
        columns = line.split("\t", 2)
        if len(columns) < 3:
            continue
        instruction, _, annotation = columns[2].partition("#")
        instruction = instruction.strip()
        if not instruction:
            continue
        annotation = re.search(r"0x[0-9a-f]+", annotation)
        rip_reference = "[rip" in instruction and annotation
        if rip_reference:
            rva = int(annotation[0], 16) - image.image_base
            instruction = re.sub(r"\[rip[+-]0x[0-9a-f]+\]", "[rip+relative]", instruction)
        else:
            rva = None
        instruction = re.sub(r"^(call|j[a-z]+)\s+0x[0-9a-f]+", r"\1 relative", instruction)
        result.append((" ".join(instruction.split()), rva))
    return result


def witness_entries(pdb):
    entries = defaultdict(set)
    for symbol in pdb.symbols():
        if symbol.public and symbol.name in DATA_WITNESSES:
            entries[symbol.name].add(symbol.rva)
    return {name: next(iter(rvas)) for name, rvas in entries.items() if len(rvas) == 1}


def data_witnesses(objdump, image_path, reference_path, image_pdb, reference_pdb, bindings):
    unresolved = {
        int(binding["reference_rva"], 16): name
        for name, binding in bindings.items() if not binding["matching_rvas"]
    }
    evidence = defaultdict(Counter)
    witnesses = defaultdict(set)
    reference_symbols = witness_entries(reference_pdb)
    target_symbols = witness_entries(image_pdb)
    reference_ends = function_ends(reference_pdb.image)
    target_ends = function_ends(image_pdb.image)
    for name in DATA_WITNESSES:
        if name not in reference_symbols or name not in target_symbols:
            continue
        old_start = reference_symbols[name]
        new_start = target_symbols[name]
        before = instructions(objdump, reference_path, reference_pdb.image, old_start, reference_ends.get(old_start, 0))
        after = instructions(objdump, image_path, image_pdb.image, new_start, target_ends.get(new_start, 0))
        match = SequenceMatcher(None, [row[0] for row in before], [row[0] for row in after], autojunk=False)
        for left, right, length in match.get_matching_blocks():
            if length < 5:
                continue
            for offset in range(1, length - 1):
                source_rva, target_rva = before[left + offset][1], after[right + offset][1]
                if source_rva in unresolved and target_rva is not None and target_rva >= 0:
                    field = unresolved[source_rva]
                    evidence[field][target_rva] += 1
                    witnesses[field].add(name)
    return {
        name: {
            "candidates": {hex(rva): count for rva, count in sorted(evidence[name].items())},
            "witness_symbols": sorted(witnesses[name]),
        }
        for name in unresolved.values()
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--objdump", help="Optional GNU objdump for comparing unnamed RIP-relative data references")
    args = parser.parse_args()
    try:
        image = Image(args.executable)
        reference = Image(args.reference)
        profiles = read_profiles()
        profile = profiles.get(reference.digest)
        if not profile or not guard_matches(reference, profile):
            raise ValueError("Reference executable must match an exact runtime profile and guard.")
        image_pdb = Pdb(args.executable.with_suffix(".pdb"), image)
        reference_pdb = Pdb(args.reference.with_suffix(".pdb"), reference)
        result = {
            "reference_version": profile["version"],
            "target_sha256": image.digest,
            "target_pdb_guid": str(image_pdb.identity[0]),
            "target_pdb_age": image_pdb.identity[1],
            "bindings": compare_bindings(image, reference, image_pdb, reference_pdb, profile["rvas"]),
        }
        if args.objdump:
            result["data_reference_candidates"] = data_witnesses(
                args.objdump, args.executable, args.reference, image_pdb, reference_pdb, result["bindings"],
            )
        target_profile = profiles.get(image.digest)
        result["target_profile_checks"] = None
        if target_profile:
            checks = {}
            for name, rva in target_profile["rvas"].items():
                matches = result["bindings"][name]["matching_rvas"]
                if not matches:
                    matches = list(result.get("data_reference_candidates", {}).get(name, {}).get("candidates", {}))
                checks[name] = "unverified" if not matches else "matches_profile" if matches == [hex(rva)] else "review"
            result["target_profile_checks"] = {"guard": guard_matches(image, target_profile), "bindings": checks}
    except (OSError, ValueError, StructError, subprocess.CalledProcessError) as exc:
        parser.exit(1, f"Symbol comparison failed: {exc}\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
