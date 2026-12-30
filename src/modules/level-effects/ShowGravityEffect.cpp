#include "core/SettingManager.hpp"
#include "util/Editor.hpp"

#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
// #include <Geode/modify/PlayerObject.hpp>

#include <Geode/Geode.hpp>
using namespace geode::prelude;

class $modify(SGELevelEditorLayer, LevelEditorLayer) {
    struct Fields {
        std::vector<Ref<GravityEffectSprite>> gravityEffects;
        int activeGravityEffects = 0;
        int gravityEffectIndex = 0;
    };

    void playEditorGravityEffect(bool upsideDown) {
        bool disabledGravityEffects = GameManager::get()->getGameVariable("0072");
        if (GameManager::get()->m_performanceMode || disabledGravityEffects) return;

        int totalGravityEffects = m_fields->gravityEffects.size();
        if (m_fields->activeGravityEffects >= totalGravityEffects) return;

        auto effect = m_fields->gravityEffects[m_fields->gravityEffectIndex];

        m_fields->gravityEffectIndex++;
        m_fields->gravityEffectIndex %= totalGravityEffects;

        m_fields->activeGravityEffects++;

        bool sideways = m_player1->m_isSideways;

        CCSize winSize = CCDirector::get()->getWinSize();
        CCPoint bottom, top;

        if (sideways) {
            top = ccp(-95.f, winSize.height * 0.5f);
            bottom = ccp(winSize.width + 95.f, winSize.height * 0.5f);
        } else {
            top = ccp(winSize.width * 0.5f, winSize.height + 95.f);
            bottom = ccp(winSize.width * 0.5f, -95.f);
        }

        CCPoint startPos = upsideDown ? bottom : top;
        CCPoint endPos = upsideDown ? top : bottom;

        effect->setPosition(startPos);
        effect->setRotation(sideways ? 90.f : 0.f);
        effect->setFlipY(!upsideDown);
        effect->setVisible(true);

        effect->updateSpritesColor(upsideDown ? ccc3(255, 255, 0) : ccc3(0, 255, 255));

        addChild(effect);

        effect->runAction(
            CCSequence::create(
                CCMoveTo::create(0.4f, endPos),
                CallFuncExt::create([this, effect] {
                    m_fields->activeGravityEffects--;

                    effect->setVisible(false);
                    effect->removeFromParent();
                }),
                nullptr
            )
        );
    }
};

void playEditorGravityEffect(LevelEditorLayer* lel, bool upsideDown) {
    static_cast<SGELevelEditorLayer*>(lel)->playEditorGravityEffect(upsideDown);
}

class $modify(GJBaseGameLayer) {
    $register_hooks("show-gravity-effect");

    $override
    void flipGravity(PlayerObject* player, bool flip, bool noEffects) {
        // the playGravityEffect calls are scattered everywhere so
        // this may not be 100% accurate, but it's way simpler

        bool sameFlip = player->m_isUpsideDown == flip;
        GJBaseGameLayer::flipGravity(player, flip, noEffects);
        if (
            !ie::inEditor() ||
            sameFlip ||
            (player->m_lastActivatedPortal && player->m_lastActivatedPortal->m_hasNoEffects)
        ) return;

        playEditorGravityEffect(modify_cast<LevelEditorLayer*>(this), flip);
    }
};

$on_enable("show-gravity-effect") {
    LevelEditorLayer* lel = ctx.m_lel;
    auto& gravityEffects = static_cast<SGELevelEditorLayer*>(lel)->m_fields->gravityEffects;

    gravityEffects.reserve(4);

    for (int i = 0; i < 4; i++) {
        gravityEffects.push_back(GravityEffectSprite::create());
    }
}

$on_disable("show-gravity-effect") {
    LevelEditorLayer* lel = ctx.m_lel;
    auto& gravityEffects = static_cast<SGELevelEditorLayer*>(lel)->m_fields->gravityEffects;

    for (auto& effect : gravityEffects) {
        effect->removeFromParent();
    }

    gravityEffects.clear();
}
