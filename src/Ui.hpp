#pragma once
#include <Geode/Geode.hpp>
#include <Geode/cocos/extensions/GUI/CCControlExtension/CCScale9Sprite.h>
#include <string>

// Shared look of the mod: one place for colors and button drawing
namespace ui {
    // palette taken from the mod icon (blue grid, green, gold)
    inline cocos2d::ccColor3B const BORDER = { 64, 112, 214 };
    inline cocos2d::ccColor3B const PANEL = { 14, 24, 56 };
    inline cocos2d::ccColor3B const HEADER = { 28, 54, 120 };
    inline cocos2d::ccColor3B const STEEL = { 58, 84, 150 };
    inline cocos2d::ccColor3B const INDIGO = { 86, 74, 170 };
    inline cocos2d::ccColor3B const WARM = { 196, 122, 40 };
    inline cocos2d::ccColor3B const DANGER = { 176, 56, 72 };
    inline cocos2d::ccColor3B const CONFIRM = { 240, 64, 72 };
    inline cocos2d::ccColor3B const GOLD = { 222, 168, 28 };
    inline cocos2d::ccColor3B const GREEN = { 46, 166, 84 };
    inline cocos2d::ccColor3B const ACTIVE = { 0, 160, 190 };
    inline cocos2d::ccColor3B const ROW = { 24, 38, 82 };
    inline cocos2d::ccColor3B const SOFT_TEXT = { 150, 172, 224 };
    inline cocos2d::ccColor3B const INFO = { 52, 138, 214 };
    inline cocos2d::ccColor3B const DISCORD = { 88, 101, 242 };
    inline cocos2d::ccColor3B const BLACK = { 0, 0, 0 };

    cocos2d::ccColor3B darker(cocos2d::ccColor3B color, float factor = .6f);

    // rounded rectangle made from GD's square02b texture, centered at (w/2, h/2).
    // cornerScale <= 0 uses the default; a smaller number gives tighter corners.
    cocos2d::extension::CCScale9Sprite* roundedBox(
        float width, float height, cocos2d::ccColor3B color, GLubyte opacity,
        float cornerScale = -1.f
    );
    void resizeBox(cocos2d::extension::CCScale9Sprite* box, float width, float height);

    // icons packed with the mod (nullptr if missing)
    cocos2d::CCSprite* modIcon(float size);
    cocos2d::CCSprite* savesIcon(float size);

    // A chunky "3D" button: darker edge under a colored face.
    // `node` has content size width x height and a centered anchor.
    struct Button {
        cocos2d::CCNode* node = nullptr;
        cocos2d::extension::CCScale9Sprite* edge = nullptr;
        cocos2d::extension::CCScale9Sprite* face = nullptr;
        cocos2d::CCLabelBMFont* label = nullptr;
        float width = 0.f;
        float height = 0.f;
    };

    Button makeButton(
        std::string const& text, float width, float height,
        cocos2d::ccColor3B color, float labelScale = .38f
    );
    void setButtonColor(Button& button, cocos2d::ccColor3B color);
    void setButtonOpacity(Button& button, GLubyte opacity);
    void setButtonPressed(Button& button, bool pressed);
    void setButtonText(Button& button, std::string const& text, float labelScale = .38f);
}
