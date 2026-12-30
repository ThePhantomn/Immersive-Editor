#pragma once

#define GEODE_DEFINE_EVENT_EXPORTS
#include <Selection.hpp>

namespace ie {
    std::vector<GameObject*> objectsInSections(LevelEditorLayer* lel, const cocos2d::CCRect& rect);
    std::vector<GameObject*> objectsAtPosition(LevelEditorLayer* lel, const cocos2d::CCPoint& position, bool selecting);
    GameObject* objectAtPosition(LevelEditorLayer* lel, const cocos2d::CCPoint& position, bool selecting);
}
