#pragma once
#include "LayoutStore.hpp"
#include <string>
#include <vector>

// A named copy of the whole layout
struct SavedLayout {
    std::string name;
    LayoutStore::Offsets offsets;
};

// All saves, kept in the order they were created
class SaveStore {
public:
    static SaveStore& get();

    std::vector<SavedLayout> const& all() const { return m_saves; }
    SavedLayout const* find(std::string const& name) const;

    // "Save 1", "Save 2", ... the first number that is still free
    std::string defaultName() const;

    // Returns the name actually used (empty -> default, duplicate -> "(2)")
    std::string add(std::string name, LayoutStore::Offsets offsets);
    bool remove(std::string const& name);

    void load();

private:
    void persist();
    bool exists(std::string const& name) const;

    std::vector<SavedLayout> m_saves;
};
