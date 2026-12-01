#include "SaveStore.hpp"
#include <matjson/std.hpp>
#include <algorithm>
#include <cctype>
#include <map>

using namespace geode::prelude;

namespace {
    using RawOffsets = std::map<std::string, std::vector<double>>;
    constexpr size_t MAX_NAME = 20;

    std::string lower(std::string text) {
        for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return text;
    }

    std::string trim(std::string const& text) {
        auto const first = text.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return {};
        auto const last = text.find_last_not_of(" \t\r\n");
        return text.substr(first, last - first + 1);
    }
}

SaveStore& SaveStore::get() {
    // never deleted on purpose: avoids destruction-order crashes on exit
    static auto* instance = new SaveStore();
    return *instance;
}

bool SaveStore::exists(std::string const& name) const {
    auto const wanted = lower(name);
    return std::any_of(m_saves.begin(), m_saves.end(), [&](SavedLayout const& save) {
        return lower(save.name) == wanted;
    });
}

SavedLayout const* SaveStore::find(std::string const& name) const {
    for (auto const& save : m_saves) {
        if (save.name == name) return &save;
    }
    return nullptr;
}

std::string SaveStore::defaultName() const {
    for (int n = 1;; ++n) {
        auto name = "Save " + std::to_string(n);
        if (!this->exists(name)) return name;
    }
}

std::string SaveStore::add(std::string name, LayoutStore::Offsets offsets) {
    name = trim(name);
    if (name.size() > MAX_NAME) name.resize(MAX_NAME);
    if (name.empty()) name = this->defaultName();

    // never overwrite an existing save by accident
    if (this->exists(name)) {
        auto const base = name;
        for (int n = 2; this->exists(name); ++n) {
            name = base + " (" + std::to_string(n) + ")";
        }
    }
    m_saves.push_back({ name, std::move(offsets) });
    this->persist();
    return name;
}

bool SaveStore::remove(std::string const& name) {
    auto it = std::find_if(m_saves.begin(), m_saves.end(), [&](SavedLayout const& save) {
        return save.name == name;
    });
    if (it == m_saves.end()) return false;
    m_saves.erase(it);
    this->persist();
    return true;
}

void SaveStore::load() {
    m_saves.clear();
    auto const order = Mod::get()->getSavedValue<std::vector<std::string>>("save-order");
    auto const data = Mod::get()->getSavedValue<std::map<std::string, RawOffsets>>("save-data");
    for (auto const& name : order) {
        auto it = data.find(name);
        if (it == data.end()) continue;
        SavedLayout save;
        save.name = name;
        for (auto const& [key, value] : it->second) {
            if (value.size() != 2) continue;
            save.offsets[key] = CCPoint(
                static_cast<float>(value[0]), static_cast<float>(value[1])
            );
        }
        m_saves.push_back(std::move(save));
    }
}

void SaveStore::persist() {
    std::vector<std::string> order;
    std::map<std::string, RawOffsets> data;
    for (auto const& save : m_saves) {
        order.push_back(save.name);
        RawOffsets raw;
        for (auto const& [key, point] : save.offsets) raw[key] = { point.x, point.y };
        data[save.name] = std::move(raw);
    }
    Mod::get()->setSavedValue<std::vector<std::string>>("save-order", order);
    Mod::get()->setSavedValue<std::map<std::string, RawOffsets>>("save-data", data);
    auto result = Mod::get()->saveData();
    if (!result) log::warn("Could not save the saves list: {}", result.unwrapErr());
}
