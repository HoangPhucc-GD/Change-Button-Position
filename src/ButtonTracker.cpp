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

    // Ten 1 doan trong "duong dan" cua nut.
    // Co node ID -> dung ID. Khong co -> ten class + thu tu.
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
        // sap xep on dinh theo z: ket qua giong nhau du game da sort hay chua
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
            // Nut trong danh sach: khong tinh thu tu dong,
            // chinh 1 dong se ap dung cho moi dong cung loai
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

    // Duyet cay node theo thu tu ve. CCMenu chi nhan cham cho con truc tiep,
    // nen chi can tim CCMenuItem ngay duoi CCMenu.
    template <class Fn>
    void walk(CCNode* node, Fn& fn) {
        if (!node || !node->isVisible() || node->getChildrenCount() == 0) return;

        // nhanh khong the chua nut -> bo qua cho nhe may
        if (typeinfo_cast<CCSpriteBatchNode*>(node) ||
            typeinfo_cast<CCLabelBMFont*>(node) ||
            typeinfo_cast<CCParticleSystem*>(node)) return;

        CCNode* skipped = nullptr;
        if (auto game = typeinfo_cast<GJBaseGameLayer*>(node)) {
            skipped = game->m_objectLayer; // hang ngan object trong man choi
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
    // nut bi chuyen sang cha khac -> tao lai
    if (state) this->revert(item, state);

    auto fresh = new ButtonState();
    fresh->key = buildKey(item);
    fresh->parent = item->getParent();
    auto const pos = item->getPosition();
    fresh->track = { { pos.x, pos.y }, { pos.x, pos.y } };
    item->setUserObject("state"_spr, fresh);
    fresh->release(); // node dang giu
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
            // phong khi nut bi an dung luc nguoi dung reset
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
    // chua chinh gi thi khong ton hieu nang
    if (LayoutStore::get().empty() && !m_everApplied) return;

    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;
    if (auto transition = typeinfo_cast<CCTransitionScene*>(scene)) {
        // ap dung ca khi dang chuyen canh de nut khong bi "nhay"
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
