#pragma once

#include <Geode/binding/LevelEditorLayer.hpp>

namespace ie {
    bool isAmazon();
    bool inEditor();

    bool isEditorTopLevel(LevelEditorLayer* lel);
    bool isObjectLayerVisible(GameObject* object, LevelEditorLayer* lel);
    bool isObjectLayerSelectable(GameObject* object, LevelEditorLayer* lel);
    bool isLayerLocked(LevelEditorLayer* lel, int layer);
    bool isLinkControlsEnabled(LevelEditorLayer* lel);
}
