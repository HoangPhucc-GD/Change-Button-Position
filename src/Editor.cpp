#include "Editor.hpp"
#include "ButtonTracker.hpp"
#include "OffsetMath.hpp"

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/ui/OverlayManager.hpp>

#include <algorithm>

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

    // doi quang duong tren man hinh sang he toa do cua node cha
    CCPoint toParentDelta(CCNode* parent, CCPoint const& from, CCPoint const& to) {
        auto const a = parent->convertToNodeSpace(from);
        auto const b = parent->convertToNodeSpace(to);
        return CCPoint(b.x - a.x, b.y - a.y);
    }

    std::string shortName(std::string const& key) {
        auto last = key.rfind('>');
        if (last == std::string::npos || last == 0) return key;
        auto previous = key.rfind('>', last - 1);
        return previous == std::string::npos ? key : key.substr(previous + 1);
    }
}

Editor& Editor::get() {
    static auto* instance = new Editor();
    return *instance;
}

void Editor::setReady() {
    LayoutStore::get().load();
    m_ready = true;
}

float Editor::gridSize() const {
    return static_cast<float>(Mod::get()->getSettingValue<int64_t>("grid-size"));
}

void Editor::ensureHud() {
    // OverlayManager xoa con khi game nap lai texture -> tao HUD moi
    if (m_hud && m_hud->getParent()) return;
    m_hud = Hud::create();
    OverlayManager::get()->addChild(m_hud.data(), 1000);

    auto const win = CCDirector::get()->getWinSize();
    m_hud->moveFloating(CCPoint(
        Mod::get()->getSavedValue<float>("float-x", 4.f),
        Mod::get()->getSavedValue<float>("float-y", win.height / 2)
    ));
    m_hud->setToolbarAtTop(m_toolbarTop);
    m_hud->setEditing(m_active);
    if (m_grid) m_hud->setLabel(Action::Grid, "LUOI: BAT");
    if (!m_hidden.empty()) m_hud->setLabel(Action::Layer, "HIEN LAI");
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

    // dang choi ma chua tam dung -> tam dung de khong chet
    if (auto play = PlayLayer::get()) {
        if (ButtonTracker::topBlockingIndex(scene) < 0) play->pauseGame(false);
    }

    m_active = true;
    m_scene = scene;
    m_selected = nullptr;
    m_confirmTimer = 0.f;
    m_hud->setEditing(true);
    m_hud->setLabel(Action::ResetAll, "XOA HET");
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
    // doi man hinh -> tu luu va thoat cho an toan
    if (m_active && scene != m_scene.data()) this->stop();

    bool showFloating = Mod::get()->getSettingValue<bool>("show-floating-button");
    if (showFloating && !m_active && PlayLayer::get() &&
        Mod::get()->getSettingValue<bool>("hide-in-gameplay") &&
        ButtonTracker::topBlockingIndex(scene) < 0) {
        showFloating = false;
    }
    m_hud->setFloatingVisible(showFloating && !m_active);
    if (!m_active) return;

    if (m_confirmTimer > 0.f) {
        m_confirmTimer -= dt;
        if (m_confirmTimer <= 0.f) m_hud->setLabel(Action::ResetAll, "XOA HET");
    }

    auto& tracker = ButtonTracker::get();
    auto const buttons = tracker.editableButtons(m_scene.data());
    if (m_selected &&
        std::find(buttons.begin(), buttons.end(), m_selected.data()) == buttons.end()) {
        m_selected = nullptr;
    }
    m_hud->drawOutlines(buttons, m_selected.data());

    if (m_selected) {
        auto state = tracker.stateFor(m_selected.data());
        auto const offset = LayoutStore::get().find(state->key).value_or(CCPoint(0.f, 0.f));
        m_hud->setInfo(fmt::format(
            "{}  x:{:.1f} y:{:.1f}", shortName(state->key), offset.x, offset.y
        ));
    }
    else {
        m_hud->setInfo("Cham vao 1 nut roi keo");
    }
}

CCMenuItem* Editor::pick(CCPoint const& world) {
    // uu tien nut nho nhat de khong bi nut to che mat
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
    // nut dang chon duoc giu neu cung co voi nut tot nhat
    if (selectedArea >= 0.f && selectedArea <= bestArea * 1.05f) return m_selected.data();
    return best;
}

void Editor::moveSelectedTo(CCPoint offset, bool useGrid) {
    if (!m_selected) return;
    auto state = ButtonTracker::get().stateFor(m_selected.data());
    if (useGrid && m_grid) {
        // hut vi tri cuoi cung vao luoi de de can thang hang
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
    // an lop tren cung (vd menu tam dung) de chinh nut o phia duoi
    auto layer = static_cast<CCNode*>(m_scene->getChildren()->objectAtIndex(top));
    layer->setVisible(false);
    m_hidden.emplace_back(layer);
    m_selected = nullptr;
    m_hud->setLabel(Action::Layer, "HIEN LAI");
}

void Editor::showHiddenLayers() {
    for (auto& layer : m_hidden) layer->setVisible(true);
    m_hidden.clear();
    m_selected = nullptr;
    if (m_hud) m_hud->setLabel(Action::Layer, "AN LOP TREN");
}

void Editor::run(Action action) {
    auto& store = LayoutStore::get();
    auto& tracker = ButtonTracker::get();
    switch (action) {
        case Action::Done: this->stop(); break;
        case Action::Undo: store.undo(); break;
        case Action::Grid:
            m_grid = !m_grid;
            m_hud->setLabel(Action::Grid, m_grid ? "LUOI: BAT" : "LUOI: TAT");
            break;
        case Action::Layer: this->toggleTopLayer(); break;
        case Action::ResetOne:
            if (m_selected) store.reset({ tracker.stateFor(m_selected.data())->key });
            break;
        case Action::ResetScreen: {
            std::vector<std::string> keys;
            for (auto item : tracker.editableButtons(m_scene.data())) {
                keys.push_back(tracker.stateFor(item)->key);
            }
            store.reset(keys); // key trung chi duoc ghi 1 lan
            break;
        }
        case Action::ResetAll:
            // phai bam 2 lan trong 3 giay
            if (m_confirmTimer > 0.f) {
                store.resetAll();
                m_confirmTimer = 0.f;
                m_hud->setLabel(Action::ResetAll, "XOA HET");
            }
            else {
                m_confirmTimer = 3.f;
                m_hud->setLabel(Action::ResetAll, "BAM LAI!");
            }
            break;
        case Action::Left: this->nudge(-1.f, 0.f); break;
        case Action::Right: this->nudge(1.f, 0.f); break;
        case Action::Up: this->nudge(0.f, 1.f); break;
        case Action::Down: this->nudge(0.f, -1.f); break;
        case Action::Swap:
            m_toolbarTop = !m_toolbarTop;
            m_hud->setToolbarAtTop(m_toolbarTop);
            break;
        case Action::None: break;
    }
}

bool Editor::handleTouch(CCTouch* touch, unsigned int type) {
    if (!m_ready || !m_hud) return false;

    if (type == TOUCH_BEGAN) {
        // don du lieu cu neu lan cham truoc khong bao gio ket thuc
        m_owned.erase(touch);
        if (touch == m_primary) {
            m_primary = nullptr;
            m_drag = Drag::None;
        }
        auto const world = touch->getLocation();
        if (!m_active && !m_hud->hitFloating(world)) return false;
        m_owned.insert(touch);
        if (!m_primary) { // ngon tay thu 2 bi bo qua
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
    if (m_hud->hitToolbar(world)) {
        m_drag = Drag::Toolbar;
        m_pressed = m_hud->actionAt(world);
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
    // cham nhe chi de chon, khong lam xe dich nut
    if (!m_moved && dx * dx + dy * dy < DRAG_THRESHOLD * DRAG_THRESHOLD) return;
    m_moved = true;

    if (m_drag == Drag::Floating) {
        m_hud->moveFloating(CCPoint(m_startFloating.x + dx, m_startFloating.y + dy));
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
    else if (drag == Drag::Toolbar && !cancelled && m_active &&
             m_pressed != Action::None && m_hud->actionAt(world) == m_pressed) {
        this->run(m_pressed);
    }
}
