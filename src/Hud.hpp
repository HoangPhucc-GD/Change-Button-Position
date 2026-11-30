#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

enum class Action {
    None, Done, Undo, Grid, Layer, ResetOne, ResetScreen,
    Left, Right, Up, Down, Swap, ResetAll
};

// Chi lo phan hien thi. Khong dung CCMenu nen khong bi mod tu chinh.
class Hud : public cocos2d::CCNode {
public:
    static Hud* create();

    void setEditing(bool editing);
    void setFloatingVisible(bool visible);
    bool hitFloating(cocos2d::CCPoint const& world);
    cocos2d::CCPoint floatingPosition() const;
    void moveFloating(cocos2d::CCPoint position);

    bool hitToolbar(cocos2d::CCPoint const& world);
    Action actionAt(cocos2d::CCPoint const& world);
    void setLabel(Action action, char const* text);
    void setInfo(std::string const& text);
    void setToolbarAtTop(bool top);

    void drawOutlines(
        std::vector<cocos2d::CCMenuItem*> const& buttons,
        cocos2d::CCMenuItem* selected
    );

protected:
    bool init() override;

private:
    struct Entry {
        Action action;
        cocos2d::CCLayerColor* background;
        cocos2d::CCLabelBMFont* label;
    };

    void outline(cocos2d::CCRect const& rect, float radius, cocos2d::ccColor4F color);

    cocos2d::CCDrawNode* m_draw = nullptr;
    cocos2d::CCLayerColor* m_toolbar = nullptr;
    cocos2d::CCLayerColor* m_floating = nullptr;
    cocos2d::CCLabelBMFont* m_info = nullptr;
    std::vector<Entry> m_entries;
};
