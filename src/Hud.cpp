#include "Hud.hpp"
#include "ButtonTracker.hpp"
#include <algorithm>

using namespace geode::prelude;

namespace {
    // panel layout
    constexpr float PAD = 6.f;
    constexpr float GAP = 3.f;
    constexpr float ROW_H = 22.f;
    constexpr float TOOL_W = 70.f;
    constexpr float ARROW_W = 26.f;
    constexpr float SPLIT = 8.f;
    constexpr float FOOTER_H = 12.f;
    constexpr float TOOLS_W = 3 * TOOL_W + 2 * GAP;
    constexpr float ARROWS_W = 3 * ARROW_W + 2 * GAP;
    constexpr float PANEL_W = PAD + TOOLS_W + SPLIT + ARROWS_W + PAD;
    constexpr float ROW2_Y = PAD + FOOTER_H + 2.f;
    constexpr float ROW1_Y = ROW2_Y + ROW_H + GAP;
    constexpr float HEADER_Y = ROW1_Y + ROW_H + 4.f;
    constexpr float FULL_H = HEADER_Y + ROW_H + PAD;
    constexpr float SMALL_H = ROW_H + PAD * 2;

    constexpr float FLOAT_SIZE = 32.f;
    constexpr float CORNER_SCALE = .4f;

    // colors taken from the mod icon: navy, cyan and yellow
    ccColor3B const PANEL_COLOR = { 22, 31, 58 };
    ccColor3B const BUTTON_COLOR = { 62, 80, 138 };
    ccColor3B const ACTIVE_COLOR = { 16, 146, 170 };
    ccColor3B const DONE_COLOR = { 52, 158, 82 };
    ccColor3B const DANGER_COLOR = { 150, 54, 74 };
    ccColor3B const CONFIRM_COLOR = { 232, 60, 70 };

    // rounded rectangle made from GD's square02b texture
    NineSlice* roundedBox(float width, float height, ccColor3B color, GLubyte opacity) {
        auto box = NineSlice::create("square02b_001.png", CCRect{}, NineSlice::Insets{});
        if (!box) return nullptr;
        box->setScale(CORNER_SCALE);
        box->setContentSize(CCSize(width / CORNER_SCALE, height / CORNER_SCALE));
        box->setAnchorPoint(CCPoint(.5f, .5f));
        box->setPosition(CCPoint(width / 2, height / 2));
        box->setColor(color);
        box->setOpacity(opacity);
        return box;
    }

    // the mod icon, resized to the given size
    CCSprite* modIcon(float size) {
        auto sprite = CCSprite::create("mod-icon.png"_spr);
        if (sprite && sprite->getContentSize().width > 0.f) {
            sprite->setScale(size / sprite->getContentSize().width);
        }
        return sprite;
    }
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

Hud::Entry& Hud::addButton(
    CCNode* parent, Action action, char const* text,
    float x, float y, float width, float height, ccColor3B color
) {
    Entry entry;
    entry.action = action;
    entry.color = color;
    entry.highlight = action == Action::ResetAll ? CONFIRM_COLOR : ACTIVE_COLOR;
    entry.width = width;
    entry.text = text;
    entry.inBody = parent == m_body;

    // centered anchor so the "pressed" scale shrinks toward the middle
    entry.node = CCNode::create();
    entry.node->setContentSize(CCSize(width, height));
    entry.node->setAnchorPoint(CCPoint(.5f, .5f));
    entry.node->setPosition(CCPoint(x + width / 2, y + height / 2));

    entry.background = roundedBox(width, height, color, 255);
    if (entry.background) entry.node->addChild(entry.background, 0);

    entry.label = CCLabelBMFont::create(text, "bigFont.fnt");
    entry.label->limitLabelWidth(width - 8.f, .38f, .1f);
    entry.label->setPosition(CCPoint(width / 2, height / 2 + 1.f));
    entry.node->addChild(entry.label, 1);

    parent->addChild(entry.node);
    m_entries.push_back(entry);
    return m_entries.back();
}

void Hud::addArrow(Action action, float x, float y, float rotation, char const* fallback) {
    auto& entry = this->addButton(
        m_body, action, fallback, x, y, ARROW_W, ROW_H, BUTTON_COLOR
    );
    // GD's arrow points left; rotate it for the other directions
    auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    if (!arrow) return; // keep the text symbol instead
    auto const size = arrow->getContentSize();
    arrow->setScale(15.f / std::max({ size.width, size.height, 1.f }));
    arrow->setRotation(rotation);
    arrow->setPosition(CCPoint(ARROW_W / 2, ROW_H / 2));
    entry.node->addChild(arrow, 2);
    entry.icon = arrow;
    entry.label->setVisible(false);
}

bool Hud::init() {
    if (!CCNode::init()) return false;

    m_draw = CCDrawNode::create();
    m_draw->setBlendFunc({ GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA });
    this->addChild(m_draw, 0);

    m_panel = CCNode::create();
    this->addChild(m_panel, 1);
    m_panelBackground = roundedBox(PANEL_W, FULL_H, PANEL_COLOR, 232);
    if (m_panelBackground) m_panel->addChild(m_panelBackground, 0);

    m_header = CCNode::create();
    m_panel->addChild(m_header, 1);
    m_body = CCNode::create();
    m_panel->addChild(m_body, 1);

    // header: icon, title, DONE, minimize
    if (auto icon = modIcon(18.f)) {
        icon->setPosition(CCPoint(PAD + 10.f, ROW_H / 2));
        m_header->addChild(icon);
    }
    constexpr float SMALL_W = 24.f;
    constexpr float DONE_W = 56.f;
    float const collapseX = PANEL_W - PAD - SMALL_W;
    float const doneX = collapseX - GAP - DONE_W;
    float const titleX = PAD + 23.f;
    auto title = CCLabelBMFont::create("Change Button Position", "goldFont.fnt");
    title->limitLabelWidth(doneX - titleX - 5.f, .5f, .1f);
    title->setAnchorPoint(CCPoint(0.f, .5f));
    title->setPosition(CCPoint(titleX, ROW_H / 2 + 1.f));
    m_header->addChild(title);
    this->addButton(m_header, Action::Done, "DONE", doneX, 0.f, DONE_W, ROW_H, DONE_COLOR);
    this->addButton(m_header, Action::Collapse, "-", collapseX, 0.f, SMALL_W, ROW_H, BUTTON_COLOR);

    // tools, 3 per row
    auto column = [](int i) { return PAD + i * (TOOL_W + GAP); };
    this->addButton(m_body, Action::Undo, "UNDO", column(0), ROW1_Y, TOOL_W, ROW_H, BUTTON_COLOR);
    this->addButton(m_body, Action::Grid, "GRID: OFF", column(1), ROW1_Y, TOOL_W, ROW_H, BUTTON_COLOR);
    this->addButton(m_body, Action::Layer, "HIDE TOP", column(2), ROW1_Y, TOOL_W, ROW_H, BUTTON_COLOR);
    this->addButton(m_body, Action::ResetOne, "RESET ONE", column(0), ROW2_Y, TOOL_W, ROW_H, BUTTON_COLOR);
    this->addButton(m_body, Action::ResetPage, "RESET PAGE", column(1), ROW2_Y, TOOL_W, ROW_H, BUTTON_COLOR);
    this->addButton(m_body, Action::ResetAll, "RESET ALL", column(2), ROW2_Y, TOOL_W, ROW_H, DANGER_COLOR);

    // arrow pad, laid out like keyboard arrow keys
    float const padX = PAD + TOOLS_W + SPLIT;
    this->addArrow(Action::Up, padX + ARROW_W + GAP, ROW1_Y, 90.f, "^");
    this->addArrow(Action::Left, padX, ROW2_Y, 0.f, "<");
    this->addArrow(Action::Down, padX + ARROW_W + GAP, ROW2_Y, 270.f, "v");
    this->addArrow(Action::Right, padX + 2 * (ARROW_W + GAP), ROW2_Y, 180.f, ">");

    m_status = CCLabelBMFont::create(" ", "bigFont.fnt");
    m_status->setPosition(CCPoint(PANEL_W / 2, PAD + FOOTER_H / 2));
    m_body->addChild(m_status);

    // floating button = mod icon
    m_floating = CCNode::create();
    m_floating->setContentSize(CCSize(FLOAT_SIZE, FLOAT_SIZE));
    if (auto icon = modIcon(FLOAT_SIZE)) {
        icon->setPosition(CCPoint(FLOAT_SIZE / 2, FLOAT_SIZE / 2));
        icon->setOpacity(225);
        m_floating->addChild(icon);
    }
    else {
        auto text = CCLabelBMFont::create("CBP", "bigFont.fnt");
        text->setScale(.4f);
        text->setPosition(CCPoint(FLOAT_SIZE / 2, FLOAT_SIZE / 2));
        m_floating->addChild(text);
    }
    this->addChild(m_floating, 2);

    this->setCollapsed(false);
    this->movePanel(this->defaultPanelTopLeft());
    this->setEditing(false);
    this->setFloatingVisible(false);
    return true;
}

void Hud::setEditing(bool editing) {
    m_panel->setVisible(editing);
    m_draw->setVisible(editing);
    if (!editing) {
        m_draw->clear();
        this->setPressed(Action::None);
    }
}

void Hud::setFloatingVisible(bool visible) {
    m_floating->setVisible(visible);
}

bool Hud::hitFloating(CCPoint const& world) {
    return m_floating->isVisible() &&
        ButtonTracker::worldRect(m_floating).containsPoint(world);
}

CCPoint Hud::floatingPosition() {
    return m_floating->getPosition();
}

void Hud::moveFloating(CCPoint position) {
    auto const win = CCDirector::get()->getWinSize();
    position.x = std::clamp(position.x, 0.f, win.width - FLOAT_SIZE);
    position.y = std::clamp(position.y, 0.f, win.height - FLOAT_SIZE);
    m_floating->setPosition(position);
}

bool Hud::hitPanel(CCPoint const& world) {
    return m_panel->isVisible() &&
        ButtonTracker::worldRect(m_panel).containsPoint(world);
}

Action Hud::actionAt(CCPoint const& world) {
    if (!m_panel->isVisible()) return Action::None;
    for (auto const& entry : m_entries) {
        if (entry.inBody && m_collapsed) continue;
        if (ButtonTracker::worldRect(entry.node).containsPoint(world)) {
            return entry.action;
        }
    }
    return Action::None;
}

CCPoint Hud::panelTopLeft() {
    auto const pos = m_panel->getPosition();
    return CCPoint(pos.x, pos.y + m_panelHeight);
}

CCPoint Hud::defaultPanelTopLeft() {
    auto const win = CCDirector::get()->getWinSize();
    return CCPoint((win.width - PANEL_W) / 2, win.height - 3.f);
}

void Hud::movePanel(CCPoint topLeft) {
    auto const win = CCDirector::get()->getWinSize();
    float const x = std::clamp(topLeft.x, 0.f, std::max(0.f, win.width - PANEL_W));
    float const top = std::clamp(
        topLeft.y, m_panelHeight, std::max(m_panelHeight, win.height)
    );
    m_panel->setPosition(CCPoint(x, top - m_panelHeight));
}

void Hud::setCollapsed(bool collapsed) {
    // keep the top edge in place while the height changes
    auto const topLeft = this->panelTopLeft();
    bool const hadSize = m_panelHeight > 0.f;

    m_collapsed = collapsed;
    m_panelHeight = collapsed ? SMALL_H : FULL_H;
    m_panel->setContentSize(CCSize(PANEL_W, m_panelHeight));
    if (m_panelBackground) {
        m_panelBackground->setContentSize(
            CCSize(PANEL_W / CORNER_SCALE, m_panelHeight / CORNER_SCALE)
        );
        m_panelBackground->setPosition(CCPoint(PANEL_W / 2, m_panelHeight / 2));
    }
    m_header->setPosition(CCPoint(0.f, collapsed ? PAD : HEADER_Y));
    m_body->setVisible(!collapsed);
    if (hadSize) this->movePanel(topLeft);
}

void Hud::setPressed(Action action) {
    for (auto const& entry : m_entries) {
        bool const pressed = action != Action::None && entry.action == action;
        entry.node->setScale(pressed ? .92f : 1.f);
    }
}

void Hud::setState(Action action, bool enabled, bool highlighted) {
    int const look = (enabled ? 1 : 0) + (highlighted ? 2 : 0);
    for (auto& entry : m_entries) {
        if (entry.action != action || entry.look == look) continue;
        entry.look = look;
        if (entry.background) {
            entry.background->setColor(highlighted ? entry.highlight : entry.color);
            entry.background->setOpacity(enabled ? 255 : 90);
        }
        entry.label->setOpacity(enabled ? 255 : 110);
        if (entry.icon) entry.icon->setOpacity(enabled ? 255 : 90);
    }
}

void Hud::setLabel(Action action, std::string const& text) {
    for (auto& entry : m_entries) {
        // only rebuild the label when the text really changes
        if (entry.action != action || entry.text == text) continue;
        entry.text = text;
        entry.label->setString(text.c_str());
        entry.label->limitLabelWidth(entry.width - 8.f, .38f, .1f);
    }
}

void Hud::setStatus(std::string const& text) {
    if (m_statusText == text) return;
    m_statusText = text;
    m_status->setString(text.c_str());
    m_status->limitLabelWidth(PANEL_W - 14.f, .28f, .08f);
}

CCPoint Hud::toDraw(float x, float y) {
    return m_draw->convertToNodeSpace(CCPoint(x, y));
}

void Hud::outline(CCRect const& rect, float radius, ccColor4F color) {
    CCPoint const corners[4] = {
        this->toDraw(rect.getMinX(), rect.getMinY()),
        this->toDraw(rect.getMaxX(), rect.getMinY()),
        this->toDraw(rect.getMaxX(), rect.getMaxY()),
        this->toDraw(rect.getMinX(), rect.getMaxY()),
    };
    for (int i = 0; i < 4; ++i) {
        m_draw->drawSegment(corners[i], corners[(i + 1) % 4], radius, color);
    }
}

void Hud::drawOutlines(
    std::vector<CCMenuItem*> const& buttons, CCMenuItem* selected, bool guides
) {
    m_draw->clear();
    for (auto item : buttons) {
        if (item == selected) continue;
        this->outline(ButtonTracker::worldRect(item), .4f, ccColor4F{ 0.f, .9f, 1.f, .6f });
    }
    if (!selected) return;

    ccColor4F const yellow{ 1.f, .84f, .16f, 1.f };
    auto const rect = ButtonTracker::worldRect(selected);
    if (guides) { // lines through the center help line buttons up
        auto const win = CCDirector::get()->getWinSize();
        float const x = (rect.getMinX() + rect.getMaxX()) / 2;
        float const y = (rect.getMinY() + rect.getMaxY()) / 2;
        ccColor4F const faint{ 1.f, .84f, .16f, .4f };
        m_draw->drawSegment(this->toDraw(0.f, y), this->toDraw(win.width, y), .3f, faint);
        m_draw->drawSegment(this->toDraw(x, 0.f), this->toDraw(x, win.height), .3f, faint);
    }
    this->outline(rect, 1.f, yellow);
    for (float x : { rect.getMinX(), rect.getMaxX() }) {
        for (float y : { rect.getMinY(), rect.getMaxY() }) {
            m_draw->drawDot(this->toDraw(x, y), 2.4f, yellow);
        }
    }
}
