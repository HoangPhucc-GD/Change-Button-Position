#pragma once
#include <Geode/Geode.hpp>
#include "Ui.hpp"
#include <string>
#include <vector>

enum class Action {
    None, Done, Collapse, Saves, Info, Undo, Grid, Layer,
    ResetOne, ResetPage, ResetAll, Left, Down, Right, Up
};

// View only. It doesn't use CCMenu, so the mod can never move its own buttons.
class Hud : public cocos2d::CCNode {
public:
    static Hud* create();

    void setEditing(bool editing);

    // floating mod icon button
    void setFloatingVisible(bool visible);
    bool hitFloating(cocos2d::CCPoint const& world);
    cocos2d::CCPoint floatingPosition();
    void moveFloating(cocos2d::CCPoint position);

    // editor panel (positions are the panel's top-left corner)
    bool hitPanel(cocos2d::CCPoint const& world);
    Action actionAt(cocos2d::CCPoint const& world);
    cocos2d::CCPoint panelTopLeft();
    cocos2d::CCPoint defaultPanelTopLeft();
    void movePanel(cocos2d::CCPoint topLeft);
    void setCollapsed(bool collapsed);
    void setPressed(Action action);
    void setState(Action action, bool enabled, bool highlighted);
    void setLabel(Action action, std::string const& text);
    void setStatus(std::string const& text);

    void drawOutlines(
        std::vector<cocos2d::CCMenuItem*> const& buttons,
        cocos2d::CCMenuItem* selected, bool guides
    );

protected:
    bool init() override;

private:
    struct Entry {
        Action action = Action::None;
        ui::Button parts;
        cocos2d::CCSprite* icon = nullptr;
        cocos2d::ccColor3B color{};
        cocos2d::ccColor3B highlight{};
        std::string text;
        bool inBody = false;
        int look = -1; // cached enabled/highlight state
    };

    Entry& addButton(
        cocos2d::CCNode* parent, Action action, char const* text,
        float x, float y, float width, float height, cocos2d::ccColor3B color
    );
    void addArrow(Action action, float x, float y, float rotation, char const* fallback);
    void fitPanel();
    void outline(cocos2d::CCRect const& rect, float radius, cocos2d::ccColor4F color);
    cocos2d::CCPoint toDraw(float x, float y);

    cocos2d::CCDrawNode* m_draw = nullptr;
    cocos2d::CCNode* m_panel = nullptr;
    cocos2d::extension::CCScale9Sprite* m_panelBorder = nullptr;
    cocos2d::extension::CCScale9Sprite* m_panelBackground = nullptr;
    cocos2d::CCNode* m_header = nullptr;
    cocos2d::CCNode* m_body = nullptr;
    cocos2d::CCNode* m_floating = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    std::string m_statusText;
    std::vector<Entry> m_entries;
    float m_panelHeight = 0.f;
    bool m_collapsed = false;
    bool m_editing = true; // starts "true" so the first setEditing(false) applies
};
