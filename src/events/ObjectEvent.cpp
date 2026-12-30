#include "ObjectEvent.hpp"

#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>

#include <Geode/Geode.hpp>
using namespace geode::prelude;

static bool s_ignoreSpecial = false;

class $modify(LevelEditorLayer) {
    $override
    void addSpecial(GameObject* object) {
        LevelEditorLayer::addSpecial(object);
        if (s_ignoreSpecial) return;

        queueInMainThread([object = Ref(object)] {
            ObjectEvent().send(object, true);
        });
    }

    $override
    void removeSpecial(GameObject* object) {
        LevelEditorLayer::removeSpecial(object);
        if (s_ignoreSpecial) return;

        queueInMainThread([object = Ref(object)] {
            ObjectEvent().send(object, false);
        });
    }
};

class $modify(EditorUI) {
    $override
    void createLoop() {
        s_ignoreSpecial = true;
        EditorUI::createLoop();
        s_ignoreSpecial = false;
    }

    $override
    void createNewKeyframeAnim() {
        s_ignoreSpecial = true;
        EditorUI::createNewKeyframeAnim();
        s_ignoreSpecial = false;
    }
};
