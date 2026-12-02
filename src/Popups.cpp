#include "Popups.hpp"
#include "Editor.hpp"
#include "LayoutStore.hpp"
#include "SaveStore.hpp"

#include <Geode/utils/web.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace {
    int g_open = 0;

    // saves list popup
    constexpr float LIST_W = 340.f;
    constexpr float LIST_H = 250.f;
    constexpr int PER_PAGE = 4;
    constexpr float ROW_W = 300.f;
    constexpr float ROW_H = 36.f;
    constexpr float BOTTOM_Y = 26.f;

    // name popup
    constexpr float NAME_W = 300.f;
    constexpr float NAME_H = 170.f;

    // info popup
    constexpr float INFO_W = 340.f;
    constexpr float INFO_H = 262.f;
    char const* const DISCORD_URL = "https://discord.gg/xppM27hKrt";

    // popup coordinates (origin bottom-left) -> offset from the popup center
    CCPoint fromCenter(float width, float height, float x, float y) {
        return CCPoint(x - width / 2, y - height / 2);
    }

    CCMenuItemSpriteExtra* makeItem(
        ui::Button const& button, std::function<void()> action
    ) {
        return CCMenuItemExt::createSpriteExtra(
            button.node, [action = std::move(action)](CCMenuItemSpriteExtra*) { action(); }
        );
    }
}

int popups::openCount() {
    return g_open;
}

// ---------------------------------------------------------------- SavesPopup

SavesPopup* SavesPopup::create(int page) {
    auto ret = new SavesPopup();
    if (ret->init(page)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

SavesPopup::~SavesPopup() {
    if (m_counted) --g_open;
}

bool SavesPopup::init(int page) {
    if (!Popup::init(LIST_W, LIST_H)) return false;
    m_counted = true;
    ++g_open;

    this->setID("saves-popup"_spr);
    this->setTitle("Saves");
    auto at = [](float x, float y) { return fromCenter(LIST_W, LIST_H, x, y); };

    auto const& saves = SaveStore::get().all();
    int const total = static_cast<int>(saves.size());
    m_pages = std::max(1, (total + PER_PAGE - 1) / PER_PAGE);
    m_page = std::clamp(page, 0, m_pages - 1);
    m_pageNodes.assign(m_pages, {});

    if (total == 0) {
        // an empty list tells the player what to do next
        auto title = CCLabelBMFont::create("No saves yet", "bigFont.fnt");
        title->setScale(.6f);
        title->setID("empty-title"_spr);
        m_mainLayer->addChildAtPosition(title, Anchor::Center, CCPoint(0.f, 16.f));
        auto hint = CCLabelBMFont::create("Tap SAVE to keep your current layout", "bigFont.fnt");
        hint->limitLabelWidth(LIST_W - 40.f, .4f, .1f);
        hint->setColor(ui::SOFT_TEXT);
        hint->setID("empty-hint"_spr);
        m_mainLayer->addChildAtPosition(hint, Anchor::Center, CCPoint(0.f, -8.f));
    }

    for (int i = 0; i < total; ++i) {
        auto const& save = saves[i];
        int const pageIndex = i / PER_PAGE;
        float const y = LIST_H - 58.f - (i % PER_PAGE) * 40.f;

        // the row itself: background, name and a small subtitle
        auto row = CCNode::create();
        row->setContentSize(CCSize(ROW_W, ROW_H));
        row->setAnchorPoint(CCPoint(.5f, .5f));
        row->setID("save-row"_spr);
        if (auto background = ui::roundedBox(ROW_W, ROW_H, ui::ROW, 255)) {
            row->addChild(background, 0);
        }
        auto name = CCLabelBMFont::create(save.name.c_str(), "bigFont.fnt");
        name->limitLabelWidth(150.f, .55f, .15f);
        name->setAnchorPoint(CCPoint(0.f, .5f));
        name->setPosition(CCPoint(12.f, ROW_H / 2 + 7.f));
        row->addChild(name, 1);
        auto count = save.offsets.size();
        auto detail = CCLabelBMFont::create(
            fmt::format("{} {} moved", count, count == 1 ? "button" : "buttons").c_str(),
            "bigFont.fnt"
        );
        detail->limitLabelWidth(150.f, .3f, .1f);
        detail->setColor(ui::SOFT_TEXT);
        detail->setAnchorPoint(CCPoint(0.f, .5f));
        detail->setPosition(CCPoint(12.f, ROW_H / 2 - 9.f));
        row->addChild(detail, 1);
        m_mainLayer->addChildAtPosition(row, Anchor::Center, at(LIST_W / 2, y));
        m_pageNodes[pageIndex].push_back(row);

        // LOAD and DELETE sit on the right side of the row
        float const rightEdge = LIST_W / 2 + ROW_W / 2 - 8.f;
        auto removeButton = ui::makeButton("DELETE", 62.f, 24.f, ui::DANGER);
        auto loadButton = ui::makeButton("LOAD", 56.f, 24.f, ui::GREEN);

        std::string const saveName = save.name;
        auto loadItem = makeItem(loadButton, [this, saveName] { this->onLoad(saveName); });
        auto removeItem = makeItem(removeButton, [this, i] { this->onDelete(i); });
        loadItem->setID("load-button"_spr);
        removeItem->setID("delete-button"_spr);
        m_buttonMenu->addChildAtPosition(loadItem, Anchor::Center,
            at(rightEdge - 62.f - 6.f - 28.f, y));
        m_buttonMenu->addChildAtPosition(removeItem, Anchor::Center,
            at(rightEdge - 31.f, y));
        m_pageNodes[pageIndex].push_back(loadItem);
        m_pageNodes[pageIndex].push_back(removeItem);
        m_rows.push_back({ save.name, removeButton });
    }

    // bottom row: page arrows on the left, SAVE on the right
    auto previous = makeItem(ui::makeButton("<", 26.f, 24.f, ui::STEEL, .5f), [this] {
        this->showPage(m_page - 1);
    });
    auto next = makeItem(ui::makeButton(">", 26.f, 24.f, ui::STEEL, .5f), [this] {
        this->showPage(m_page + 1);
    });
    previous->setID("previous-page-button"_spr);
    next->setID("next-page-button"_spr);
    m_buttonMenu->addChildAtPosition(previous, Anchor::Center, at(36.f, BOTTOM_Y));
    m_buttonMenu->addChildAtPosition(next, Anchor::Center, at(100.f, BOTTOM_Y));
    m_pageLabel = CCLabelBMFont::create("1/1", "bigFont.fnt");
    m_pageLabel->setScale(.5f);
    m_pageLabel->setID("page-label"_spr);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Center, at(68.f, BOTTOM_Y));
    m_navNodes = { previous, next, m_pageLabel };

    auto saveItem = makeItem(
        ui::makeButton("SAVE", 110.f, 28.f, ui::GOLD, .5f), [this] { this->onSave(); }
    );
    saveItem->setID("save-button"_spr);
    m_buttonMenu->addChildAtPosition(
        saveItem, Anchor::Center, at(LIST_W - 22.f - 55.f, BOTTOM_Y)
    );

    this->showPage(m_page);
    return true;
}

void SavesPopup::showPage(int page) {
    m_page = std::clamp(page, 0, m_pages - 1);
    for (int p = 0; p < static_cast<int>(m_pageNodes.size()); ++p) {
        for (auto node : m_pageNodes[p]) node->setVisible(p == m_page);
    }
    for (auto node : m_navNodes) node->setVisible(m_pages > 1);
    if (m_pageLabel) {
        m_pageLabel->setString(fmt::format("{}/{}", m_page + 1, m_pages).c_str());
    }
    this->setConfirm(-1);
}

void SavesPopup::setConfirm(int index) {
    // put the previous DELETE button back to normal
    if (m_confirm >= 0 && m_confirm < static_cast<int>(m_rows.size())) {
        auto& old = m_rows[m_confirm].remove;
        ui::setButtonText(old, "DELETE");
        ui::setButtonColor(old, ui::DANGER);
    }
    m_confirm = index;
    if (index >= 0 && index < static_cast<int>(m_rows.size())) {
        auto& button = m_rows[index].remove;
        ui::setButtonText(button, "SURE?");
        ui::setButtonColor(button, ui::CONFIRM);
    }
}

void SavesPopup::onLoad(std::string const& name) {
    if (auto saved = SaveStore::get().find(name)) {
        LayoutStore::get().replaceAll(saved->offsets); // one undo step
        LayoutStore::get().save();
        Editor::get().flash("Loaded: " + name);
    }
    this->onClose(nullptr);
}

void SavesPopup::onDelete(int index) {
    if (index < 0 || index >= static_cast<int>(m_rows.size())) return;
    // the first tap only asks "SURE?", the second one deletes
    if (m_confirm != index) {
        this->setConfirm(index);
        return;
    }
    auto const name = m_rows[index].name;
    SaveStore::get().remove(name);
    Editor::get().flash("Deleted: " + name);
    this->reopen(m_page);
}

void SavesPopup::onSave() {
    // keep this popup alive until the name popup reports back
    Ref<SavesPopup> self = this;
    auto popup = SaveNamePopup::create([self](std::string const&) {
        int const last = static_cast<int>(
            (SaveStore::get().all().size() - 1) / PER_PAGE
        );
        self->reopen(last); // show the list again, on the page with the new save
    });
    if (popup) popup->show();
}

void SavesPopup::reopen(int page) {
    this->onClose(nullptr);
    if (auto popup = SavesPopup::create(page)) popup->show();
}

// ----------------------------------------------------------------- InfoPopup

InfoPopup* InfoPopup::create() {
    auto ret = new InfoPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

InfoPopup::~InfoPopup() {
    if (m_counted) --g_open;
}

bool InfoPopup::init() {
    if (!Popup::init(INFO_W, INFO_H)) return false;
    m_counted = true;
    ++g_open;

    this->setID("info-popup"_spr);
    this->setTitle("How to use");
    auto at = [](float x, float y) { return fromCenter(INFO_W, INFO_H, x, y); };

    auto summary = CCLabelBMFont::create(
        "Move most of the game's buttons wherever you like.", "bigFont.fnt"
    );
    summary->limitLabelWidth(INFO_W - 40.f, .42f, .1f);
    summary->setColor(ui::SOFT_TEXT);
    summary->setID("summary"_spr);
    m_mainLayer->addChildAtPosition(summary, Anchor::Center, at(INFO_W / 2, INFO_H - 52.f));

    char const* const lines[] = {
        "1. Tap the icon button (or press F8).",
        "2. Tap a button, then drag it where you want.",
        "3. Tap DONE to save your changes.",
        "Drag the panel to move it. Tap - to shrink it.",
        "Gameplay buttons: pause, open this, tap HIDE TOP.",
        "UNDO goes back. RESET clears your changes.",
        "SAVES keeps named layouts to load later.",
    };
    float y = INFO_H - 80.f;
    for (auto line : lines) {
        auto label = CCLabelBMFont::create(line, "bigFont.fnt");
        label->limitLabelWidth(INFO_W - 52.f, .4f, .1f);
        label->setAnchorPoint(CCPoint(0.f, .5f));
        label->setID("info-line"_spr);
        m_mainLayer->addChildAtPosition(label, Anchor::Center, at(26.f, y));
        y -= 17.f;
    }

    // bottom-left: the Discord button, with the address written next to it
    auto discord = makeItem(
        ui::makeButton("DISCORD", 96.f, 28.f, ui::DISCORD, .45f),
        [] { utils::web::openLinkInBrowser(DISCORD_URL); }
    );
    discord->setID("discord-button"_spr);
    m_buttonMenu->addChildAtPosition(discord, Anchor::Center, at(20.f + 48.f, 28.f));

    auto help = CCLabelBMFont::create("Questions, ideas or bugs?", "bigFont.fnt");
    help->limitLabelWidth(INFO_W - 140.f, .38f, .1f);
    help->setAnchorPoint(CCPoint(0.f, .5f));
    help->setID("discord-help"_spr);
    m_mainLayer->addChildAtPosition(help, Anchor::Center, at(128.f, 35.f));
    auto address = CCLabelBMFont::create("discord.gg/xppM27hKrt", "bigFont.fnt");
    address->limitLabelWidth(INFO_W - 140.f, .3f, .1f);
    address->setColor(ui::SOFT_TEXT);
    address->setAnchorPoint(CCPoint(0.f, .5f));
    address->setID("discord-address"_spr);
    m_mainLayer->addChildAtPosition(address, Anchor::Center, at(128.f, 21.f));
    return true;
}

// ------------------------------------------------------------ SaveNamePopup

SaveNamePopup* SaveNamePopup::create(std::function<void(std::string const&)> onSaved) {
    auto ret = new SaveNamePopup();
    if (ret->init(std::move(onSaved))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

SaveNamePopup::~SaveNamePopup() {
    if (m_counted) --g_open;
}

bool SaveNamePopup::init(std::function<void(std::string const&)> onSaved) {
    if (!Popup::init(NAME_W, NAME_H)) return false;
    m_counted = true;
    ++g_open;
    m_onSaved = std::move(onSaved);

    this->setID("save-name-popup"_spr);
    this->setTitle("Name your save");
    auto at = [](float x, float y) { return fromCenter(NAME_W, NAME_H, x, y); };
    auto const fallback = SaveStore::get().defaultName();

    // the default name is the placeholder: leave the box empty to use it
    m_input = TextInput::create(220.f, fallback, "bigFont.fnt");
    m_input->setID("name-input"_spr);
    m_input->setMaxCharCount(20);
    m_input->setFilter("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 _-.");
    m_input->setEnterCallback([this](std::string const&) { this->confirm(); });
    m_mainLayer->addChildAtPosition(m_input, Anchor::Center, at(NAME_W / 2, 100.f));

    auto hint = CCLabelBMFont::create(
        fmt::format("Leave it empty to use {}", fallback).c_str(), "bigFont.fnt"
    );
    hint->limitLabelWidth(NAME_W - 40.f, .4f, .1f);
    hint->setColor(ui::SOFT_TEXT);
    hint->setID("name-hint"_spr);
    m_mainLayer->addChildAtPosition(hint, Anchor::Center, at(NAME_W / 2, 72.f));

    auto cancel = makeItem(
        ui::makeButton("CANCEL", 100.f, 28.f, ui::STEEL, .5f),
        [this] { this->onClose(nullptr); }
    );
    auto save = makeItem(
        ui::makeButton("SAVE", 100.f, 28.f, ui::GOLD, .5f), [this] { this->confirm(); }
    );
    cancel->setID("cancel-button"_spr);
    save->setID("confirm-button"_spr);
    m_buttonMenu->addChildAtPosition(cancel, Anchor::Center, at(NAME_W / 2 - 62.f, 34.f));
    m_buttonMenu->addChildAtPosition(save, Anchor::Center, at(NAME_W / 2 + 62.f, 34.f));
    return true;
}

void SaveNamePopup::confirm() {
    // SaveStore turns an empty (or blank) name into "Save N"
    std::string const typed = m_input ? std::string(m_input->getString().c_str()) : std::string();
    auto const name = SaveStore::get().add(typed, LayoutStore::get().offsets());
    Editor::get().flash("Saved: " + name);

    // `this` can be freed by onClose, so only locals are used after it
    auto callback = std::move(m_onSaved);
    this->onClose(nullptr);
    if (callback) callback(name);
}
