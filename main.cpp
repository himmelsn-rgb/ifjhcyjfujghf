#include <cmath>
#include "beatsaber-hook/shared/hooking.hpp"
#include "scotland2/shared/modloader.h"
#include "paper2_scotland2/shared/logger.hpp"

#include "GlobalNamespace/ColorManager.hpp"
#include "GlobalNamespace/ColorNoteVisuals.hpp"
#include "GlobalNamespace/ColorType.hpp"
#include "GlobalNamespace/MaterialPropertyBlockController.hpp"
#include "GlobalNamespace/NoteController.hpp"
#include "GlobalNamespace/NoteData.hpp"
#include "GlobalNamespace/Saber.hpp"
#include "GlobalNamespace/SaberModelController.hpp"
#include "GlobalNamespace/SaberTrail.hpp"
#include "GlobalNamespace/SaberType.hpp"
#include "GlobalNamespace/SetSaberFakeGlowColor.hpp"
#include "GlobalNamespace/SetSaberGlowColor.hpp"
#include "UnityEngine/Color.hpp"
#include "UnityEngine/Component.hpp"
#include "UnityEngine/MaterialPropertyBlock.hpp"
#include "UnityEngine/Shader.hpp"
#include "UnityEngine/Time.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/Vector3.hpp"

// ===== EDIT THESE =====
static const bool kRainbow = true;
static const bool kLightsaber = true;
static const float kRainbowSpeed = 0.25f;  // color cycles per second
static const float kThickness = 1.5f;      // blade thickness in lightsaber style
// Used when kRainbow is false
static const UnityEngine::Color kLeft  {0.60f, 0.00f, 1.00f, 1.0f};
static const UnityEngine::Color kRight {0.00f, 1.00f, 0.50f, 1.0f};
// ======================

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};
static constexpr auto Log = Paper::ConstLoggerContext(MOD_ID);

static UnityEngine::Color CurrentColor(GlobalNamespace::SaberType type) {
    bool left = type == GlobalNamespace::SaberType::SaberA;
    if (!kRainbow) return left ? kLeft : kRight;
    float hue = std::fmod(UnityEngine::Time::get_time() * kRainbowSpeed + (left ? 0.0f : 0.5f), 1.0f);
    return UnityEngine::Color::HSVToRGB(hue, 1.0f, 1.0f);
}

MAKE_HOOK_MATCH(SaberColor, &GlobalNamespace::ColorManager::ColorForSaberType,
                UnityEngine::Color, GlobalNamespace::ColorManager* self,
                GlobalNamespace::SaberType type) {
    return CurrentColor(type);
}

MAKE_HOOK_MATCH(NoteUpdate, &GlobalNamespace::NoteController::ManualUpdate,
                void, GlobalNamespace::NoteController* self) {
    NoteUpdate(self);
    auto data = self->get_noteData();
    auto visuals = self->GetComponent<GlobalNamespace::ColorNoteVisuals*>();
    if (!data || !visuals) return;
    auto colorType = data->get_colorType();
    bool left = colorType == GlobalNamespace::ColorType::ColorA;
    if (!left && colorType != GlobalNamespace::ColorType::ColorB) return;

    auto color = CurrentColor(left ? GlobalNamespace::SaberType::SaberA
                                   : GlobalNamespace::SaberType::SaberB);
    color.a = visuals->_defaultColorAlpha;
    static int colorId = UnityEngine::Shader::PropertyToID("_Color");
    for (auto block : visuals->_materialPropertyBlockControllers) {
        if (!block) continue;
        block->get_materialPropertyBlock()->SetColor(colorId, color);
        block->ApplyChanges();
    }
}

MAKE_HOOK_MATCH(ModelInit, &GlobalNamespace::SaberModelController::Init,
                void, GlobalNamespace::SaberModelController* self,
                UnityEngine::Transform* parent, GlobalNamespace::Saber* saber,
                UnityEngine::Color trailTintColor, StringW modelName) {
    ModelInit(self, parent, saber, trailTintColor, modelName);
    if (kLightsaber) {
        self->get_transform()->set_localScale(UnityEngine::Vector3(kThickness, kThickness, 1.0f));
    }
}

MAKE_HOOK_MATCH(TrailSetup, &GlobalNamespace::SaberTrail::Setup,
                void, GlobalNamespace::SaberTrail* self, UnityEngine::Color color,
                GlobalNamespace::IBladeMovementData* movementData,
                GlobalNamespace::SaberType saberType) {
    self->_trailDuration = kLightsaber ? 0.15f : 0.8f;
    TrailSetup(self, color, movementData, saberType);
}

MAKE_HOOK_MATCH(TrailUpdate, &GlobalNamespace::SaberTrail::LateUpdate,
                void, GlobalNamespace::SaberTrail* self) {
    if (kRainbow) {
        self->_color = CurrentColor(self->_saberType);
        auto controller = self->GetComponentInParent<GlobalNamespace::SaberModelController*>();
        if (controller) {
            for (auto glow : controller->_setSaberGlowColors) {
                if (glow) glow->SetColors();
            }
            for (auto glow : controller->_setSaberFakeGlowColors) {
                if (glow) glow->SetColors();
            }
        }
    }
    TrailUpdate(self);
}

extern "C" __attribute__((visibility("default"))) void setup(CModInfo* info) noexcept {
    *info = modInfo.to_c();
    Paper::Logger::RegisterFileContextId(Log.tag);
}

extern "C" __attribute__((visibility("default"))) void late_load() noexcept {
    INSTALL_HOOK(Log, SaberColor);
    INSTALL_HOOK(Log, NoteUpdate);
    INSTALL_HOOK(Log, ModelInit);
    INSTALL_HOOK(Log, TrailSetup);
    INSTALL_HOOK(Log, TrailUpdate);
    Log.info("SaberStyle loaded");
}
