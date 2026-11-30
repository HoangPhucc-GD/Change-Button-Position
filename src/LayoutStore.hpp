#pragma once
#include <Geode/Geode.hpp>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Luu do lech cua tung nut + lich su hoan tac
class LayoutStore {
public:
    using Offset = std::optional<cocos2d::CCPoint>;

    struct Change {
        std::string key;
        Offset before;
    };
    using Step = std::vector<Change>;

    static LayoutStore& get();

    bool empty() const { return m_offsets.empty(); }
    Offset find(std::string const& key) const;

    // set khong tu ghi lich su; goi pushUndo khi thao tac ket thuc
    void set(std::string const& key, Offset offset);
    void pushUndo(Step step);
    bool undo();

    // Xoa nhieu nut, tinh la 1 buoc hoan tac
    void reset(std::vector<std::string> const& keys);
    void resetAll();

    void load();
    void save();

private:
    std::unordered_map<std::string, cocos2d::CCPoint> m_offsets;
    std::vector<Step> m_history;
    bool m_dirty = false;
};
