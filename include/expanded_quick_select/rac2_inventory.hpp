#pragma once
#include "expanded_quick_select/banks.hpp"
#include "expanded_quick_select/slot_store.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace expanded_quick_select::rac2_inventory {
inline constexpr std::int32_t kMaxItemId = 55;
using Order = std::array<std::uint8_t, 32>;
using Owned = std::array<std::uint8_t, kMaxItemId + 1>;
using Changed = std::array<bool, kMaxPages>;

inline bool is_owned(const Owned& owned, std::int32_t item) noexcept {
    return item > 0 && item <= kMaxItemId && owned[static_cast<std::size_t>(item)] != 0;
}

// Native list entries encode a six-bit item ID; bit 6 marks ownership
// and bit 7 is also outside the ID. 0xFF is an unused slot.
// See RAC2 help_store_id_in_slot_list / level_validate_item_list.
inline std::int32_t order_item(std::uint8_t entry) noexcept {
    return entry == 0xFF ? 0 : static_cast<std::int32_t>(entry & 0x3F);
}
// Never change the primary page or rearrange existing sidecar slots.
inline Changed fill_owned_pages(Banks& banks, const Order& order,
                                const Owned& owned,
                                const Changed& customised = {}) noexcept {
    Changed changed{};
    std::array<bool, kMaxItemId + 1> listed{};
    for (std::size_t p = 0; p < banks.page_count(); ++p) {
        for (const auto item : banks.slots(page_at(p))) {
            if (item > 0 && item <= kMaxItemId) listed[static_cast<std::size_t>(item)] = true;
        }
    }
    for (const auto entry : order) {
        const auto item = order_item(entry);
        if (!is_owned(owned, item) || listed[static_cast<std::size_t>(item)]) continue;
        for (std::size_t p = 1; p < banks.page_count(); ++p) {
            if (customised[p]) continue;
            const auto& slots = banks.slots(page_at(p));
            const auto empty = std::find(slots.begin(), slots.end(), 0);
            if (empty == slots.end()) continue;
            if (banks.set_slot(page_at(p), static_cast<std::size_t>(empty - slots.begin()), item)) {
                changed[p] = true;
                listed[static_cast<std::size_t>(item)] = true;
            }
            break;
        }
    }
    return changed;
}

// Framework custom weapons (openrac-weapons): every one shows as the same native item
// (`proxy`), so pages 2..8 keep each slot's weapon id beside the item.
using PageWeaponIds = std::array<WeaponIds, kMaxPages>;

// Drops ids whose slot no longer holds the proxy (the player put something else there),
// and empties proxy slots without an id. True if anything changed on page p.
inline Changed tidy_weapon_ids(Banks& banks, PageWeaponIds& ids, std::int32_t proxy) noexcept {
    Changed changed{};
    for (std::size_t p = 1; p < kMaxPages; ++p) {
        for (std::size_t i = 0; i < 8; ++i) {
            const auto item = banks.slots(page_at(p))[i];
            if (item == proxy && proxy > 0 && ids[p][i].empty()) {
                banks.set_slot(page_at(p), i, 0);
                changed[p] = true;
            } else if (item != proxy && !ids[p][i].empty()) {
                ids[p][i].clear();
                changed[p] = true;
            }
        }
    }
    return changed;
}

// `candidates`: ids of the owned, usable custom weapons, in registration order. `listed`: ids
// already in a slot anywhere (page 1 too). Each other candidate goes into the first empty slot
// of an extra page the player has not customised, as fill_owned_pages does for stock items.
inline Changed fill_custom_pages(Banks& banks, PageWeaponIds& ids,
                                 const std::vector<std::string>& candidates,
                                 std::vector<std::string> listed, std::int32_t proxy,
                                 const Changed& customised = {}) {
    Changed changed{};
    if (proxy <= 0) return changed;
    for (std::size_t p = 1; p < banks.page_count(); ++p)
        for (const auto& id : ids[p]) if (!id.empty()) listed.push_back(id);
    for (const auto& id : candidates) {
        if (id.empty() || std::find(listed.begin(), listed.end(), id) != listed.end()) continue;
        for (std::size_t p = 1; p < banks.page_count(); ++p) {
            if (customised[p]) continue;
            const auto& slots = banks.slots(page_at(p));
            const auto empty = std::find(slots.begin(), slots.end(), 0);
            if (empty == slots.end()) continue;
            const auto i = static_cast<std::size_t>(empty - slots.begin());
            if (banks.set_slot(page_at(p), i, proxy)) {
                ids[p][i] = id;
                changed[p] = true;
                listed.push_back(id);
            }
            break;
        }
    }
    return changed;
}

// The items to save for a page: the proxy is written as 0 (its id goes in the id file).
inline Slots items_to_save(const Slots& slots, std::int32_t proxy) noexcept {
    auto out = slots;
    if (proxy > 0)
        for (auto& item : out) if (item == proxy) item = 0;
    return out;
}
} // namespace expanded_quick_select::rac2_inventory
