#include "Hud.hpp"
#include "ButtonTracker.hpp"
#include <algorithm>

using namespace geode::prelude;

namespace {
    // panel layout
    constexpr float PAD = 6.f;
    constexpr float GAP = 3.f;
    constexpr float ROW_H = 22.f;
    constexpr float TOOL_W = 78.f;
    constexpr float ARROW_W = 26.f;
    constexpr float SPLIT = 10.f;
    constexpr float FOOTER_H = 12.f;
    constexpr float TOOLS_W = 3 * TOOL_W + 2 * GAP;
    constexpr float ARROWS_W = 3 * ARROW_W + 2 * GAP;
    constexpr float PANEL_W = PAD + TOOLS_W + SPLIT + ARROWS_W + PAD;
    constexpr float ROW2_Y = PAD + FOOTER_H + 2.f;
    constexpr float ROW1_Y = ROW2_Y + ROW_H + GAP;
    constexpr float HEADER_Y = ROW1_Y + ROW_H + 5.f;
    constexpr float FULL_H = HEADER_Y + ROW_H + PAD;
    constexpr float SMALL_H = ROW_H + PAD * 2;
    constexpr float BORDER_W = 2.f;

    constexpr float FLOAT_SIZE = 36.f; // whole button, including the black outline
    constexpr float OUTLINE = 2.f;     // thickness of the black outline

    // Every node made by this mod gets an ID prefixed with the mod ID (via _spr),
    // so other mods can find them and they never clash with other nodes.
    void setActionId(CCNode* node, Action action) {
        switch (action) {
            case Action::Done: node->setID("done-button"_spr); break;
            case Action::Collapse: node->setID("collapse-button"_spr); break;
            case Action::Saves: node->setID("saves-button"_spr); break;
            case Action::Info: node->setID("info-button"_spr); break;
            case Action::Undo: node->setID("undo-button"_spr); break;
            case Action::Grid: node->setID("grid-button"_spr); break;
            case Action::Layer: node->setID("hide-top-button"_spr); break;
            case Action::ResetOne: node->setID("reset-one-button"_spr); break;
            case Action::ResetPage: node->setID("reset-page-button"_spr); break;
            case Action::ResetAll: node->setID("reset-all-button"_spr); break;
            case Action::Left: node->setID("left-button"_spr); break;
            case Action::Down: node->setID("down-button"_spr); break;
            case Action::Right: node->setID("right-button"_spr); break;
            case Action::Up: node->setID("up-button"_spr); break;
            case Action::None: break;
        }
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
    entry.highlight = action == Action::ResetAll ? ui::CONFIRM : ui::ACTIVE;
    entry.text = text;
    entry.inBody = parent == m_body;
    entry.parts = ui::makeButton(text, width, height, color);
    entry.parts.node->setPosition(CCPoint(x + width / 2, y + height / 2));
    setActionId(entry.parts.node, action);
    parent->addChild(entry.parts.node);
    m_entries.push_back(entry);
    return m_entries.back();
}

void Hud::addArrow(Action action, float x, float y, float rotation, char const* fallback) {
    auto& entry = this->addButton(
        m_body, action, fallback, x, y, ARROW_W, ROW_H, ui::INDIGO
    );
    // GD's arrow points left; rotate it for the other directions
    auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    if (!arrow) return; // keep the text symbol instead
    auto const size = arrow->getContentSize();
    arrow->setScale(14.f / std::max({ size.width, size.height, 1.f }));
    arrow->setRotation(rotation);
    arrow->setPosition(CCPoint(ARROW_W / 2, ROW_H / 2 + 1.f));
    entry.parts.node->addChild(arrow, 3);
    entry.icon = arrow;
    entry.parts.label->setVisible(false);
}

void Hud::fitPanel() {
    // outer box = border color, inner box = dark fill, so the edge is a 2 pt frame
    ui::resizeBox(m_panelBorder, PANEL_W, m_panelHeight);
    ui::resizeBox(m_panelBackground, PANEL_W - BORDER_W * 2, m_panelHeight - BORDER_W * 2);
    if (m_panelBackground) {
        m_panelBackground->setPosition(CCPoint(PANEL_W / 2, m_panelHeight / 2));
    }
}

bool Hud::init() {
    if (!CCNode::init()) return false;
    this->setID("hud"_spr);

    m_draw = CCDrawNode::create();
    m_draw->setID("outlines"_spr);
    m_draw->setBlendFunc({ GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA });
    this->addChild(m_draw, 0);

    m_panel = CCNode::create();
    m_panel->setID("panel"_spr);
    this->addChild(m_panel, 1);
    m_panelBorder = ui::roundedBox(PANEL_W, FULL_H, ui::BORDER, 255);
    m_panelBackground = ui::roundedBox(PANEL_W, FULL_H, ui::PANEL, 244);
    if (m_panelBorder) m_panel->addChild(m_panelBorder, 0);
    if (m_panelBackground) m_panel->addChild(m_panelBackground, 1);

    m_header = CCNode::create();
    m_header->setID("header"_spr);
    m_panel->addChild(m_header, 2);
    m_body = CCNode::create();
    m_body->setID("body"_spr);
    m_panel->addChild(m_body, 2);

    // header: a lighter strip with the icon, the title and the main buttons
    if (auto strip = ui::roundedBox(PANEL_W - 10.f, ROW_H + 6.f, ui::HEADER, 255)) {
        strip->setPosition(CCPoint(PANEL_W / 2, ROW_H / 2));
        m_header->addChild(strip, -1);
    }
    if (auto icon = ui::modIcon(18.f)) {
        icon->setPosition(CCPoint(PAD + 11.f, ROW_H / 2));
        m_header->addChild(icon);
    }
    constexpr float COLLAPSE_W = 24.f;
    constexpr float DONE_W = 52.f;
    constexpr float SAVES_W = 66.f;
    constexpr float INFO_W = 22.f;
    float const collapseX = PANEL_W - PAD - COLLAPSE_W;
    float const doneX = collapseX - GAP - DONE_W;
    float const savesX = doneX - GAP - SAVES_W;
    float const infoX = savesX - GAP - INFO_W;
    float const titleX = PAD + 24.f;
    auto title = CCLabelBMFont::create("Change Button Position", "goldFont.fnt");
    title->limitLabelWidth(infoX - titleX - 5.f, .5f, .1f);
    title->setID("title"_spr);
    title->setAnchorPoint(CCPoint(0.f, .5f));
    title->setPosition(CCPoint(titleX, ROW_H / 2 + 1.f));
    m_header->addChild(title);

    this->addButton(m_header, Action::Info, "i", infoX, 0.f, INFO_W, ROW_H, ui::INFO);
    auto& saves = this->addButton(m_header, Action::Saves, "SAVES", savesX, 0.f, SAVES_W, ROW_H, ui::GOLD);
    if (auto folder = ui::savesIcon(15.f)) {
        folder->setPosition(CCPoint(12.f, ROW_H / 2 + 1.f));
        saves.parts.node->addChild(folder, 3);
        saves.icon = folder;
        saves.parts.label->limitLabelWidth(SAVES_W - 8.f - 20.f, .38f, .1f);
        saves.parts.label->setPositionX(SAVES_W / 2 + 8.f);
    }
    this->addButton(m_header, Action::Done, "DONE", doneX, 0.f, DONE_W, ROW_H, ui::GREEN);
    this->addButton(m_header, Action::Collapse, "-", collapseX, 0.f, COLLAPSE_W, ROW_H, ui::STEEL);

    // thin accent line under the header
    if (auto line = CCLayerColor::create(ccc4(0, 220, 255, 110), PANEL_W - 20.f, 1.f)) {
        line->setPosition(CCPoint(10.f, HEADER_Y - 3.f));
        m_body->addChild(line, 0);
    }

    // tools, 3 per row; colors group them: steel = view, orange = reset
    auto column = [](int i) { return PAD + i * (TOOL_W + GAP); };
    this->addButton(m_body, Action::Undo, "UNDO", column(0), ROW1_Y, TOOL_W, ROW_H, ui::STEEL);
    this->addButton(m_body, Action::Grid, "GRID: OFF", column(1), ROW1_Y, TOOL_W, ROW_H, ui::STEEL);
    this->addButton(m_body, Action::Layer, "HIDE TOP", column(2), ROW1_Y, TOOL_W, ROW_H, ui::STEEL);
    this->addButton(m_body, Action::ResetOne, "RESET ONE", column(0), ROW2_Y, TOOL_W, ROW_H, ui::WARM);
    this->addButton(m_body, Action::ResetPage, "RESET PAGE", column(1), ROW2_Y, TOOL_W, ROW_H, ui::WARM);
    this->addButton(m_body, Action::ResetAll, "RESET ALL", column(2), ROW2_Y, TOOL_W, ROW_H, ui::DANGER);

    // arrow pad, laid out like keyboard arrow keys
    float const padX = PAD + TOOLS_W + SPLIT;
    this->addArrow(Action::Up, padX + ARROW_W + GAP, ROW1_Y, 90.f, "^");
    this->addArrow(Action::Left, padX, ROW2_Y, 0.f, "<");
    this->addArrow(Action::Down, padX + ARROW_W + GAP, ROW2_Y, 270.f, "v");
    this->addArrow(Action::Right, padX + 2 * (ARROW_W + GAP), ROW2_Y, 180.f, ">");

    m_status = CCLabelBMFont::create(" ", "bigFont.fnt");
    m_status->setID("status"_spr);
    m_status->setPosition(CCPoint(PANEL_W / 2, PAD + FOOTER_H / 2));
    m_body->addChild(m_status);

    // floating button = mod icon
    m_floating = CCNode::create();
    m_floating->setID("floating-button"_spr);
    m_floating->setContentSize(CCSize(FLOAT_SIZE, FLOAT_SIZE));
    // a soft shadow, then a black outline, then the icon on top
    if (auto shadow = ui::roundedBox(FLOAT_SIZE + 4.f, FLOAT_SIZE + 4.f, ui::BLACK, 70, .12f)) {
        shadow->setPosition(CCPoint(FLOAT_SIZE / 2, FLOAT_SIZE / 2));
        m_floating->addChild(shadow, 0);
    }
    if (auto outline = ui::roundedBox(FLOAT_SIZE, FLOAT_SIZE, ui::BLACK, 255, .12f)) {
        outline->setPosition(CCPoint(FLOAT_SIZE / 2, FLOAT_SIZE / 2));
        m_floating->addChild(outline, 1);
    }
    if (auto icon = ui::modIcon(FLOAT_SIZE - OUTLINE * 2)) {
        icon->setPosition(CCPoint(FLOAT_SIZE / 2, FLOAT_SIZE / 2));
        m_floating->addChild(icon, 2);
    }
    else {
        auto text = CCLabelBMFont::create("CBP", "bigFont.fnt");
        text->setScale(.4f);
        text->setPosition(CCPoint(FLOAT_SIZE / 2, FLOAT_SIZE / 2));
        m_floating->addChild(text, 2);
    }
    this->addChild(m_floating, 2);

    this->setCollapsed(false);
    this->movePanel(this->defaultPanelTopLeft());
    this->setEditing(false);
    this->setFloatingVisible(false);
    return true;
}

void Hud::setEditing(bool editing) {
    if (m_editing == editing) return;
    m_editing = editing;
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
        if (ButtonTracker::worldRect(entry.parts.node).containsPoint(world)) {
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
    this->fitPanel();
    m_header->setPosition(CCPoint(0.f, collapsed ? PAD : HEADER_Y));
    m_body->setVisible(!collapsed);
    if (hadSize) this->movePanel(topLeft);
}

void Hud::setPressed(Action action) {
    for (auto& entry : m_entries) {
        bool const pressed = action != Action::None && entry.action == action;
        ui::setButtonPressed(entry.parts, pressed);
        entry.parts.node->setScale(pressed ? .96f : 1.f);
    }
}

void Hud::setState(Action action, bool enabled, bool highlighted) {
    int const look = (enabled ? 1 : 0) + (highlighted ? 2 : 0);
    for (auto& entry : m_entries) {
        if (entry.action != action || entry.look == look) continue;
        entry.look = look;
        ui::setButtonColor(entry.parts, highlighted ? entry.highlight : entry.color);
        ui::setButtonOpacity(entry.parts, enabled ? 255 : 90);
        if (entry.icon) entry.icon->setOpacity(enabled ? 255 : 90);
    }
}

void Hud::setLabel(Action action, std::string const& text) {
    for (auto& entry : m_entries) {
        // only rebuild the label when the text really changes
        if (entry.action != action || entry.text == text) continue;
        entry.text = text;
        ui::setButtonText(entry.parts, text);
        if (entry.icon && action == Action::Saves) {
            entry.parts.label->setPositionX(entry.parts.width / 2 + 8.f);
        }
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
