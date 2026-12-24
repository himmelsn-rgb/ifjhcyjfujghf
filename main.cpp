#include "beatsaber-hook/shared/hooking.hpp"
#include "scotland2/shared/modloader.h"
#include "paper2_scotland2/shared/logger.hpp"

#include "GlobalNamespace/ColorManager.hpp"
#include "GlobalNamespace/SaberTrail.hpp"
#include "GlobalNamespace/SaberType.hpp"
#include "UnityEngine/Color.hpp"

// ===== EDIT THESE =====
// Colors are red, green, blue, alpha from 0 to 1
static const UnityEngine::Color kLeft  {0.60f, 0.00f, 1.00f, 1.0f};  // purple
static const UnityEngine::Color kRight {0.00f, 1.00f, 0.50f, 1.0f};  // mint
// Trail length in seconds (the game's usual value is about 0.4)
static const float kTrailSeconds = 0.8f;
// ======================

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};
static constexpr auto Log = Paper::ConstLoggerContext(MOD_ID);

MAKE_HOOK_MATCH(SaberColor, &GlobalNamespace::ColorManager::ColorForSaberType,
                UnityEngine::Color, GlobalNamespace::ColorManager* self,
                GlobalNamespace::SaberType type) {
    return type == GlobalNamespace::SaberType::SaberA ? kLeft : kRight;
}

MAKE_HOOK_MATCH(TrailSetup, &GlobalNamespace::SaberTrail::Setup,
                void, GlobalNamespace::SaberTrail* self, UnityEngine::Color color,
                GlobalNamespace::IBladeMovementData* movementData,
                GlobalNamespace::SaberType saberType) {
    self->_trailDuration = kTrailSeconds;
    TrailSetup(self, color, movementData, saberType);
}

extern "C" __attribute__((visibility("default"))) void setup(CModInfo* info) noexcept {
    *info = modInfo.to_c();
    Paper::Logger::RegisterFileContextId(Log.tag);
}

extern "C" __attribute__((visibility("default"))) void late_load() noexcept {
    INSTALL_HOOK(Log, SaberColor);
    INSTALL_HOOK(Log, TrailSetup);
    Log.info("SaberStyle loaded");
}
