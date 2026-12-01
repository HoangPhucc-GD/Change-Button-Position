#pragma once
#include <Geode/Geode.hpp>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Saved offset of each button + undo history
class LayoutStore {
public:
    using Offset = std::optional<cocos2d::CCPoint>;
    using Offsets = std::unordered_map<std::string, cocos2d::CCPoint>;

    struct Change {
        std::string key;
        Offset before;
    };
    using Step = std::vector<Change>;

    static LayoutStore& get();

    bool empty() const { return m_offsets.empty(); }
    Offsets const& offsets() const { return m_offsets; }
    Offset find(std::string const& key) const;

    // set() does not record history; call pushUndo when the action ends
    void set(std::string const& key, Offset offset);
    void pushUndo(Step step);
    bool undo();
    bool canUndo() const { return !m_history.empty(); }

    // reset several buttons as a single undo step
    void reset(std::vector<std::string> const& keys);
    void resetAll();

    // swap the whole layout for another one (a loaded save) as one undo step
    void replaceAll(Offsets const& next);

    void load();
    void save();

private:
    Offsets m_offsets;
    std::vector<Step> m_history;
    bool m_dirty = false;
};
