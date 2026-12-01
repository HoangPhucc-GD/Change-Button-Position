#include "LayoutStore.hpp"
#include <matjson/std.hpp>
#include <cmath>
#include <map>

using namespace geode::prelude;

namespace {
    using SaveData = std::map<std::string, std::vector<double>>;
    constexpr size_t MAX_HISTORY = 100;
}

LayoutStore& LayoutStore::get() {
    // never deleted on purpose: avoids destruction-order crashes on exit
    static auto* instance = new LayoutStore();
    return *instance;
}

LayoutStore::Offset LayoutStore::find(std::string const& key) const {
    auto it = m_offsets.find(key);
    if (it == m_offsets.end()) return std::nullopt;
    return it->second;
}

void LayoutStore::set(std::string const& key, Offset offset) {
    // a zero offset means "not moved"
    if (offset && std::fabs(offset->x) < 0.01f && std::fabs(offset->y) < 0.01f) {
        offset = std::nullopt;
    }
    if (offset) m_offsets[key] = *offset;
    else m_offsets.erase(key);
    m_dirty = true;
}

void LayoutStore::pushUndo(Step step) {
    if (step.empty()) return;
    m_history.push_back(std::move(step));
    if (m_history.size() > MAX_HISTORY) m_history.erase(m_history.begin());
}

bool LayoutStore::undo() {
    if (m_history.empty()) return false;
    for (auto const& change : m_history.back()) {
        this->set(change.key, change.before);
    }
    m_history.pop_back();
    return true;
}

void LayoutStore::reset(std::vector<std::string> const& keys) {
    Step step;
    for (auto const& key : keys) {
        if (auto old = this->find(key)) {
            step.push_back({ key, old });
            this->set(key, std::nullopt);
        }
    }
    this->pushUndo(std::move(step));
}

void LayoutStore::resetAll() {
    std::vector<std::string> keys;
    for (auto const& [key, value] : m_offsets) keys.push_back(key);
    this->reset(keys);
}

void LayoutStore::replaceAll(Offsets const& next) {
    // copy first: `next` may point into data that set() could touch
    Offsets const target = next;
    Step step;
    for (auto const& [key, old] : m_offsets) {
        auto it = target.find(key);
        bool const same = it != target.end() &&
            std::fabs(it->second.x - old.x) < 0.001f &&
            std::fabs(it->second.y - old.y) < 0.001f;
        if (!same) step.push_back({ key, old });
    }
    for (auto const& [key, point] : target) {
        if (!m_offsets.contains(key)) step.push_back({ key, std::nullopt });
    }
    for (auto const& change : step) {
        auto it = target.find(change.key);
        this->set(change.key, it == target.end() ? Offset{} : Offset{ it->second });
    }
    this->pushUndo(std::move(step));
}

void LayoutStore::load() {
    auto data = Mod::get()->getSavedValue<SaveData>("offsets");
    m_offsets.clear();
    for (auto const& [key, value] : data) {
        if (value.size() != 2) continue;
        m_offsets[key] = CCPoint(
            static_cast<float>(value[0]), static_cast<float>(value[1])
        );
    }
    m_dirty = false;
}

void LayoutStore::save() {
    if (!m_dirty) return;
    SaveData data;
    for (auto const& [key, point] : m_offsets) {
        data[key] = { point.x, point.y };
    }
    Mod::get()->setSavedValue<SaveData>("offsets", data);
    auto result = Mod::get()->saveData();
    if (!result) {
        log::warn("Could not save layout: {}", result.unwrapErr());
        return;
    }
    m_dirty = false;
}
