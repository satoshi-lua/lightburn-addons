"""Compare a LightBurn PE with a verified build without loading any binaries."""

import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
from struct import Struct, error as StructError, unpack_from


ROOT = Path(__file__).resolve().parents[2]
AMD64 = 0x8664
EXECUTABLE = 0x20000000
SECTION = Struct("<8s6I2HI")
CODE_SAMPLE_SIZE = 32

# These are sampled entry points, not a complete list of adapter dependencies.
COMMON_ANCHORS = {
    "Taper Warp Tools": ("flatten", "buildPainterPath", "makeGroupShape"),
    "Swap Positions": ("getBounds", "makeUndoMoveShape", "submitUndo"),
}
EXTENDED_VERSION = "2.2.01"
EXTENDED_ANCHORS = {
    "Name + Logo": {"setText": 0x6099C0, "editText": 0x1C38D0, "openFrame": 0xA3FCF0},
    "Rotary Assistant": {"translateRotary": 0xC12BA0, "axisMoving": 0x8C1990},
    "Telegram Notifications": {},
}
# Layout checks compare raw bytes at the existing RVA. They do not resolve pointers or prove ABI compatibility.
TELEGRAM_LAYOUT_ANCHORS = {
    "jczDeviceVtable": 0x13481F8,
    "ezcad3DeviceVtable": 0x1345278,
    "bslDeviceVtable": 0x133F918,
}
QT_EXPORTS = {
    "Qt6Core.dll": ("?inherits@QObject@@QEBA_NPEBD@Z",),
    "Qt6Gui.dll": ("??0QAction@@QEAA@AEBVQString@@PEAVQObject@@@Z",),
    "Qt6Widgets.dll": ("?menuBar@QMainWindow@@QEBAPEAVQMenuBar@@XZ",),
    "Qt6WebEngineCore.dll": (
        "?runJavaScript@QWebEnginePage@@QEAAXAEBVQString@@AEBV?$function@$$A6AXAEBVQVariant@@@Z@std@@@Z",
    ),
    "Qt6WebEngineWidgets.dll": ("?page@QWebEngineView@@QEBAPEAVQWebEnginePage@@XZ",),
}


class Image:
    def __init__(self, path):
        self.data = path.read_bytes()
        self.digest = sha256(self.data).hexdigest()
        if not self.data.startswith(b"MZ"):
            raise ValueError("Expected a Windows PE file.")
        pe_offset = unpack_from("<I", self.data, 0x3C)[0]
        if self.data[pe_offset:pe_offset + 4] != b"PE\0\0":
            raise ValueError("Invalid PE signature.")
        self.machine, section_count = unpack_from("<HH", self.data, pe_offset + 4)
        optional_size = unpack_from("<H", self.data, pe_offset + 20)[0]
        optional = pe_offset + 24
        magic = unpack_from("<H", self.data, optional)[0]
        if self.machine != AMD64 or magic != 0x20B or optional_size < 112:
            raise ValueError(f"Expected Windows x64 PE32+ (machine 0x{self.machine:04x}).")
        self.image_base = unpack_from("<Q", self.data, optional + 24)[0]
        directory_count = unpack_from("<I", self.data, optional + 108)[0]
        directory_count = min(directory_count, (optional_size - 112) // 8)
        self.directories = [
            unpack_from("<II", self.data, optional + 112 + 8 * i)
            for i in range(directory_count)
        ]
        self.sections = []
        for i in range(section_count):
            offset = optional + optional_size + i * SECTION.size
            _, _, rva, size, raw, _, _, _, _, flags = SECTION.unpack_from(self.data, offset)
            if size and raw + size > len(self.data):
                raise ValueError("PE section extends beyond the file.")
            self.sections.append((rva, size, raw, bool(flags & EXECUTABLE)))

    def read_rva(self, rva, size, code_only=False):
        for start, length, raw, is_code in self.sections:
            offset = rva - start
            if 0 <= offset and offset + size <= length and (not code_only or is_code):
                return self.data[raw + offset:raw + offset + size]
        return None

    def code_bytes(self):
        return [self.data[raw:raw + size] for _, size, raw, is_code in self.sections if is_code]

    def named_exports(self):
        if not self.directories or not self.directories[0][0]:
            return set()
        directory = self.read_rva(self.directories[0][0], 40)
        if directory is None:
            raise ValueError("Invalid PE export directory.")
        name_count, names_rva = (unpack_from("<I", directory, offset)[0] for offset in (24, 32))
        names = self.read_rva(names_rva, name_count * 4) if name_count else b""
        if names is None:
            raise ValueError("Invalid PE export name table.")
        result = set()
        for (name_rva,) in Struct("<I").iter_unpack(names):
            for start, length, raw, _ in self.sections:
                offset = name_rva - start
                if 0 <= offset < length:
                    begin = raw + offset
                    end = self.data.find(b"\0", begin, raw + length)
                    if end >= 0:
                        result.add(self.data[begin:end])
                    break
        return result


def read_profiles():
    source = (ROOT / "runtime/compatibility/lightburn_profile.h").read_text(encoding="utf-8")
    struct = source.split("struct Profile {", 1)[1].split("};", 1)[0]
    fields = [
        field.strip()
        for group in re.findall(r"std::uintptr_t\s+([^;]+);", struct)
        for field in group.split(",")
    ]
    entries = re.findall(
        r'\{\s*"([\d.]+)",\s*"([0-9a-f]{64})",\s*(0x[0-9a-f]+),'
        r'\s*\{([^}]+)\},\s*([^}]+)\}',
        source,
    )
    profiles = {}
    for version, digest, update, guard, remaining in entries:
        values = [int(value, 16) for value in re.findall(r"0x[0-9a-f]+", remaining)]
        if not fields or fields[0] != "update" or len(fields) != len(values) + 1:
            raise ValueError("The verifier could not read the runtime profile layout.")
        profiles[digest] = {
            "version": version,
            "rvas": dict(zip(fields, [int(update, 16), *values])),
            "guard": bytes(int(value, 16) for value in re.findall(r"0x[0-9a-f]+", guard)),
        }
    if not profiles:
        raise ValueError("The verifier could not read any runtime profiles.")
    return profiles


def guard_matches(image, profile):
    guard = profile["guard"]
    return bool(guard) and image.read_rva(profile["rvas"]["update"], len(guard), code_only=True) == guard


def compare_sample(target, reference, code_sections, rva):
    sample = reference.read_rva(rva, CODE_SAMPLE_SIZE, code_only=True)
    if sample is None:
        return "baseline_unavailable"
    if target.read_rva(rva, len(sample), code_only=True) == sample:
        return "same_rva"
    matches = 0
    for section in code_sections:
        first = section.find(sample)
        if first != -1:
            matches += 1
            if matches > 1 or section.find(sample, first + 1) != -1:
                return "ambiguous_elsewhere"
    return "one_exact_match_elsewhere" if matches else "no_exact_sample"


def check_qt(directory, reference_dir):
    result = {}
    for dll, symbols in QT_EXPORTS.items():
        path = directory / dll
        if not path.is_file():
            result[dll] = {"status": "file_missing"}
            continue
        try:
            image = Image(path)
            exports = image.named_exports()
            missing = [symbol for symbol in symbols if symbol.encode("ascii") not in exports]
            check = {"status": "sample_missing" if missing else "sample_present", "missing_exports": missing}
            if reference_dir is not None and (reference_dir / dll).is_file():
                check["identical_to_reference"] = sha256((reference_dir / dll).read_bytes()).hexdigest() == image.digest
            result[dll] = check
        except (OSError, ValueError, StructError):
            result[dll] = {"status": "unreadable_x64_pe"}
    return result


def analyze(target_path, reference_path):
    profiles = read_profiles()
    target = Image(target_path)
    profile = profiles.get(target.digest)
    target_guard = guard_matches(target, profile) if profile else None
    if profile and not target_guard:
        raise ValueError("The target hash matched a profile but its recorded guard did not.")
    report = {
        "target_sha256": target.digest,
        "runtime_profile": profile["version"] if profile else None,
        "launcher_eligible": bool(profile),
        "reference_profile": None,
        "reference_guard_at_same_rva": None,
        "addons": {},
        "qt": check_qt(target_path.parent, reference_path.parent if reference_path else None),
    }
    baseline = None
    telegram_layout = {}
    anchors = {name: {} for name in COMMON_ANCHORS | EXTENDED_ANCHORS}
    if reference_path:
        baseline = Image(reference_path)
        baseline_profile = profiles.get(baseline.digest)
        if not baseline_profile or not guard_matches(baseline, baseline_profile):
            raise ValueError("The reference must match an exact runtime profile and guard.")
        report["reference_profile"] = baseline_profile["version"]
        report["reference_guard_at_same_rva"] = guard_matches(target, baseline_profile)
        for name, fields in COMMON_ANCHORS.items():
            anchors[name] = {field: baseline_profile["rvas"][field] for field in fields}
        if baseline_profile["version"] == EXTENDED_VERSION:
            anchors.update(EXTENDED_ANCHORS)
            for field, rva in TELEGRAM_LAYOUT_ANCHORS.items():
                original = baseline.read_rva(rva, CODE_SAMPLE_SIZE)
                current = target.read_rva(rva, CODE_SAMPLE_SIZE)
                telegram_layout[field] = (
                    "unavailable" if original is None or current is None else
                    "same_rva" if original == current else "different_at_same_rva"
                )

    sections = target.code_bytes() if baseline else []
    for name, samples in anchors.items():
        eligible = bool(profile and (name in COMMON_ANCHORS or profile["version"] == EXTENDED_VERSION))
        report["addons"][name] = {
            "profile_enabled": eligible,
            "native_entry_samples": {
                field: compare_sample(target, baseline, sections, rva) for field, rva in samples.items()
            },
        }
    report["addons"]["Telegram Notifications"].update(
        native_layout_samples=telegram_layout,
        connection_test_profile_enabled=bool(profile),
    )
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path, help="Path to an installed or extracted LightBurn.exe")
    parser.add_argument("--reference", type=Path, help="Optional exact-match LightBurn.exe baseline")
    args = parser.parse_args()
    try:
        report = analyze(args.executable, args.reference)
    except (OSError, ValueError, StructError) as exc:
        parser.exit(1, f"Compatibility check failed: {exc}\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
