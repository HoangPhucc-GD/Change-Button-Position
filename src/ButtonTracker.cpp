#include "ButtonTracker.hpp"
#include "LayoutStore.hpp"

#include <Geode/binding/CCBlockLayer.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/binding/GJBaseGameLayer.hpp>
#include <Geode/binding/GJDropDownLayer.hpp>
#include <Geode/binding/TableViewCell.hpp>

#include <algorithm>
#include <typeinfo>

using namespace geode::prelude;

namespace {
    std::string idOf(CCNode* node) {
        return std::string(node->getID().c_str());
    }

    // One part of a button's "path".
    // Uses the node ID, otherwise class name + order.
    std::string segmentFor(CCNode* node) {
        auto const id = idOf(node);
        std::string const type = typeid(*node).name();
        std::string segment = id.empty() ? "@" + type : id;

        auto parent = node->getParent();
        if (!parent || !parent->getChildren()) return segment;

        std::vector<CCNode*> peers;
        for (CCNode* child : CCArrayExt<CCNode*>(parent->getChildren())) {
            if (idOf(child) != id) continue;
            if (id.empty() && type != typeid(*child).name()) continue;
            peers.push_back(child);
        }
        // stable sort by z: same result whether or not the game sorted yet
        std::stable_sort(peers.begin(), peers.end(), [](CCNode* a, CCNode* b) {
            return a->getZOrder() < b->getZOrder();
        });
        auto const rank = std::find(peers.begin(), peers.end(), node) - peers.begin();
        if (rank > 0) segment += "#" + std::to_string(rank);
        return segment;
    }

    std::string buildKey(CCNode* button) {
        std::vector<std::string> parts;
        for (auto node = button; node; node = node->getParent()) {
            if (typeinfo_cast<CCScene*>(node)) break;
            // list cells: the row number is ignored, so moving a button
            // in one cell moves it in every cell of the same type
            if (typeinfo_cast<TableViewCell*>(node)) {
                parts.push_back(std::string("cell:") + typeid(*node).name());
                break;
            }
            parts.push_back(segmentFor(node));
        }
        std::string key;
        for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
            if (!key.empty()) key += ">";
            key += *it;
        }
        return key;
    }

    // Walk the tree in draw order. CCMenu only handles touches for direct
    // children, so only CCMenuItems right under a CCMenu are buttons.
    template <class Fn>
    void walk(CCNode* node, Fn& fn) {
        if (!node || !node->isVisible() || node->getChildrenCount() == 0) return;

        // branches that can't contain buttons are skipped for performance
        if (typeinfo_cast<CCSpriteBatchNode*>(node) ||
            typeinfo_cast<CCLabelBMFont*>(node) ||
            typeinfo_cast<CCParticleSystem*>(node)) return;

        CCNode* skipped = nullptr;
        if (auto game = typeinfo_cast<GJBaseGameLayer*>(node)) {
            skipped = game->m_objectLayer; // thousands of level objects
        }

        bool const isMenu = typeinfo_cast<CCMenu*>(node) != nullptr;
        for (CCNode* child : CCArrayExt<CCNode*>(node->getChildren())) {
            if (child == skipped) continue;
            if (isMenu) {
                if (auto item = typeinfo_cast<CCMenuItem*>(child)) {
                    if (item->isVisible()) fn(item);
                    continue;
                }
            }
            walk(child, fn);
        }
    }
}

ButtonTracker& ButtonTracker::get() {
    static auto* instance = new ButtonTracker();
    return *instance;
}

void ButtonTracker::revert(CCMenuItem* item, ButtonState* state) {
    auto const pos = item->getPosition();
    auto const result = layoutmath::restore(state->track, { pos.x, pos.y });
    if (result.x != pos.x || result.y != pos.y) {
        item->setPosition(CCPoint(result.x, result.y));
    }
}

ButtonState* ButtonTracker::stateFor(CCMenuItem* item) {
    auto state = static_cast<ButtonState*>(item->getUserObject("state"_spr));
    if (state && state->parent == item->getParent()) return state;
    // the button moved to another parent -> rebuild
    if (state) this->revert(item, state);

    auto fresh = new ButtonState();
    fresh->key = buildKey(item);
    fresh->parent = item->getParent();
    auto const pos = item->getPosition();
    fresh->track = { { pos.x, pos.y }, { pos.x, pos.y } };
    item->setUserObject("state"_spr, fresh);
    fresh->release(); // the node keeps it alive
    return fresh;
}

void ButtonTracker::restoreFrame() {
    for (auto& ref : m_applied) {
        auto item = ref.data();
        if (auto state = static_cast<ButtonState*>(item->getUserObject("state"_spr))) {
            this->revert(item, state);
        }
    }
    m_applied.clear();
}

void ButtonTracker::applyScene(CCScene* scene) {
    if (!scene) return;
    auto& store = LayoutStore::get();
    auto fn = [this, &store](CCMenuItem* item) {
        auto state = this->stateFor(item);
        auto offset = store.find(state->key);
        if (!offset) {
            // covers buttons that were hidden when the user reset them
            this->revert(item, state);
            return;
        }
        auto const pos = item->getPosition();
        auto const result = layoutmath::apply(
            state->track, { pos.x, pos.y }, { offset->x, offset->y }
        );
        item->setPosition(CCPoint(result.x, result.y));
        m_applied.emplace_back(item);
        m_everApplied = true;
    };
    walk(scene, fn);
}

void ButtonTracker::applyFrame() {
    // no cost until something has been moved
    if (LayoutStore::get().empty() && !m_everApplied) return;

    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;
    if (auto transition = typeinfo_cast<CCTransitionScene*>(scene)) {
        // also apply during transitions so buttons don't jump
        this->applyScene(transition->m_pOutScene);
        this->applyScene(transition->m_pInScene);
        return;
    }
    this->applyScene(scene);
}

int ButtonTracker::topBlockingIndex(CCNode* scene) {
    if (!scene || !scene->getChildren()) return -1;
    int result = -1;
    int index = 0;
    for (CCNode* child : CCArrayExt<CCNode*>(scene->getChildren())) {
        if (child->isVisible() && (
            typeinfo_cast<FLAlertLayer*>(child) ||
            typeinfo_cast<CCBlockLayer*>(child) ||
            typeinfo_cast<GJDropDownLayer*>(child)
        )) {
            result = index;
        }
        ++index;
    }
    return result;
}

std::vector<CCMenuItem*> ButtonTracker::editableButtons(CCScene* scene) {
    std::vector<CCMenuItem*> buttons;
    if (!scene || !scene->getChildren()) return buttons;
    auto fn = [&buttons](CCMenuItem* item) { buttons.push_back(item); };
    int const top = topBlockingIndex(scene);
    int index = 0;
    for (CCNode* child : CCArrayExt<CCNode*>(scene->getChildren())) {
        if (index++ >= top) walk(child, fn);
    }
    return buttons;
}

CCRect ButtonTracker::worldRect(CCNode* node) {
    auto const size = node->getContentSize();
    CCPoint const corners[4] = {
        CCPoint(0.f, 0.f), CCPoint(size.width, 0.f),
        CCPoint(size.width, size.height), CCPoint(0.f, size.height)
    };
    auto const first = node->convertToWorldSpace(corners[0]);
    float minX = first.x, maxX = first.x, minY = first.y, maxY = first.y;
    for (auto const& corner : corners) {
        auto const p = node->convertToWorldSpace(corner);
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }
    return CCRect(minX, minY, maxX - minX, maxY - minY);
}
