#pragma once
#include <Geode/Geode.hpp>
#include "OffsetMath.hpp"
#include <string>
#include <vector>

// Du lieu gan vao tung nut (tu huy cung voi nut)
class ButtonState : public cocos2d::CCObject {
public:
    std::string key;
    cocos2d::CCNode* parent = nullptr; // chi dung de so sanh
    layoutmath::Track track;
};

// Tim nut, dat ten co dinh cho nut va ap dung vi tri moi
class ButtonTracker {
public:
    static ButtonTracker& get();

    void restoreFrame(); // goi truoc khi game cap nhat
    void applyFrame();   // goi sau khi game cap nhat

    ButtonState* stateFor(cocos2d::CCMenuItem* item);

    // Cac nut co the chinh tren man hinh (chi lop popup tren cung)
    std::vector<cocos2d::CCMenuItem*> editableButtons(cocos2d::CCScene* scene);

    // -1 neu khong co popup / menu tam dung
    static int topBlockingIndex(cocos2d::CCNode* scene);
    static cocos2d::CCRect worldRect(cocos2d::CCNode* node);

private:
    void applyScene(cocos2d::CCScene* scene);
    void revert(cocos2d::CCMenuItem* item, ButtonState* state);

    std::vector<geode::Ref<cocos2d::CCMenuItem>> m_applied;
    bool m_everApplied = false;
};
