// Framework custom weapons (openrac-weapons) on RAC2 extra pages.
#include "expanded_quick_select/banks.hpp"
#include "expanded_quick_select/rac2_input.hpp"
#include "expanded_quick_select/rac2_inventory.hpp"
#include "expanded_quick_select/slot_store.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

int main() {
    namespace eqs = expanded_quick_select;
    namespace inv = eqs::rac2_inventory;
    namespace fs = std::filesystem;
    constexpr std::int32_t kProxy = 33;

    // Filling: custom weapons go into empty slots of uncustomised extra pages, once.
    eqs::Banks banks({{10, 11, 0, 0, 0, 0, 0, 0}}, 55);
    banks.set_page_count(3);
    banks.set_page(eqs::Page::Secondary, {{12, 13, 14, 15, 16, 17, 18, 0}});
    inv::PageWeaponIds ids{};
    eqs::rac2_inventory::Changed customised{};
    auto changed = inv::fill_custom_pages(banks, ids, {"mod/a", "mod/b", "mod/c"}, {"mod/c"},
                                          kProxy, customised);
    assert(changed[1] && changed[2]);
    assert(banks.slots(eqs::Page::Secondary)[7] == kProxy && ids[1][7] == "mod/a");
    // Page 2 full after a: b goes to page 3; c is listed (on page 1) already.
    assert(banks.slots(eqs::Page::Third)[0] == kProxy && ids[2][0] == "mod/b");
    assert(banks.slots(eqs::Page::Third)[1] == 0);
    changed = inv::fill_custom_pages(banks, ids, {"mod/a", "mod/b"}, {}, kProxy, customised);
    assert(!changed[1] && !changed[2]);  // already listed on a page
    // A customised page is left alone; no proxy known: nothing.
    eqs::Banks other({{10, 0, 0, 0, 0, 0, 0, 0}}, 55);
    other.set_page_count(2);
    inv::PageWeaponIds none{};
    customised[1] = true;
    assert(!inv::fill_custom_pages(other, none, {"mod/a"}, {}, kProxy, customised)[1]);
    customised[1] = false;
    assert(!inv::fill_custom_pages(other, none, {"mod/a"}, {}, -1, customised)[1]);

    // Tidying: the player replaced a custom slot with a stock item; a proxy with no id is dropped.
    banks.set_slot(eqs::Page::Secondary, 7, 20);
    banks.set_slot(eqs::Page::Third, 5, kProxy);
    changed = inv::tidy_weapon_ids(banks, ids, kProxy);
    assert(changed[1] && changed[2]);
    assert(ids[1][7].empty() && banks.slots(eqs::Page::Third)[5] == 0);
    assert(ids[2][0] == "mod/b");

    // Saving writes 0 for the proxy, so EQS without the framework sees an empty slot.
    const auto saved = inv::items_to_save(banks.slots(eqs::Page::Third), kProxy);
    assert(saved[0] == 0);
    assert(inv::items_to_save(banks.slots(eqs::Page::Third), -1)[0] == kProxy);

    // The id file.
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path dir = fs::temp_directory_path() / ("eqs-weapons-test-" + std::to_string(suffix));
    eqs::WeaponIdStore store(dir / "weapons");
    assert(!store.load(0, eqs::Page::Secondary).has_value());
    eqs::WeaponIds row{};
    row[0] = "openrac-weapons/test-lobber";
    row[7] = "blaster-example/blaster";
    assert(store.save(0, eqs::Page::Secondary, row));
    const auto back = store.load(0, eqs::Page::Secondary);
    assert(back.has_value() && *back == row);
    assert(!store.load(1, eqs::Page::Secondary).has_value());
    assert(!store.save(0, eqs::Page::Primary, row));     // page 1 is the framework's own
    assert(!store.save(-1, eqs::Page::Secondary, row));
    row[1] = "Bad Id";
    assert(!store.save(0, eqs::Page::Third, row));
    {
        std::ofstream broken(dir / "weapons" / "save-slot-2-page-2.txt");
        broken << "EQSW1\nmod/a\n";  // too short
    }
    assert(!store.load(2, eqs::Page::Secondary).has_value());
    std::error_code error;
    fs::remove_all(dir, error);

    // With the framework, the editor pages on L3/R3; the pad's L2/R2 are left alone.
    namespace in = eqs::rac2_input;
    assert(in::editor_pages_on_sticks(in::kL3) == in::kL2);
    assert(in::editor_pages_on_sticks(in::kR3 | in::kSquare) == (in::kR2 | in::kSquare));
    assert(in::editor_pages_on_sticks(in::kL2 | in::kR2) == 0);
    return 0;
}
