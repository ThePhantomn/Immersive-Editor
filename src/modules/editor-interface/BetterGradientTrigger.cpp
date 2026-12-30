#include "core/SettingManager.hpp"
#include "core/UpdateVisibility.hpp"
#include "util/Editor.hpp"
#include "util/ObjectIDs.hpp"

#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/utils/VMTHookManager.hpp>

#include <Geode/Geode.hpp>
using namespace geode::prelude;

$bind_setting(g_betterGradientTrigger, "better-gradient-trigger");

// vmthookmanager is broken in 2.2091, so i have to do this instead

class BetterGradientTriggerObject : public GradientTriggerObject {
    Ref<CCLayerGradient> m_gradient;

    bool init() override {
        if (!EnhancedGameObject::init("edit_eGradientBtn_001.png"_spr)) return false;

        m_classType = GameObjectClassType::Effect;
        m_triggerTargetColor = { 255, 255, 255 };
        m_duration = 0.5f;
        m_legacyHSV = true;
        m_blendingLayer = 1;

        // the custom trigger icon and cclayergradient dont work with batch nodes
        m_addToNodeContainer = true;

        return true;
    }

    void customSetup() override {
        EffectGameObject::customSetup();

        ccColor4B defaultColor = { 255, 255, 255, 255 };
        auto gradient = CCLayerGradient::create(defaultColor, defaultColor, { 1.f, 0.f });

        gradient->setContentSize({ 17.3f, 17.3f });
        gradient->ignoreAnchorPointForPosition(false);
        gradient->setZOrder(-1);

        addChildAtPosition(gradient, Anchor::Center, { 0.f, -5.25f });
        m_gradient = gradient;
    }

    void setObjectColor(const ccColor3B& color) override {
        if (!m_isSelected) setColor({ 255, 255, 255 });

        m_gradient->setStartColor(color);
    }

    void setChildColor(const ccColor3B& color) override {
        m_gradient->setEndColor(color);
    }

    void setOpacity(unsigned char) override {
        bool isObjectLayerVisible = ie::isObjectLayerVisible(this, LevelEditorLayer::get());
        float opacityMod = isObjectLayerVisible ? 1.f : (50.f / 255.f);

        CCSprite::setOpacity(isObjectLayerVisible ? 255 : 50);
        m_gradient->setStartOpacity(m_baseColor->m_opacity * 255.f * opacityMod);
        m_gradient->setEndOpacity(m_detailColor->m_opacity * 255.f * opacityMod);

        m_colorSprite->setVisible(false);
    }

    void selectObject(ccColor3B color) override {
        GameObject::selectObject(color);

        setColor(color);
        setChildColor(color);
    }

public:
    static BetterGradientTriggerObject* create() {
        auto object = new BetterGradientTriggerObject;
        if (object->init()) {
            object->autorelease();
            return object;
        }
        delete object;
        return nullptr;
    }

    void updateGradientBlendMode() {
        if (!m_gradient) return;

        switch (m_blendingMode) {
            case 0: // normal
                m_gradient->setBlendFunc({ GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA });
                break;
            case 1: // additive
                m_gradient->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
                break;
            case 2: // multiply
                m_gradient->setBlendFunc({ GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA });
                break;
            case 3: // invert
                m_gradient->setBlendFunc({ GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_COLOR });
                break;
        }

        m_gradient->setShouldPremultiply(m_blendingMode == 2 || m_blendingMode == 3);
    }
};

class $modify(GameObject) {
    $override
    static GameObject* createWithKey(int key) {
        // ⏺️ use custom gradient trigger object

        if (!ie::object::isGradientTrigger(key)) {
            return GameObject::createWithKey(key);
        }

        auto object = BetterGradientTriggerObject::create();
        if (!object) return nullptr;

        object->m_objectID = key;
        // idk what this does i'm just copying it from original
        if (object->m_unk390 == 7) object->m_unk390 = static_cast<int>(object->m_objectType);
        return object;
    }
};

class $modify(GJBaseGameLayer) {
    $register_hooks("better-gradient-trigger");

    $override
    void updateGradientLayers() {
        // ⏺️ hide gradients with preview mode disabled

        if (!ie::inEditor()) {
            GJBaseGameLayer::updateGradientLayers();
            return;
        }

        auto lel = modify_cast<LevelEditorLayer*>(this);
        if (!lel->m_previewMode) return;

        recolorSelectedGradients();
        GJBaseGameLayer::updateGradientLayers();
    }

    void recolorSelectedGradients() {
        if (auto object = EditorUI::get()->m_selectedObject) {
            if (!ie::object::isGradientTrigger(object)) return;

            auto trigger = static_cast<GradientTriggerObject*>(object);
            auto gradient = static_cast<GJGradientLayer*>(
                m_gradientLayers->objectForKey(trigger->m_gradientID)
            );

            if (!gradient) return;

            auto color = object->getColor();
            gradient->setStartColor(color);
            gradient->setEndColor(color);

            return;
        }

        for (const auto& object : CCArrayExt<GameObject*>(EditorUI::get()->m_selectedObjects)) {
            if (!ie::object::isGradientTrigger(object)) return;

            auto trigger = static_cast<GradientTriggerObject*>(object);
            auto gradient = static_cast<GJGradientLayer*>(
                m_gradientLayers->objectForKey(trigger->m_gradientID)
            );

            if (!gradient) continue;

            auto color = object->getColor();
            gradient->setStartColor(color);
            gradient->setEndColor(color);
        }
    }
};

void ie::updateGradientTrigger(GameObject* object) {
    if (!g_betterGradientTrigger || !ie::object::isGradientTrigger(object)) return;

    static_cast<BetterGradientTriggerObject*>(object)->updateGradientBlendMode();
}
