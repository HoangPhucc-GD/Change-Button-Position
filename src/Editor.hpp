#pragma once
#include <Geode/Geode.hpp>
#include "Hud.hpp"
#include "LayoutStore.hpp"
#include <string>
#include <unordered_set>
#include <vector>

// Edit mode state and touch handling
class Editor {
public:
    static Editor& get();

    void setReady();
    bool isReady() const { return m_ready; }

    void toggle();
    void tick(float dt);

    // short message shown in the panel's status line
    void flash(std::string text);

    // true = the mod consumed this touch, the game never sees it
    bool handleTouch(cocos2d::CCTouch* touch, unsigned int type);

private:
    enum class Drag { None, Floating, Button, PanelButton, Panel };

    void start();
    void stop();
    void ensureHud();

    void touchBegan(cocos2d::CCPoint const& world);
    void touchMoved(cocos2d::CCPoint const& world);
    void touchEnded(cocos2d::CCPoint const& world, bool cancelled);

    cocos2d::CCMenuItem* pick(cocos2d::CCPoint const& world);
    void moveSelectedTo(cocos2d::CCPoint offset, bool useGrid);
    void nudge(float x, float y);
    void run(Action action);
    void toggleTopLayer();
    void showHiddenLayers();
    void updatePanel();
    void openSaves();
    void openInfo();
    float gridSize() const;

    geode::Ref<Hud> m_hud;
    geode::Ref<cocos2d::CCScene> m_scene;
    geode::Ref<cocos2d::CCMenuItem> m_selected;
    std::vector<geode::Ref<cocos2d::CCNode>> m_hidden;

    bool m_ready = false;
    bool m_active = false;
    bool m_grid = false;
    bool m_collapsed = false;
    float m_confirmTimer = 0.f;
    std::string m_flash;
    float m_flashTimer = 0.f;

    // fingers currently held by the mod
    std::unordered_set<cocos2d::CCTouch*> m_owned;
    cocos2d::CCTouch* m_primary = nullptr;
    Drag m_drag = Drag::None;
    bool m_moved = false;
    Action m_pressed = Action::None;
    cocos2d::CCPoint m_startTouch;
    cocos2d::CCPoint m_startOffset;
    cocos2d::CCPoint m_startFloating;
    cocos2d::CCPoint m_startPanel;
    LayoutStore::Offset m_before;
    std::string m_dragKey;
};
