#include "tcxMapViewNode.h"

using namespace tc;

namespace tcx::openstreetmap {

void MapViewNode::setup() {
    enableEvents();
    setClipping(true);
    map_.setSize(getWidth(), getHeight());

    // Scroll comes through the global mouseScrolled event (sokol gives one
    // delta per wheel tick / trackpad gesture frame). We project the current
    // global mouse position into our local coords on each event so zoom
    // anchors on the cursor even when the panel was scaled / nested.
    scrollListener_ = events().mouseScrolled.listen([this](ScrollEventArgs& e) {
        if (!zoomEnabled || !isActive()) return;
        Vec3 lpos = globalToLocal({getMouseX(), getMouseY(), 0});
        Vec2 local{lpos.x, lpos.y};
        if (local.x < 0 || local.y < 0 ||
            local.x > getWidth() || local.y > getHeight()) return;
        map_.zoomBy(scrollZoomStep * (double)e.scrollY, local);
    });
}

void MapViewNode::update() {
    map_.setSize(getWidth(), getHeight());
    map_.update();
    layoutPins();
}

void MapViewNode::draw() {
    map_.drawTiles();
    for (auto& t : tracks_) {
        if (t) t->draw(map_);
    }
    // Pins draw themselves via the Node hierarchy — they're children of this
    // node, positioned by layoutPins() each frame.
}

// ----------------------------------------------------------------- pins

void MapViewNode::addPin(LatLon pos, std::shared_ptr<RectNode> pinNode) {
    if (!pinNode) return;
    pins_.push_back({pos, pinNode});
    addChild(pinNode);
}

void MapViewNode::removePin(std::shared_ptr<RectNode> pinNode) {
    for (auto it = pins_.begin(); it != pins_.end(); ++it) {
        if (it->node == pinNode) {
            removeChild(pinNode);
            pins_.erase(it);
            return;
        }
    }
}

void MapViewNode::clearPins() {
    for (auto& p : pins_) removeChild(p.node);
    pins_.clear();
}

LatLon MapViewNode::pinPos(std::shared_ptr<RectNode> pinNode) const {
    for (auto& p : pins_) if (p.node == pinNode) return p.pos;
    return {0, 0};
}

void MapViewNode::movePin(std::shared_ptr<RectNode> pinNode, LatLon newPos) {
    for (auto& p : pins_) {
        if (p.node == pinNode) { p.pos = newPos; return; }
    }
}

// ----------------------------------------------------------------- tracks

void MapViewNode::addTrack(TrackLayer::Ptr track) {
    if (track) tracks_.push_back(std::move(track));
}

void MapViewNode::removeTrack(TrackLayer::Ptr track) {
    for (auto it = tracks_.begin(); it != tracks_.end(); ++it) {
        if (*it == track) { tracks_.erase(it); return; }
    }
}

void MapViewNode::clearTracks() {
    tracks_.clear();
}

void MapViewNode::layoutPins() {
    for (auto& p : pins_) {
        Vec2 px = map_.latLonToPixel(p.pos);
        float w = p.node->getWidth();
        float h = p.node->getHeight();
        if (pinAnchorTopLeft_) {
            p.node->setPos(px.x, px.y);
        } else {
            // Default anchor: bottom-center (teardrop pin convention).
            p.node->setPos(px.x - w * 0.5f, px.y - h);
        }
    }
}

// ------------------------------------------------------------- input

bool MapViewNode::onMousePress(const MouseEventArgs& e) {
    if (panEnabled && e.button == MouseButton::Left) {
        dragging_ = true;
        dragLast_ = e.pos;
    }
    return RectNode::onMousePress(e);
}

bool MapViewNode::onMouseDrag(const MouseDragEventArgs& e) {
    if (dragging_ && e.button == MouseButton::Left) {
        map_.panByPixels(e.pos.x - dragLast_.x, e.pos.y - dragLast_.y);
        dragLast_ = e.pos;
    }
    return RectNode::onMouseDrag(e);
}

bool MapViewNode::onMouseRelease(const MouseEventArgs& e) {
    if (e.button == MouseButton::Left) dragging_ = false;
    return RectNode::onMouseRelease(e);
}

} // namespace tcx::openstreetmap
