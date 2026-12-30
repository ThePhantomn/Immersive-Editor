#pragma once

#include <Geode/loader/EventExport.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/cocos/include/ccTypes.h>

#define MY_MOD_ID "ninkaz.immersive_editor"

namespace ie {
    /**
     * Represents the selection hitbox of a GameObject as an OBB.
     * @note All points are in m_objectLayer space
     */
    class SelectionBox final {
    public:
        /**
         * Creates a SelectionBox for a GameObject.
         * @param lel The current editor layer
         * @param object The object to create a selection box for
         */
        GEODE_EVENT_EXPORT_MEMBER_STATIC(geode::Result<SelectionBox>, fromObject, (LevelEditorLayer* lel, GameObject* object), (lel, object));

        /**
         * Creates a SelectionBox from a rectangle, pivot and rotation.
         * @param rect The rectangle to create the box from
         * @param pivot The pivot point to rotate around
         * @param rotation The rotation in degrees
         */
        GEODE_EVENT_EXPORT_MEMBER_STATIC(geode::Result<SelectionBox>, fromRotatedRect, (const cocos2d::CCRect& rect, const cocos2d::CCPoint& pivot, float rotation), (rect, pivot, rotation));

        /**
         * Creates a SelectionBox that encompasses the four corners.
         * @param corners The corners of the box, in clockwise or counter-clockwise order
         * @note The corners must form a parallelogram
         */
        GEODE_EVENT_EXPORT_MEMBER_STATIC(geode::Result<SelectionBox>, fromCorners, (const std::array<cocos2d::CCPoint, 4>& corners), (corners));

        /**
         * Checks if the box contains a point.
         * @param lel The current editor layer
         * @param point The point to check
         * @return Whether the point is inside the box
         */
        GEODE_EVENT_EXPORT_MEMBER(SelectionBox, bool, containsPoint, (LevelEditorLayer* lel, const cocos2d::CCPoint& point), (this, lel, point));

        /**
         * Checks if the box intersects with a rect.
         * @param rect The rectangle to check
         * @return Whether the box intersects with the rect
         */
        GEODE_EVENT_EXPORT_MEMBER(SelectionBox, bool, intersectsRect, (const cocos2d::CCRect& rect), (this, rect));

        /**
         * Checks if the box intersects with another box.
         * @param box The box to check
         * @return Whether the two boxes intersect
         */
        GEODE_EVENT_EXPORT_MEMBER(SelectionBox, bool, intersectsBox, (SelectionBox& box), (this, box));

        /**
         * Draws the box to the editor's debug draw node.
         * @param lel The current editor layer
         * @param color The box's color
         */
        GEODE_EVENT_EXPORT_MEMBER(SelectionBox, void, draw, (LevelEditorLayer* lel, const cocos2d::ccColor4F& color), (this, lel, color));

        using CCPointQuad = std::array<cocos2d::CCPoint, 4>;

        /**
         * Calculates the corners of the box in clockwise order.
         * @return The corners of the box: bottom-left, bottom-right, top-right, top-left
         */
        GEODE_EVENT_EXPORT_MEMBER(SelectionBox, CCPointQuad, getCorners, (), (this));

        /**
         * Calculates the corners of the box in clockwise order with fuzzy padding.
         * @return The corners of the box: bottom-left, bottom-right, top-right, top-left
         */
        GEODE_EVENT_EXPORT_MEMBER(SelectionBox, CCPointQuad, getFuzzyCorners, (LevelEditorLayer* lel), (this, lel));

    private:
        SelectionBox() = delete;
        SelectionBox(cocos2d::CCAffineTransform transform, cocos2d::CCSize halfSize);

        cocos2d::CCAffineTransform m_transform;
        cocos2d::CCSize m_halfSize;
        cocos2d::CCPoint m_scale;

        const cocos2d::CCSize& getHalfSize() const;
        const cocos2d::CCSize getFuzzyHalfSize(LevelEditorLayer* lel) const;

        static constexpr float getFuzzyRadius();
        static constexpr std::array<cocos2d::CCPoint, 4> getAxes(const std::array<cocos2d::CCPoint, 4>& corners);
        static constexpr bool separatedOnAxis(
            const std::array<cocos2d::CCPoint, 4>& cornersA,
            const std::array<cocos2d::CCPoint, 4>& cornersB,
            const cocos2d::CCPoint& axis
        );
        static std::pair<float, float> constexpr projectCorners(
            const std::array<cocos2d::CCPoint, 4>& corners,
            const cocos2d::CCPoint& axis
        );
    };

    /**
     * Sets the preview color of an object, used for highlighting objects that will be selected.
     * @param object The object to set the preview color of
     * @param color The selected color, blended with the object's original color
     * @param selecting Whether the object is being selected via a rect, instead of just being hovered over
     * @note This must be called every frame
     */
    GEODE_EVENT_EXPORT(void, setPreviewColor, (GameObject* object, const cocos2d::ccColor3B& color, bool selecting), (object, color, selecting));
}

#undef $_export
