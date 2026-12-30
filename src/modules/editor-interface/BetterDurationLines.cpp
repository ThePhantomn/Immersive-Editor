#include "core/SettingManager.hpp"
#include "util/Editor.hpp"

#include <alphalaneous.good_grid/DrawLayers/DurationLines.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

$bind_setting(g_betterDurationLines, "better-duration-lines");

$on_enable("better-duration-lines") {
    // ⏺️ lower duration line opacity when on a different layer
    LevelEditorLayer* lel = ctx.m_lel;

    auto dgl = lel->m_drawGridLayer;
    auto durationLines = static_cast<alpha::grid::DurationLines*>(dgl->getChildByID("alphalaneous.good_grid/duration-lines"));

    durationLines->setPropertiesForObject(
        "better-duration-lines"_spr,
        [lel](alpha::grid::Color& color, EffectGameObject* object, float& lineWidth) {
            if (
                !g_betterDurationLines ||
                !object ||
                // sometimes the editor is invalid and i don't really know why
                lel != LevelEditorLayer::get()
            ) return;

            // color uses premultiplied alpha
            color = ie::isObjectLayerVisible(object, lel)
                ? alpha::grid::Color(100, 100, 100, 75)
                : alpha::grid::Color(20, 20, 20, 15);
        }
    );
}
