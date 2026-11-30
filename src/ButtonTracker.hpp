#pragma once
#include <Geode/Geode.hpp>
#include "OffsetMath.hpp"
#include <string>
#include <vector>

// Data attached to each button (freed together with it)
class ButtonState : public cocos2d::CCObject {
public:
    std::string key;
    cocos2d::CCNode* parent = nullptr; // only used for comparison
    layoutmath::Track track;
};

// Finds buttons, gives each a stable key and applies new positions
class ButtonTracker {
public:
    static ButtonTracker& get();

    void restoreFrame(); // call before the game updates
    void applyFrame();   // call after the game updates

    ButtonState* stateFor(cocos2d::CCMenuItem* item);

    // Buttons that can be edited now (only the top popup layer)
    std::vector<cocos2d::CCMenuItem*> editableButtons(cocos2d::CCScene* scene);

    // -1 if there is no popup / pause menu
    static int topBlockingIndex(cocos2d::CCNode* scene);
    static cocos2d::CCRect worldRect(cocos2d::CCNode* node);

private:
    void applyScene(cocos2d::CCScene* scene);
    void revert(cocos2d::CCMenuItem* item, ButtonState* state);

    std::vector<geode::Ref<cocos2d::CCMenuItem>> m_applied;
    bool m_everApplied = false;
};
