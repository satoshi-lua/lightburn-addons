#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace lightburn {

inline constexpr wchar_t bridgeName[] = L"native_bridge_v0729.dll";
inline constexpr char packageVersion[] = "0.7.29";
inline constexpr wchar_t startupErrorSuffix[] = L"-0701.error";

struct Profile {
    const char* version;
    const char* sha256;
    std::uintptr_t update;
    std::array<unsigned char, 11> updatePrologue;

    std::uintptr_t editorContext, coordinateMode, unitScale, unitSuffix;
    std::uintptr_t allocate, releaseList, flatten, limitPrimLength, buildPainterPath, computeBounds;
    std::uintptr_t undoManager, makeUndoGroup, addUndoNode, makeUndoAddShapes;
    std::uintptr_t makeUndoSelection, makeUndoDeleteShapes, submitUndo, rollbackUndo, sendEvent;
    std::uintptr_t projectPointer, getLayer, getCutSetting, isToolLayer;
    std::uintptr_t createRect, deleteOneShape, containsShape, computeRectBounds, getBounds, clearSelection, addSelection;
    std::uintptr_t sendEventWithData;
    std::uintptr_t updateToolSelection;
    std::uintptr_t makeUndoMoveShape;
    std::uintptr_t cutSettingIsFilled, cutSettingIsCut;
    std::uintptr_t makeGroupShape, appendGroupShape, computeGroupBounds, appendShapeList;
};

inline constexpr Profile profiles[] = {
    {
        "2.1.04", "68a80dabab4b05c3773a231d3aaaa0adf64df61b4bee2aeced6fa369b0ef149b",
        0x6834c0, {0x48, 0x8b, 0xc4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18},
        0x1948bb0, 0x1948e28, 0x194935c, 0x1949368,
        0xcce530, 0x1f3b0, 0x2f36f0, 0x3043b0, 0x2e28c0, 0x2eb8d0,
        0x19493c8, 0x99530, 0x20570, 0x918a0, 0x92b50, 0x97730, 0xa06d0, 0xae370, 0x29480,
        0x1948e20, 0x328380, 0x3281c0, 0x4ce0d0,
        0x97000, 0x978e0, 0x2650c0, 0x2ebed0, 0x2f77a0, 0x23230, 0x204c0,
        0x294d0,
        0x4e9990,
        0x9aad0,
        0x4cdea0, 0x4cde10,
        0x2d9b70, 0x2dd1b0, 0x2eb570, 0x83990,
    },
    {
        "2.2.00", "ad094c3c6ab5c0a315e0dd1eb6b587619b87e037de11b1385c1248411f71ce89",
        0xae7430, {0x48, 0x8b, 0xc4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55},
        0x1f5d590, 0x1f5d818, 0x1f5dd4c, 0x1f5dd58,
        0x11c14f0, 0xeda70, 0x5ed5e0, 0x5fe9f0, 0x5dba60, 0x5e4760,
        0x1f5ddb8, 0x1c36f0, 0x1189a0, 0x1bd560, 0x1be390, 0x1c1cc0, 0x1ca640, 0x1d8340, 0x122370,
        0x1f5d810, 0x62bee0, 0x62b4d0, 0x858040,
        0x1c13a0, 0x1c1e30, 0x5336d0, 0x5e4d60, 0x5f1300, 0x11bb80, 0x1188e0,
        0x1223c0,
        0x8776c0,
        0x1c4a80,
        0x857ef0, 0x857eb0,
        0x5d1dc0, 0x5d5230, 0x5e43a0, 0x68f370,
    },
    {
        "2.2.01", "1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b",
        0xaf5940, {0x48, 0x8b, 0xc4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55},
        0x1f73f50, 0x1f741d8, 0x1f7470c, 0x1f74718,
        0x11d0890, 0xedff0, 0x5ef750, 0x600b60, 0x5ddbd0, 0x5e68d0,
        0x1f74778, 0x1c3c70, 0x118f20, 0x1bdae0, 0x1be910, 0x1c2240, 0x1cabc0, 0x1d88c0, 0x1228f0,
        0x1f741d0, 0x62db20, 0x62d110, 0x85dc30,
        0x1c1920, 0x1c23b0, 0x5357b0, 0x5e6ed0, 0x5f3470, 0x11c100, 0x118e60,
        0x122940,
        0x87d2b0,
        0x1c5000,
        0x85dae0, 0x85daa0,
        0x5d3f30, 0x5d73a0, 0x5e6510, 0x690170,
    },
    {
        "2.2.02", "bf22bcfdc4f5a46b64345e25c347eb88d75c6e900a0c334083c0441e2b67a443",
        0xb20f40, {0x48, 0x8b, 0xc4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55},
        0x1fb4d50, 0x1fb4fd8, 0x1fb550c, 0x1fb5518,
        0x1200d80, 0xeeb50, 0x5f5840, 0x6068d0, 0x5e38d0, 0x5ec620,
        0x1fb5578, 0x1c50c0, 0x11a4c0, 0x1beda0, 0x1bfd40, 0x1c3610, 0x1cc170, 0x1d9d50, 0x123990,
        0x1fb4fd0, 0x633af0, 0x6330e0, 0x86a930,
        0x1c2df0, 0x1c3790, 0x53a530, 0x5ecc20, 0x5f96f0, 0x11d1a0, 0x11a410,
        0x1239e0,
        0x88a8e0,
        0x1c6470,
        0x86a7e0, 0x86a7a0,
        0x5d9da0, 0x5dd0b0, 0x5ec270, 0x6983c0,
    },
};

inline constexpr const Profile* findProfile(std::string_view sha256) {
    for (const auto& profile : profiles)
        if (sha256 == profile.sha256) return &profile;
    return nullptr;
}

}
