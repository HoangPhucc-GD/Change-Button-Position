#include "Hud.hpp"
#include "ButtonTracker.hpp"
#include <algorithm>

using namespace geode::prelude;

namespace {
    constexpr int COLUMNS = 6;
    constexpr float BUTTON_W = 64.f;
    constexpr float BUTTON_H = 22.f;
    constexpr float GAP = 3.f;
    constexpr float PAD = 4.f;
    constexpr float INFO_H = 14.f;
    constexpr float BAR_W = COLUMNS * BUTTON_W + (COLUMNS - 1) * GAP + PAD * 2;
    constexpr float BAR_H = 2 * BUTTON_H + GAP + PAD * 2 + INFO_H;
    constexpr float FLOAT_SIZE = 30.f;
}

Hud* Hud::create() {
    auto ret = new Hud();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool Hud::init() {
    if (!CCNode::init()) return false;

    m_draw = CCDrawNode::create();
    m_draw->setBlendFunc({ GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA });
    this->addChild(m_draw, 0);

    m_toolbar = CCLayerColor::create(ccc4(0, 0, 0, 190), BAR_W, BAR_H);
    this->addChild(m_toolbar, 1);

    // chu khong dau vi bigFont.fnt khong co tieng Viet
    std::pair<Action, char const*> const items[] = {
        { Action::Done, "XONG" },
        { Action::Undo, "HOAN TAC" },
        { Action::Grid, "LUOI: TAT" },
        { Action::Layer, "AN LOP TREN" },
        { Action::ResetOne, "RESET NUT" },
        { Action::ResetScreen, "RESET MAN" },
        { Action::Left, "TRAI" },
        { Action::Right, "PHAI" },
        { Action::Up, "LEN" },
        { Action::Down, "XUONG" },
        { Action::Swap, "DOI THANH" },
        { Action::ResetAll, "XOA HET" },
    };
    int index = 0;
    for (auto const& [action, text] : items) {
        int const column = index % COLUMNS;
        int const row = index / COLUMNS;
        auto background = CCLayerColor::create(ccc4(60, 90, 150, 235), BUTTON_W, BUTTON_H);
        background->setPosition(CCPoint(
            PAD + column * (BUTTON_W + GAP),
            PAD + (1 - row) * (BUTTON_H + GAP)
        ));
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->limitLabelWidth(BUTTON_W - 6.f, .35f, .1f);
        label->setPosition(CCPoint(BUTTON_W / 2, BUTTON_H / 2));
        background->addChild(label);
        m_toolbar->addChild(background);
        m_entries.push_back({ action, background, label });
        ++index;
    }

    m_info = CCLabelBMFont::create("", "bigFont.fnt");
    m_info->setPosition(CCPoint(BAR_W / 2, BAR_H - INFO_H / 2 - 1.f));
    m_toolbar->addChild(m_info);

    m_floating = CCLayerColor::create(ccc4(40, 40, 40, 170), FLOAT_SIZE, FLOAT_SIZE);
    auto floatLabel = CCLabelBMFont::create("UI", "bigFont.fnt");
    floatLabel->setScale(.5f);
    floatLabel->setPosition(CCPoint(FLOAT_SIZE / 2, FLOAT_SIZE / 2));
    m_floating->addChild(floatLabel);
    this->addChild(m_floating, 2);

    this->setToolbarAtTop(true);
    this->setEditing(false);
    this->setFloatingVisible(false);
    return true;
}

void Hud::setEditing(bool editing) {
    m_toolbar->setVisible(editing);
    m_draw->setVisible(editing);
    if (!editing) m_draw->clear();
}

void Hud::setFloatingVisible(bool visible) {
    m_floating->setVisible(visible);
}

bool Hud::hitFloating(CCPoint const& world) {
    return m_floating->isVisible() &&
        ButtonTracker::worldRect(m_floating).containsPoint(world);
}

CCPoint Hud::floatingPosition() const {
    return m_floating->getPosition();
}

void Hud::moveFloating(CCPoint position) {
    auto const win = CCDirector::get()->getWinSize();
    position.x = std::clamp(position.x, 0.f, win.width - FLOAT_SIZE);
    position.y = std::clamp(position.y, 0.f, win.height - FLOAT_SIZE);
    m_floating->setPosition(position);
}

bool Hud::hitToolbar(CCPoint const& world) {
    return m_toolbar->isVisible() &&
        ButtonTracker::worldRect(m_toolbar).containsPoint(world);
}

Action Hud::actionAt(CCPoint const& world) {
    if (!m_toolbar->isVisible()) return Action::None;
    for (auto const& entry : m_entries) {
        if (ButtonTracker::worldRect(entry.background).containsPoint(world)) {
            return entry.action;
        }
    }
    return Action::None;
}

void Hud::setLabel(Action action, char const* text) {
    for (auto const& entry : m_entries) {
        if (entry.action != action) continue;
        entry.label->setString(text);
        entry.label->limitLabelWidth(BUTTON_W - 6.f, .35f, .1f);
    }
}

void Hud::setInfo(std::string const& text) {
    m_info->setString(text.c_str());
    m_info->limitLabelWidth(BAR_W - 10.f, .3f, .08f);
}

void Hud::setToolbarAtTop(bool top) {
    auto const win = CCDirector::get()->getWinSize();
    m_toolbar->setPosition(CCPoint(
        (win.width - BAR_W) / 2,
        top ? win.height - BAR_H - 2.f : 2.f
    ));
}

void Hud::outline(CCRect const& rect, float radius, ccColor4F color) {
    CCPoint const corners[4] = {
        m_draw->convertToNodeSpace(CCPoint(rect.getMinX(), rect.getMinY())),
        m_draw->convertToNodeSpace(CCPoint(rect.getMaxX(), rect.getMinY())),
        m_draw->convertToNodeSpace(CCPoint(rect.getMaxX(), rect.getMaxY())),
        m_draw->convertToNodeSpace(CCPoint(rect.getMinX(), rect.getMaxY())),
    };
    for (int i = 0; i < 4; ++i) {
        m_draw->drawSegment(corners[i], corners[(i + 1) % 4], radius, color);
    }
}

void Hud::drawOutlines(std::vector<CCMenuItem*> const& buttons, CCMenuItem* selected) {
    m_draw->clear();
    for (auto item : buttons) {
        if (item == selected) continue;
        this->outline(ButtonTracker::worldRect(item), .4f, ccColor4F{ 0.f, 1.f, 1.f, .7f });
    }
    if (selected) {
        this->outline(ButtonTracker::worldRect(selected), 1.2f, ccColor4F{ 1.f, .9f, 0.f, 1.f });
    }
}
