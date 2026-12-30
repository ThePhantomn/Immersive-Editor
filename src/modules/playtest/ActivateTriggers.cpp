#include "core/SettingManager.hpp"
#include "modules/level-effects/ShowGlitter.hpp"
#include "util/Editor.hpp"
#include "util/ObjectIDs.hpp"

#include <Geode/Enums.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/EffectGameObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/Geode.hpp>
using namespace geode::prelude;

class $modify(GameObject) {
    $register_hooks("activate-triggers");

    $override
    void customSetup() {
        // ⏺️ prevent some triggers not activating in editor

        GameObject::customSetup();

        if (m_isTrigger) {
            m_activateTriggerInEditor = true;
        }
    }
};

class $modify(EffectGameObject) {
    $register_hooks("activate-triggers");

    $override
    void triggerObject(GJBaseGameLayer* gameLayer, int p1, std::vector<int> const* p2) {
        // ⏺️ activate ghost effect triggers
        // ⏺️ activate bg effect triggers

        if (!ie::inEditor()) {
            EffectGameObject::triggerObject(gameLayer, p1, p2);
            return;
        }

        switch (m_objectID) {
            case ie::object::EnableGhostTrailTrigger:
                gameLayer->m_player1->toggleGhostEffect(GhostType::Enabled);
                if (gameLayer->m_gameState.m_isDualMode) {
                    gameLayer->m_player2->toggleGhostEffect(GhostType::Enabled);
                }
                break;
            case ie::object::DisableGhostTrailTrigger:
                gameLayer->m_player1->toggleGhostEffect(GhostType::Disabled);
                if (gameLayer->m_gameState.m_isDualMode) {
                    gameLayer->m_player2->toggleGhostEffect(GhostType::Disabled);
                }
                break;
            case ie::object::EnableBGEffectTrigger:
                toggleBGEffectVisibility(true);
                break;
            case ie::object::DisableBGEffectTrigger:
                toggleBGEffectVisibility(false);
                break;
            default:
                EffectGameObject::triggerObject(gameLayer, p1, p2);
                break;
        }
    }
};

void toggleEditorGroundVisibility(GJBaseGameLayer* bgl, bool visible) {
    bgl->m_groundLayer->toggleVisible02(visible);
    bgl->m_groundLayer2->toggleVisible02(visible);
}

void toggleEditorMGVisibility(GJBaseGameLayer* bgl, bool visible) {
    if (!bgl->m_middleground) return;
    bgl->m_middleground->toggleVisible02(visible);
}

class $modify(GJBaseGameLayer) {
    $register_hooks("activate-triggers");

    $override
    void processOptionsTrigger(GameOptionsTrigger* object) {
        // ⏺️ enable hide ground/mg option in options trigger

        GJBaseGameLayer::processOptionsTrigger(object);
        if (!ie::inEditor()) return;

        if (object->m_hideGround != GameOptionsSetting::Disabled) {
            toggleEditorGroundVisibility(this, object->m_hideGround != GameOptionsSetting::On);
        }
        if (object->m_hideMG != GameOptionsSetting::Disabled) {
            toggleEditorGroundVisibility(this, object->m_hideMG != GameOptionsSetting::On);
        }
    }
};
