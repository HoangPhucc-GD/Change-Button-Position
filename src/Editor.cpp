#include "Editor.hpp"
#include "ButtonTracker.hpp"
#include "OffsetMath.hpp"
#include "Popups.hpp"
#include "SaveStore.hpp"

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/ui/OverlayManager.hpp>

#include <algorithm>
#include <cctype>

using namespace geode::prelude;

namespace {
    constexpr float DRAG_THRESHOLD = 3.f;

    // ccTouchType: 0 began, 1 moved, 2 ended, 3 cancelled
    constexpr unsigned int TOUCH_BEGAN = 0;
    constexpr unsigned int TOUCH_MOVED = 1;
    constexpr unsigned int TOUCH_CANCELLED = 3;

    CCScene* stableScene() {
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene || typeinfo_cast<CCTransitionScene*>(scene)) return nullptr;
        return scene;
    }

    // convert a screen movement into the parent node's coordinates
    CCPoint toParentDelta(CCNode* parent, CCPoint const& from, CCPoint const& to) {
        auto const a = parent->convertToNodeSpace(from);
        auto const b = parent->convertToNodeSpace(to);
        return CCPoint(b.x - a.x, b.y - a.y);
    }

    // readable name of a button, taken from the last part of its key
    std::string friendlyName(std::string const& key) {
        auto const split = key.rfind('>');
        auto name = split == std::string::npos ? key : key.substr(split + 1);
        if (!name.empty() && name.front() == '@') {
            name.erase(0, 1);
            // compiler type names look like "class X" or "21CCMenuItemSpriteExtra"
            if (name.starts_with("class ")) name.erase(0, 6);
            while (!name.empty() && std::isdigit(static_cast<unsigned char>(name.front()))) {
                name.erase(0, 1);
            }
        }
        return name;
    }
}

Editor& Editor::get() {
    static auto* instance = new Editor();
    return *instance;
}

void Editor::setReady() {
    LayoutStore::get().load();
    SaveStore::get().load();
    m_ready = true;
}

float Editor::gridSize() const {
    return static_cast<float>(Mod::get()->getSettingValue<int64_t>("grid-size"));
}

void Editor::ensureHud() {
    // OverlayManager drops its children when textures reload -> new HUD
    if (m_hud && m_hud->getParent()) return;
    m_hud = Hud::create();
    OverlayManager::get()->addChild(m_hud.data(), 1000);

    auto const win = CCDirector::get()->getWinSize();
    m_hud->moveFloating(CCPoint(
        Mod::get()->getSavedValue<float>("float-x", 4.f),
        Mod::get()->getSavedValue<float>("float-y", win.height / 2)
    ));
    auto const fallback = m_hud->defaultPanelTopLeft();
    m_hud->setCollapsed(m_collapsed);
    m_hud->movePanel(CCPoint(
        Mod::get()->getSavedValue<float>("panel-x", fallback.x),
        Mod::get()->getSavedValue<float>("panel-y", fallback.y)
    ));
    m_hud->setEditing(m_active);
}

void Editor::toggle() {
    if (!m_ready) return;
    if (m_active) this->stop();
    else this->start();
}

void Editor::start() {
    auto scene = stableScene();
    if (!scene) return;
    this->ensureHud();

    // pause first when opened during gameplay, so the player doesn't die
    if (auto play = PlayLayer::get()) {
        if (ButtonTracker::topBlockingIndex(scene) < 0) play->pauseGame(false);
    }

    m_active = true;
    m_scene = scene;
    m_selected = nullptr;
    m_confirmTimer = 0.f;
    m_flashTimer = 0.f;
    m_hud->setEditing(true);
    this->updatePanel();
}

void Editor::stop() {
    this->showHiddenLayers();
    m_active = false;
    m_selected = nullptr;
    m_scene = nullptr;
    m_drag = Drag::None;
    if (m_hud) m_hud->setEditing(false);
    LayoutStore::get().save();
}

void Editor::tick(float dt) {
    if (!m_ready) return;
    this->ensureHud();

    auto scene = CCDirector::get()->getRunningScene();
    // the scene changed -> save and leave edit mode to be safe
    if (m_active && scene != m_scene.data()) this->stop();

    bool showFloating = Mod::get()->getSettingValue<bool>("show-floating-button");
    if (showFloating && !m_active && PlayLayer::get() &&
        Mod::get()->getSettingValue<bool>("hide-in-gameplay") &&
        ButtonTracker::topBlockingIndex(scene) < 0) {
        showFloating = false;
    }
    m_hud->setFloatingVisible(showFloating && !m_active);
    if (!m_active) return;

    // while one of the mod's popups is open, hide the panel and let the popup
    // receive the touches (see handleTouch)
    bool const suspended = popups::openCount() > 0;
    m_hud->setEditing(!suspended);
    if (suspended) return;

    if (m_confirmTimer > 0.f) m_confirmTimer -= dt;
    if (m_flashTimer > 0.f) m_flashTimer -= dt;

    auto& tracker = ButtonTracker::get();
    auto const buttons = tracker.editableButtons(m_scene.data());
    if (m_selected &&
        std::find(buttons.begin(), buttons.end(), m_selected.data()) == buttons.end()) {
        m_selected = nullptr;
    }
    m_hud->drawOutlines(
        buttons, m_selected.data(), m_drag == Drag::Button && m_moved
    );
    this->updatePanel();
}

void Editor::flash(std::string text) {
    m_flash = std::move(text);
    m_flashTimer = 3.f;
}

void Editor::openSaves() {
    if (auto popup = SavesPopup::create(0)) popup->show();
}

void Editor::openInfo() {
    if (auto popup = InfoPopup::create()) popup->show();
}

void Editor::updatePanel() {
    auto& store = LayoutStore::get();
    bool const hasSelection = m_selected.data() != nullptr;
    bool const hiding = !m_hidden.empty();
    bool const hasPopup = ButtonTracker::topBlockingIndex(m_scene.data()) >= 0;
    bool const confirming = m_confirmTimer > 0.f;

    m_hud->setLabel(Action::Collapse, m_collapsed ? "+" : "-");
    m_hud->setState(Action::Undo, store.canUndo(), false);
    m_hud->setLabel(Action::Grid, m_grid ? "GRID: ON" : "GRID: OFF");
    m_hud->setState(Action::Grid, true, m_grid);
    m_hud->setLabel(Action::Layer, hiding ? "SHOW TOP" : "HIDE TOP");
    m_hud->setState(Action::Layer, hiding || hasPopup, hiding);
    for (auto action : { Action::ResetOne, Action::Left, Action::Down,
                         Action::Right, Action::Up }) {
        m_hud->setState(action, hasSelection, false);
    }
    m_hud->setLabel(Action::ResetAll, confirming ? "TAP AGAIN!" : "RESET ALL");
    m_hud->setState(Action::ResetAll, true, confirming);
    m_hud->setState(Action::Saves, true, false);

    // a recent message (saved, loaded, deleted) has priority over the hint
    if (m_flashTimer > 0.f) {
        m_hud->setStatus(m_flash);
        return;
    }
    if (!hasSelection) {
        m_hud->setStatus("Tap a button, then drag it");
        return;
    }
    auto state = ButtonTracker::get().stateFor(m_selected.data());
    auto const offset = store.find(state->key).value_or(CCPoint(0.f, 0.f));
    m_hud->setStatus(fmt::format(
        "{}   X {:+.1f}  Y {:+.1f}", friendlyName(state->key), offset.x, offset.y
    ));
}

CCMenuItem* Editor::pick(CCPoint const& world) {
    // prefer the smallest button so large ones don't block it
    CCMenuItem* best = nullptr;
    float bestArea = 0.f;
    float selectedArea = -1.f;
    for (auto item : ButtonTracker::get().editableButtons(m_scene.data())) {
        auto const rect = ButtonTracker::worldRect(item);
        float const area = rect.size.width * rect.size.height;
        if (area < 1.f || !rect.containsPoint(world)) continue;
        if (item == m_selected.data()) selectedArea = area;
        if (!best || area <= bestArea) {
            best = item;
            bestArea = area;
        }
    }
    // keep the current selection if it is about the same size as the best hit
    if (selectedArea >= 0.f && selectedArea <= bestArea * 1.05f) return m_selected.data();
    return best;
}

void Editor::moveSelectedTo(CCPoint offset, bool useGrid) {
    if (!m_selected) return;
    auto state = ButtonTracker::get().stateFor(m_selected.data());
    if (useGrid && m_grid) {
        // snap the final position to the grid so buttons line up
        auto const pos = m_selected->getPosition();
        auto const base = layoutmath::currentBase(state->track, { pos.x, pos.y });
        offset.x = layoutmath::snap(base.x + offset.x, this->gridSize()) - base.x;
        offset.y = layoutmath::snap(base.y + offset.y, this->gridSize()) - base.y;
    }
    LayoutStore::get().set(state->key, offset);
}

void Editor::nudge(float x, float y) {
    if (!m_selected || !m_selected->getParent()) return;
    float const step = m_grid ? this->gridSize() : 1.f;
    auto const delta = toParentDelta(
        m_selected->getParent(), CCPoint(0.f, 0.f), CCPoint(x * step, y * step)
    );
    auto const key = ButtonTracker::get().stateFor(m_selected.data())->key;
    auto& store = LayoutStore::get();
    auto const before = store.find(key);
    auto const old = before.value_or(CCPoint(0.f, 0.f));
    this->moveSelectedTo(CCPoint(old.x + delta.x, old.y + delta.y), false);
    store.pushUndo({ { key, before } });
}

void Editor::toggleTopLayer() {
    if (!m_hidden.empty()) {
        this->showHiddenLayers();
        return;
    }
    int const top = ButtonTracker::topBlockingIndex(m_scene.data());
    if (top < 0) return;
    // hide the top layer (e.g. pause menu) to edit the buttons under it
    auto layer = static_cast<CCNode*>(m_scene->getChildren()->objectAtIndex(top));
    layer->setVisible(false);
    m_hidden.emplace_back(layer);
    m_selected = nullptr;
}

void Editor::showHiddenLayers() {
    for (auto& layer : m_hidden) layer->setVisible(true);
    m_hidden.clear();
    m_selected = nullptr;
}

void Editor::run(Action action) {
    auto& store = LayoutStore::get();
    auto& tracker = ButtonTracker::get();
    switch (action) {
        case Action::Done: this->stop(); break;
        case Action::Undo: store.undo(); break;
        case Action::Grid: m_grid = !m_grid; break;
        case Action::Saves: this->openSaves(); break;
        case Action::Info: this->openInfo(); break;
        case Action::Collapse:
            m_collapsed = !m_collapsed;
            m_hud->setCollapsed(m_collapsed);
            break;
        case Action::Layer: this->toggleTopLayer(); break;
        case Action::ResetOne:
            if (m_selected) store.reset({ tracker.stateFor(m_selected.data())->key });
            break;
        case Action::ResetPage: {
            std::vector<std::string> keys;
            for (auto item : tracker.editableButtons(m_scene.data())) {
                keys.push_back(tracker.stateFor(item)->key);
            }
            store.reset(keys); // duplicate keys are only recorded once
            break;
        }
        case Action::ResetAll:
            // needs two taps within 3 seconds
            if (m_confirmTimer > 0.f) {
                store.resetAll();
                m_confirmTimer = 0.f;
            }
            else m_confirmTimer = 3.f;
            break;
        case Action::Left: this->nudge(-1.f, 0.f); break;
        case Action::Right: this->nudge(1.f, 0.f); break;
        case Action::Up: this->nudge(0.f, 1.f); break;
        case Action::Down: this->nudge(0.f, -1.f); break;
        case Action::None: break;
    }
}

bool Editor::handleTouch(CCTouch* touch, unsigned int type) {
    if (!m_ready || !m_hud) return false;

    if (type == TOUCH_BEGAN) {
        // clear stale data if an earlier touch never ended
        m_owned.erase(touch);
        if (touch == m_primary) {
            m_primary = nullptr;
            m_drag = Drag::None;
        }
        auto const world = touch->getLocation();
        if (!m_active && !m_hud->hitFloating(world)) return false;
        // a popup of this mod is open: it needs the touches, so don't take them
        if (m_active && popups::openCount() > 0) return false;
        m_owned.insert(touch);
        if (!m_primary) { // a second finger is ignored
            m_primary = touch;
            this->touchBegan(world);
        }
        return true;
    }

    if (!m_owned.contains(touch)) return false;
    if (type == TOUCH_MOVED) {
        if (touch == m_primary) this->touchMoved(touch->getLocation());
    }
    else {
        m_owned.erase(touch);
        if (touch == m_primary) {
            m_primary = nullptr;
            this->touchEnded(touch->getLocation(), type == TOUCH_CANCELLED);
        }
    }
    return true;
}

void Editor::touchBegan(CCPoint const& world) {
    m_startTouch = world;
    m_moved = false;
    m_drag = Drag::None;
    m_pressed = Action::None;

    if (!m_active) {
        m_drag = Drag::Floating;
        m_startFloating = m_hud->floatingPosition();
        return;
    }
    if (m_hud->hitPanel(world)) {
        m_pressed = m_hud->actionAt(world);
        if (m_pressed != Action::None) {
            m_drag = Drag::PanelButton;
            m_hud->setPressed(m_pressed);
        }
        else { // empty space or title: drag the whole panel
            m_drag = Drag::Panel;
            m_startPanel = m_hud->panelTopLeft();
        }
        return;
    }
    m_selected = this->pick(world);
    if (!m_selected) return;
    m_drag = Drag::Button;
    m_dragKey = ButtonTracker::get().stateFor(m_selected.data())->key;
    m_before = LayoutStore::get().find(m_dragKey);
    m_startOffset = m_before.value_or(CCPoint(0.f, 0.f));
}

void Editor::touchMoved(CCPoint const& world) {
    float const dx = world.x - m_startTouch.x;
    float const dy = world.y - m_startTouch.y;
    // a light tap only selects and never nudges the button
    if (!m_moved && dx * dx + dy * dy < DRAG_THRESHOLD * DRAG_THRESHOLD) return;
    m_moved = true;

    if (m_drag == Drag::Floating) {
        m_hud->moveFloating(CCPoint(m_startFloating.x + dx, m_startFloating.y + dy));
    }
    else if (m_drag == Drag::Panel) {
        m_hud->movePanel(CCPoint(m_startPanel.x + dx, m_startPanel.y + dy));
    }
    else if (m_drag == Drag::PanelButton) {
        m_hud->setPressed(
            m_hud->actionAt(world) == m_pressed ? m_pressed : Action::None
        );
    }
    else if (m_drag == Drag::Button && m_selected && m_selected->getParent()) {
        auto const delta = toParentDelta(m_selected->getParent(), m_startTouch, world);
        this->moveSelectedTo(
            CCPoint(m_startOffset.x + delta.x, m_startOffset.y + delta.y), true
        );
    }
}

void Editor::touchEnded(CCPoint const& world, bool cancelled) {
    auto const drag = m_drag;
    m_drag = Drag::None;
    m_hud->setPressed(Action::None); // restore size before hit testing

    if (drag == Drag::Floating) {
        if (m_moved) {
            auto const pos = m_hud->floatingPosition();
            Mod::get()->setSavedValue<float>("float-x", pos.x);
            Mod::get()->setSavedValue<float>("float-y", pos.y);
        }
        else if (!cancelled) this->toggle();
    }
    else if (drag == Drag::Button && m_moved) {
        LayoutStore::get().pushUndo({ { m_dragKey, m_before } });
    }
    else if (drag == Drag::Panel && m_moved) {
        auto const pos = m_hud->panelTopLeft();
        Mod::get()->setSavedValue<float>("panel-x", pos.x);
        Mod::get()->setSavedValue<float>("panel-y", pos.y);
    }
    else if (drag == Drag::PanelButton && !cancelled && m_active &&
             m_pressed != Action::None && m_hud->actionAt(world) == m_pressed) {
        this->run(m_pressed);
    }
}
