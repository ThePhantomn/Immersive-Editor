#include "Selection.hpp"
#include "core/SettingManager.hpp"

#include <Geode/modify/LevelEditorLayer.hpp>

#include <Geode/Geode.hpp>
using namespace geode::prelude;

// using a profiler, i found SelectionBox::fromObject to be a big source of lag in levels with
// many objects. rather than recalculating hundreds of selection boxes per frame, they're cached
// and only recalculated when its object's position, scale, or rotation changes

struct CachedTransform {
    float x, y;
    float scaleX, scaleY;
    float rotationX, rotationY;

    bool operator==(const CachedTransform& other) const {
        return x == other.x && y == other.y &&
            scaleX == other.scaleX && scaleY == other.scaleY &&
            rotationX == other.rotationX && rotationY == other.rotationY;
    }

    CachedTransform(GameObject* object) {
        x = object->getPositionX();
        y = object->getPositionY();
        scaleX = object->getScaleX();
        scaleY = object->getScaleY();
        rotationX = object->getRotationX();
        rotationY = object->getRotationY();
    }
};

struct CachedSelectionBox {
    ie::SelectionBox box;
    CachedTransform transform;

    CachedSelectionBox(GameObject* object, ie::SelectionBox box)
        : transform(object), box(std::move(box)) {}
};

class $modify(SBLevelEditorLayer, LevelEditorLayer) {
    struct Fields {
        std::unordered_map<GameObject*, CachedSelectionBox> selectionBoxCache;
    };
};

$on_enable("selection-box-preview") {
    auto lel = static_cast<SBLevelEditorLayer*>(ctx.m_lel);

    ctx.onObjectEvent([lel](GameObject* object, bool created) {
        if (!created) {
            lel->m_fields->selectionBoxCache.erase(object);
        }
    });
}

std::unordered_map<GameObject*, CachedSelectionBox>& getSelectionBoxCache(LevelEditorLayer* lel) {
    return static_cast<SBLevelEditorLayer*>(lel)->m_fields->selectionBoxCache;
}

const ie::SelectionBox& addToCache(LevelEditorLayer* lel, GameObject* object, ie::SelectionBox&& box) {
    auto& cache = getSelectionBoxCache(lel);

    if (cache.size() > std::max(3000, lel->m_activeObjectsCount + 500)) {
        for (auto it = cache.begin(); it != cache.end();) {
            if (it->first->getParent()) it++;
            else it = cache.erase(it);
        }
    }

    auto [it, inserted] = cache.try_emplace(object, object, std::move(box));

    if (!inserted) {
        it->second.transform = CachedTransform(object);
        it->second.box = std::move(box);
    }

    return it->second.box;
}

Result<ie::SelectionBox> ie::SelectionBox::fromObject(LevelEditorLayer* lel, GameObject* object) {
    auto& cache = getSelectionBoxCache(lel);

    auto it = cache.find(object);
    if (it != cache.end() && it->second.transform == CachedTransform(object)) return Ok(it->second.box);

    bool useTextureRect = object->m_useTextureRectForSelection ||
        (!object->m_colorSprite && !object->m_hasCustomChild && !object->m_hasAnimatedChild);

    CCSize halfSize;

    if (!object->m_hasContentSize) {
        if (object->m_useObjectRect) {
            CCRect rect = object->getObjectRect();
            CCPoint center = rect.origin + rect.size * 0.5f;

            CCAffineTransform transform = CCAffineTransformMakeIdentity();
            transform = CCAffineTransformTranslate(transform, center.x, center.y);

            return Ok(addToCache(lel, object, { transform, rect.size * 0.5f }));
        }

        halfSize = useTextureRect
            ? (object->m_obRect.size * 0.5f)
            : (object->getContentSize() * 0.5f);
    } else {
        halfSize = object->m_contentSize * 0.5f;
    }

    CCAffineTransform transform = CCAffineTransformConcat(
        CCAffineTransformConcat(
            object->nodeToParentTransform(),
            lel->m_objectLayer->nodeToWorldTransform()
        ),
        lel->m_objectLayer->worldToNodeTransform()
    );

    CCPoint offset = object->getContentSize() * 0.5f;

    if (useTextureRect) {
        offset += object->m_obUnflippedOffsetPositionFromCenter;
    }

    return Ok(addToCache(lel, object, { CCAffineTransformTranslate(transform, offset.x, offset.y), halfSize }));
}

Result<ie::SelectionBox> ie::SelectionBox::fromRotatedRect(const CCRect& rect, const CCPoint& pivot, float rotation) {
    CCPoint center = ccp(rect.getMidX(), rect.getMidY());

    float radians = -CC_DEGREES_TO_RADIANS(rotation);
    CCPoint dist = center - pivot;

    CCPoint rotatedCenter = pivot + ccp(
        dist.x * std::cos(radians) - dist.y * std::sin(radians),
        dist.x * std::sin(radians) + dist.y * std::cos(radians)
    );

    CCAffineTransform transform = CCAffineTransformMakeIdentity();
    transform = CCAffineTransformTranslate(transform, rotatedCenter.x, rotatedCenter.y);
    transform = CCAffineTransformRotate(transform, radians);

    return Ok(SelectionBox(transform, rect.size * 0.5f));
}

Result<ie::SelectionBox> ie::SelectionBox::fromCorners(const std::array<CCPoint, 4>& corners) {
    CCPoint center = ranges::reduce<CCPoint>(
        corners,
        [](CCPoint& acc, CCPoint corner) {
            acc += corner;
        }
    );

    center /= 4;

    CCPoint axisX = (corners[1] - corners[0]).normalize();
    CCPoint axisY = (corners[3] - corners[0]).normalize();

    CCAffineTransform transform = {
        axisX.x, axisX.y,
        axisY.x, axisY.y,
        center.x, center.y
    };
    CCSize halfSize = CCSize(0, 0);

    for (const auto& corner : corners) {
        CCPoint dist = corner - center;

        halfSize.width = std::max(halfSize.width, std::abs(ccpDot(dist, axisX)));
        halfSize.height = std::max(halfSize.height, std::abs(ccpDot(dist, axisY)));
    }

    return Ok(SelectionBox(transform, halfSize));
}

bool ie::SelectionBox::containsPoint(LevelEditorLayer* lel, const CCPoint& point) {
    CCAffineTransform inverse = CCAffineTransformInvert(m_transform);

    CCPoint local = CCPointApplyAffineTransform(point, inverse);
    local = ccp(std::abs(local.x), std::abs(local.y));

    return local <= getFuzzyHalfSize(lel);
}

bool ie::SelectionBox::intersectsRect(const CCRect& rect) {
    std::array<CCPoint, 4> rectCorners = {
        ccp(rect.getMinX(), rect.getMinY()),
        ccp(rect.getMaxX(), rect.getMinY()),
        ccp(rect.getMaxX(), rect.getMaxY()),
        ccp(rect.getMinX(), rect.getMaxY())
    };

    std::array<CCPoint, 4> corners = getCorners();
    std::array<CCPoint, 4> axes = getAxes(corners);

    if (separatedOnAxis(rectCorners, corners, { 1.f, 0.f })) return false;
    if (separatedOnAxis(rectCorners, corners, { 0.f, 1.f })) return false;

    for (const auto& axis : axes) {
        if (separatedOnAxis(rectCorners, corners, axis)) return false;
    }

    return true;
}

bool ie::SelectionBox::intersectsBox(ie::SelectionBox& box) {
    std::array<CCPoint, 4> cornersA = getCorners();
    std::array<CCPoint, 4> cornersB = box.getCorners();
    std::array<CCPoint, 4> axesA = getAxes(cornersA);
    std::array<CCPoint, 4> axesB = getAxes(cornersB);

    for (const auto& axis : axesA) {
        if (separatedOnAxis(cornersA, cornersB, axis)) return false;
    }

    for (const auto& axis : axesB) {
        if (separatedOnAxis(cornersA, cornersB, axis)) return false;
    }

    return true;
}

void ie::SelectionBox::draw(LevelEditorLayer* lel, const ccColor4F& color) {
    std::array<CCPoint, 4> corners = getFuzzyCorners(lel);
    float radius = 0.5f / lel->m_objectLayer->getScale();

    for (size_t i = 0; i < corners.size(); i++) {
        const CCPoint& curr = corners[i];
        const CCPoint& next = corners[(i + 1) % corners.size()];

        lel->m_debugDrawNode->drawSegment(curr, next, radius, color);
    }
}

ie::SelectionBox::SelectionBox(CCAffineTransform transform, CCSize halfSize) {
    m_transform = std::move(transform);
    m_halfSize = std::move(halfSize);

    m_scale = CCPoint(
        std::sqrt(m_transform.a * m_transform.a + m_transform.b * m_transform.b),
        std::sqrt(m_transform.c * m_transform.c + m_transform.d * m_transform.d)
    );
}

std::array<CCPoint, 4> ie::SelectionBox::getCorners() {
    const CCSize& halfSize = getHalfSize();

    return {
        CCPointApplyAffineTransform(halfSize * ccp(-1.f, -1.f), m_transform),
        CCPointApplyAffineTransform(halfSize * ccp(1.f, -1.f), m_transform),
        CCPointApplyAffineTransform(halfSize * ccp(1.f, 1.f), m_transform),
        CCPointApplyAffineTransform(halfSize * ccp(-1.f, 1.f), m_transform)
    };
}

std::array<CCPoint, 4> ie::SelectionBox::getFuzzyCorners(LevelEditorLayer* lel) {
    CCSize halfSize = getFuzzyHalfSize(lel);

    return {
        CCPointApplyAffineTransform(halfSize * ccp(-1.f, -1.f), m_transform),
        CCPointApplyAffineTransform(halfSize * ccp(1.f, -1.f), m_transform),
        CCPointApplyAffineTransform(halfSize * ccp(1.f, 1.f), m_transform),
        CCPointApplyAffineTransform(halfSize * ccp(-1.f, 1.f), m_transform)
    };
}

const CCSize& ie::SelectionBox::getHalfSize() const {
    return m_halfSize;
}

const CCSize ie::SelectionBox::getFuzzyHalfSize(LevelEditorLayer* lel) const {
    float scale = lel->m_objectLayer->getScale();
    float radius = getFuzzyRadius() / scale;

    return CCSize(
        m_scale.x > 0 ? std::max(m_halfSize.width, radius / m_scale.x) : m_halfSize.width,
        m_scale.y > 0 ? std::max(m_halfSize.height, radius / m_scale.y) : m_halfSize.height
    );
}

constexpr float ie::SelectionBox::getFuzzyRadius() {
    return GEODE_DESKTOP(2.f) GEODE_MOBILE(5.f);
}

constexpr std::array<CCPoint, 4> ie::SelectionBox::getAxes(const std::array<CCPoint, 4>& corners) {
    std::array<CCPoint, 4> axes;

    for (size_t i = 0; i < corners.size(); i++) {
        const CCPoint& curr = corners[i];
        const CCPoint& next = corners[(i + 1) % corners.size()];
        CCPoint edge = next - curr;

        axes[i] = edge.getPerp().normalize();
    }

    return axes;
}

constexpr bool ie::SelectionBox::separatedOnAxis(
    const std::array<CCPoint, 4>& cornersA,
    const std::array<CCPoint, 4>& cornersB,
    const CCPoint& axis
) {
    std::pair<float, float> intervalA = projectCorners(cornersA, axis);
    std::pair<float, float> intervalB = projectCorners(cornersB, axis);

    return intervalA.second < intervalB.first || intervalB.second < intervalA.first;
}

constexpr std::pair<float, float> ie::SelectionBox::projectCorners(
    const std::array<CCPoint, 4>& corners, const CCPoint& axis
) {
    float min = std::numeric_limits<float>::max();
    float max = std::numeric_limits<float>::lowest();

    for (const auto& corner : corners) {
        float proj = ccpDot(corner, axis);

        min = std::min(min, proj);
        max = std::max(max, proj);
    }

    return { min, max };
}
