#pragma once

#include "expanded_quick_select/banks.hpp"

#include <array>
#include <filesystem>
#include <optional>
#include <string>

namespace expanded_quick_select {

// Persists pages 2..8 per RAC1 save slot. The v1 page-2 file format and name
// are intentionally unchanged, so upgrading from v0.1.6 cannot lose it.
class SlotStore {
public:
    explicit SlotStore(std::filesystem::path mod_data_dir, std::int32_t max_item_id = 39);

    std::optional<Slots> load(int save_slot) const;
    bool save(int save_slot, const Slots& secondary) const;
    std::optional<Slots> load(int save_slot, Page page) const;
    bool save(int save_slot, Page page, const Slots& items) const;

private:
    std::filesystem::path path_for(int save_slot, Page page) const;
    std::filesystem::path mod_data_dir_;
    std::int32_t max_item_id_ = 39;
};

// Framework custom weapons (openrac-weapons, RAC2) on pages 2..8: each slot's weapon id
// ("<mod>/<name>", "" none), beside that page's item file. The item file keeps 0 in those
// slots, so EQS without the framework sees them empty and never writes the framework's item.
using WeaponIds = std::array<std::string, 8>;

class WeaponIdStore {
public:
    explicit WeaponIdStore(std::filesystem::path dir);

    std::optional<WeaponIds> load(int save_slot, Page page) const;
    bool save(int save_slot, Page page, const WeaponIds& ids) const;
    static bool valid_id(const std::string& id);

private:
    std::filesystem::path path_for(int save_slot, Page page) const;
    std::filesystem::path dir_;
};

} // namespace expanded_quick_select
