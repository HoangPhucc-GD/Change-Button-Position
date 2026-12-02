#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include "Ui.hpp"
#include <functional>
#include <string>
#include <vector>

namespace popups {
    // how many of the mod's popups are open right now
    int openCount();
}

// The list of saved layouts, with a SAVE button
class SavesPopup : public geode::Popup {
public:
    static SavesPopup* create(int page = 0);
    ~SavesPopup();

protected:
    bool init(int page);

private:
    struct Row {
        std::string name;
        ui::Button remove;
    };

    void showPage(int page);
    void setConfirm(int index);
    void onLoad(std::string const& name);
    void onDelete(int index);
    void onSave();
    void reopen(int page);

    std::vector<Row> m_rows;
    std::vector<std::vector<cocos2d::CCNode*>> m_pageNodes; // what each page shows
    std::vector<cocos2d::CCNode*> m_navNodes;               // page arrows
    cocos2d::CCLabelBMFont* m_pageLabel = nullptr;
    int m_page = 0;
    int m_pages = 1;
    int m_confirm = -1; // row whose DELETE button is waiting for a second tap
    bool m_counted = false;
};

// "How to use" with a Discord button
class InfoPopup : public geode::Popup {
public:
    static InfoPopup* create();
    ~InfoPopup();

protected:
    bool init();

private:
    bool m_counted = false;
};

// Asks for a name before saving. Empty name = "Save 1", "Save 2", ...
class SaveNamePopup : public geode::Popup {
public:
    static SaveNamePopup* create(std::function<void(std::string const&)> onSaved);
    ~SaveNamePopup();

protected:
    bool init(std::function<void(std::string const&)> onSaved);

private:
    void confirm();

    geode::TextInput* m_input = nullptr;
    std::function<void(std::string const&)> m_onSaved;
    bool m_counted = false;
};
