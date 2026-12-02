#include "Ui.hpp"
#include <algorithm>

using namespace geode::prelude;

namespace ui {
    namespace {
        // small corners: the texture is drawn small and its box made larger
        constexpr float CORNER_SCALE = .3f;
        constexpr float EDGE = 2.f; // thickness of the darker bottom edge

        CCSprite* packedIcon(char const* name, float size) {
            auto sprite = CCSprite::create(name);
            if (sprite && sprite->getContentSize().width > 0.f) {
                sprite->setScale(size / sprite->getContentSize().width);
            }
            return sprite;
        }
    }

    ccColor3B darker(ccColor3B color, float factor) {
        return {
            static_cast<GLubyte>(color.r * factor),
            static_cast<GLubyte>(color.g * factor),
            static_cast<GLubyte>(color.b * factor),
        };
    }

    extension::CCScale9Sprite* roundedBox(
        float width, float height, ccColor3B color, GLubyte opacity, float cornerScale
    ) {
        auto box = extension::CCScale9Sprite::create(
            "square02b_001.png", CCRect(0.f, 0.f, 80.f, 80.f)
        );
        if (!box) return nullptr;
        box->setAnchorPoint(CCPoint(.5f, .5f));
        box->setScale(cornerScale > 0.f ? cornerScale : CORNER_SCALE);
        box->setColor(color);
        box->setOpacity(opacity);
        resizeBox(box, width, height);
        return box;
    }

    void resizeBox(extension::CCScale9Sprite* box, float width, float height) {
        if (!box) return;
        // the box keeps its own corner scale, so use it instead of the default
        float const scale = box->getScale() > 0.f ? box->getScale() : CORNER_SCALE;
        box->setContentSize(CCSize(width / scale, height / scale));
        box->setPosition(CCPoint(width / 2, height / 2));
    }

    CCSprite* modIcon(float size) {
        return packedIcon("mod-icon.png"_spr, size);
    }

    CCSprite* savesIcon(float size) {
        return packedIcon("saves-icon.png"_spr, size);
    }

    Button makeButton(
        std::string const& text, float width, float height, ccColor3B color, float labelScale
    ) {
        Button button;
        button.width = width;
        button.height = height;

        button.node = CCNode::create();
        button.node->setContentSize(CCSize(width, height));
        button.node->setAnchorPoint(CCPoint(.5f, .5f));

        float const body = height - EDGE;
        button.edge = roundedBox(width, body, darker(color), 255);
        button.face = roundedBox(width, body, color, 255);
        if (button.edge) {
            button.edge->setPosition(CCPoint(width / 2, body / 2));
            button.node->addChild(button.edge, 0);
        }
        if (button.face) {
            button.face->setPosition(CCPoint(width / 2, body / 2 + EDGE));
            button.node->addChild(button.face, 1);
        }

        button.label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        if (button.label) button.node->addChild(button.label, 2);
        setButtonText(button, text, labelScale);
        setButtonPressed(button, false);
        return button;
    }

    void setButtonColor(Button& button, ccColor3B color) {
        if (button.face) button.face->setColor(color);
        if (button.edge) button.edge->setColor(darker(color));
    }

    void setButtonOpacity(Button& button, GLubyte opacity) {
        if (button.face) button.face->setOpacity(opacity);
        if (button.edge) button.edge->setOpacity(opacity);
        if (button.label) button.label->setOpacity(opacity);
    }

    void setButtonPressed(Button& button, bool pressed) {
        float const body = button.height - EDGE;
        if (button.face) {
            button.face->setPositionY(body / 2 + (pressed ? 0.f : EDGE));
        }
        if (button.label) {
            button.label->setPositionY(button.height / 2 + (pressed ? -.5f : 1.5f));
        }
    }

    void setButtonText(Button& button, std::string const& text, float labelScale) {
        if (!button.label) return;
        button.label->setString(text.c_str());
        button.label->limitLabelWidth(button.width - 8.f, labelScale, .1f);
        button.label->setPosition(CCPoint(button.width / 2, button.height / 2 + 1.5f));
    }
}
