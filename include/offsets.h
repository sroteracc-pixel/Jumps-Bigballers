#pragma once
// ============================================================
//  Jxmps Big Ballers Menu — IL2CPP Offsets
//  Game: Big Ballers Basketball (com.dogelabs.bigballersbasketball)
//  Dump: CPPSpy global-metadata v39
//  Build: FILL_BUILD_ID_HERE
//  All values are RVAs relative to libil2cpp.so base.
//  UNSET = not yet confirmed in this build.
// ============================================================

#include <cstdint>

namespace Offsets {

constexpr uintptr_t UNSET = 0xDEAD;

// ---- HandManager ----
namespace HandManager {
    // Fields
    constexpr uintptr_t HandL       = 0x20;  // Transform
    constexpr uintptr_t HandR       = 0x28;  // Transform
    constexpr uintptr_t HandModelL  = 0x30;  // GameObject
    constexpr uintptr_t HandModelR  = 0x38;  // GameObject
    constexpr uintptr_t pointerL    = 0x78;  // GameObject
    constexpr uintptr_t pointerR    = 0x80;  // GameObject
    constexpr uintptr_t GrabberL    = 0x88;  // Grabber
    constexpr uintptr_t GrabberR    = 0x90;  // Grabber
    // Static Instance — resolved at runtime via il2cpp_class_get_static_field_data
}

// ---- HeightController ----
namespace HeightController {
    constexpr uintptr_t playerHeight          = 0x20;
    constexpr uintptr_t TruePlayerHeight      = 0x24;
    constexpr uintptr_t floorLevel            = 0x28;
    constexpr uintptr_t _characterController  = 0x50;
    constexpr uintptr_t _maxReachFromHead     = 0x58;
    // Static Instance
}

// ---- BallController ----
namespace BallController {
    // Static Instance — resolved at runtime
    // Methods (RVAs from dump)
    constexpr uintptr_t get_GrabbableBallsNC = UNSET; // need to match from dump
}

// ---- NCNetworkPlayer ----
namespace NCNetworkPlayer {
    // Methods
    constexpr uintptr_t GetPlayerData = UNSET;
}

// ---- NCNetworkPlayerData ----
namespace NCNetworkPlayerData {
    constexpr uintptr_t isPlayer       = UNSET;
    constexpr uintptr_t isLocalPlayer  = UNSET;
    constexpr uintptr_t HeadTrack      = UNSET;
}

// ---- PlayerSync ----
namespace PlayerSync {
    constexpr uintptr_t get_itemBannerTitle = UNSET;
}

// ---- ScoreZone ----
namespace ScoreZone {
    constexpr uintptr_t _boxCollider = UNSET;
}

// ---- IAPItemSO ----
namespace IAPItemSO {
    constexpr uintptr_t Type = UNSET; // IAPItemType enum field
    constexpr uintptr_t SKU  = UNSET;
}

// ---- DLIAPManager ----
namespace DLIAPManager {
    // Static Instance
    constexpr uintptr_t GetItemBySKU = UNSET;
}

// ---- BBProgressionManager ----
namespace BBProgressionManager {
    // Methods
    constexpr uintptr_t AddXP = UNSET;
}

// ---- CompetitiveGameSync ----
namespace CompetitiveGameSync {
    // scoring methods
}

// ---- HoopCenterPoint ----
namespace HoopCenterPoint {
    // Available in BBBAssembly.dll
}

// ---- VFXEvent / VFXSync ----
namespace VFXEvent {
    // VFX triggering
}

// ---- GrabbableSync ----
namespace GrabbableSync {
    // ball ownership
}

// ---- Key Method RVAs ----
// HandManager
constexpr uintptr_t HandManager_Awake          = 0x3130684;
constexpr uintptr_t HandManager_Start          = 0x31307AC;
constexpr uintptr_t HandManager_Update         = 0x31308A4;
constexpr uintptr_t HandManager_LateUpdate     = 0x31309E4;

// HeightController
constexpr uintptr_t HeightController_ClampHeight = 0x3131B30;
constexpr uintptr_t HeightController_Start       = 0x3131BB8;
constexpr uintptr_t HeightController_Update      = 0x3131C80;

} // namespace Offsets
