#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>

#include "ButtonTracker.hpp"
#include "Editor.hpp"

#include <vector>

using namespace geode::prelude;

class $modify(LayoutScheduler, CCScheduler) {
    static void onModify(auto& self) {
        if (!self.setHookPriorityPre("cocos2d::CCScheduler::update", Priority::First)) {
            log::warn("Failed to set scheduler hook priority");
        }
    }

    void update(float dt) {
        if (!Editor::get().isReady() || this != CCDirector::get()->getScheduler()) {
            CCScheduler::update(dt);
            return;
        }
        ButtonTracker::get().restoreFrame();
        CCScheduler::update(dt);
        ButtonTracker::get().applyFrame();
        Editor::get().tick(dt);
    }
};

// Chan cam ung ngay tai CCTouchDispatcher: khong phu thuoc touch priority
class $modify(LayoutTouches, CCTouchDispatcher) {
    static void onModify(auto& self) {
        if (!self.setHookPriorityPre("cocos2d::CCTouchDispatcher::touches", Priority::First)) {
            log::warn("Failed to set touch hook priority");
        }
    }

    void touches(CCSet* set, CCEvent* event, unsigned int type) {
        std::vector<CCTouch*> remaining;
        bool consumed = false;
        for (auto it = set->begin(); it != set->end(); ++it) {
            auto touch = static_cast<CCTouch*>(*it);
            if (Editor::get().handleTouch(touch, type)) consumed = true;
            else remaining.push_back(touch);
        }
        if (!consumed) {
            CCTouchDispatcher::touches(set, event, type);
            return;
        }
        if (remaining.empty()) return;
        auto filtered = new CCSet();
        for (auto touch : remaining) filtered->addObject(touch);
        CCTouchDispatcher::touches(filtered, event, type);
        filtered->release();
    }
};

$on_game(Loaded) {
    Editor::get().setReady();
    listenForKeybindSettingPresses(
        "toggle-edit",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) Editor::get().toggle();
        }
    );
}
