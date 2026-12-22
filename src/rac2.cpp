#include "expanded_quick_select/rac2.hpp"
#include "expanded_quick_select/banks.hpp"
#include "expanded_quick_select/gameplay_hint.hpp"
#include "expanded_quick_select/rac2_input.hpp"
#include "expanded_quick_select/rac2_keyboard.hpp"
#include "expanded_quick_select/rac2_save_slot.hpp"
#include "expanded_quick_select/rac2_close.hpp"
#include "expanded_quick_select/rac2_inventory.hpp"
#include "expanded_quick_select/sessions.hpp"
#include "expanded_quick_select/slot_store.hpp"
#include "openrac-weapons/service.h"
#include "openrac/games/rac2.hpp"
#include "openrac/mod.hpp"
#include <algorithm>
#include <cstddef>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace expanded_quick_select {
namespace {

// Disc-specific addresses: OpenRAC rac2-{ntsc,pal,ntsc2}/host/rac2_addresses.h,
// rac2_version.h and release/data_moves.tsv; editor object/callback offsets from rac2-decomp.
// Data-move runs are candidate mappings, not proof of in-game parity.
struct AddressProfile {
    openrac::gaddr kNativeSlots;
    openrac::gaddr kHudCache;
    openrac::gaddr kHudElements;
    openrac::gaddr kRadialPages;
    openrac::gaddr kRadialPageIndex;
    openrac::gaddr kRadialSlotCount;
    openrac::gaddr kWheelCloseFrame;
    openrac::gaddr kWheelClosedSelection;
    openrac::gaddr kPendingItem;
    openrac::gaddr kEquippedItem;
    openrac::gaddr kItemMap;
    openrac::gaddr kItemRecords;
    openrac::gaddr kInventoryOrder;
    openrac::gaddr kInventoryOwned;
    openrac::gaddr kGameState;
    openrac::gaddr kStateArg;
    openrac::gaddr kPauseState;
    openrac::gaddr kMemcardState;
    openrac::gaddr kResidentBase;
    openrac::gaddr kEditorObjectOffset;
    openrac::gaddr kEditorCallback;
    const char* callback_name;
    const char* callback_alias;
    const char* data_folder;
};
constexpr AddressProfile kNtsc{
    0x001A73B8u, // kNativeSlots
    0x00255170u, // kHudCache
    0x00255330u, // kHudElements
    0x001B18D4u, // kRadialPages
    0x001A8D48u, // kRadialPageIndex
    0x001B18D0u, // kRadialSlotCount
    0x001B18F8u, // kWheelCloseFrame
    0x001B1900u, // kWheelClosedSelection
    0x0018C0E8u, // kPendingItem
    0x0018B068u, // kEquippedItem
    0x00139568u, // kItemMap
    0x00239BA0u, // kItemRecords
    0x001A7B68u, // kInventoryOrder
    0x001A7AF8u, // kInventoryOwned
    0x001A8BB0u, // kGameState
    0x001AA0F8u, // kStateArg
    0x001F2840u, // kPauseState
    0x001393E0u, // kMemcardState
    0x001A8CFCu, // kResidentBase
    0x0003A388u, // kEditorObjectOffset
    0x002CD660u, // kEditorCallback
    "func_002CD660", "menu_handle_input_with_fallback", "rac2"
};
constexpr AddressProfile kPal{
    0x001A7438u, // kNativeSlots
    0x00255170u, // kHudCache
    0x00255330u, // kHudElements
    0x001B18D4u, // kRadialPages
    0x001A8DF8u, // kRadialPageIndex
    0x001B18D0u, // kRadialSlotCount
    0x001B18F8u, // kWheelCloseFrame
    0x001B1900u, // kWheelClosedSelection
    0x0018C168u, // kPendingItem
    0x0018B0E8u, // kEquippedItem
    0x001395E8u, // kItemMap
    0x00239BA0u, // kItemRecords
    0x001A7BF0u, // kInventoryOrder
    0x001A7B80u, // kInventoryOwned
    0x001A8C60u, // kGameState
    0x001AA178u, // kStateArg
    0x001F2840u, // kPauseState
    0x00139460u, // kMemcardState
    0x001A8DACu, // kResidentBase
    0x0003A570u, // kEditorObjectOffset
    0x002CE600u, // kEditorCallback
    "func_002CE600", "menu_handle_input_with_fallback_pal", "rac2-pal"
};
constexpr AddressProfile kNtsc2{
    0x001A73B8u, // kNativeSlots
    0x002550F0u, // kHudCache
    0x002552B0u, // kHudElements
    0x001B185Cu, // kRadialPages
    0x001A8D48u, // kRadialPageIndex
    0x001B1858u, // kRadialSlotCount
    0x001B1878u, // kWheelCloseFrame
    0x001B1880u, // kWheelClosedSelection
    0x0018C0E8u, // kPendingItem
    0x0018B068u, // kEquippedItem
    0x00139568u, // kItemMap
    0x00239B20u, // kItemRecords
    0x001A7B70u, // kInventoryOrder
    0x001A7B00u, // kInventoryOwned
    0x001A8BB0u, // kGameState
    0x001AA0F8u, // kStateArg
    0x001F27C0u, // kPauseState
    0x001393E0u, // kMemcardState
    0x001A8D04u, // kResidentBase
    0x0003A4C0u, // kEditorObjectOffset
    0x002CE618u, // kEditorCallback
    "func_002CE618", "menu_handle_input_with_fallback_us2", "rac2-ntsc2"
};
// Level-specific editor callback copies from OpenRAC's regional checks/data_refs.tsv.
// Do not accept a callback from a different planet or an arbitrary pause page.
constexpr std::array<openrac::gaddr, 31> kPalEditorCopies{{
    0x003491B8u, 0x0033F390u, 0x00350230u, 0x0034A908u, 0x0036CC18u, 0x0035B640u, 0x0038A6C0u, 0x0033F0C0u, 0x00357758u, 0x003464B0u, 0x0035D450u, 0x0035DA78u, 0x0034EAC8u, 0x00352C30u, 0x003538E8u, 0x00361E80u, 0x00340F80u, 0x0034C818u, 0x00365440u, 0x00346F40u, 0x0035F368u, 0, 0x0034CAC0u, 0x003511D8u, 0x00340720u, 0x00355680u, 0x00348C48u, 0, 0, 0, 0x00349AE0u
}};
constexpr std::array<openrac::gaddr, 31> kNtsc2EditorCopies{{
    0x00347E88u, 0x0033E210u, 0x0034EE80u, 0x00349660u, 0x0036B888u, 0x0035A3E8u, 0x00389410u, 0x0033DE08u, 0x003563D0u, 0x00345120u, 0x0035C1F8u, 0x0035C748u, 0x0034D770u, 0x003519A8u, 0x00352638u, 0x00360B60u, 0x0033FD68u, 0x0034B518u, 0x00364170u, 0x00345C98u, 0x0035DF00u, 0, 0x0034B818u, 0x0034FF30u, 0x0033F4E8u, 0x00354428u, 0x003478F8u, 0, 0, 0, 0x003486D0u
}};
openrac::gaddr editor_copy_for(const AddressProfile& profile, int level) {
    if (level < 0 || level >= static_cast<int>(kPalEditorCopies.size())) return 0;
    if (&profile == &kPal) return kPalEditorCopies[static_cast<std::size_t>(level)];
    if (&profile == &kNtsc2) return kNtsc2EditorCopies[static_cast<std::size_t>(level)];
    return 0;
}

const AddressProfile& profile_for(std::string_view version) {
    if (version == "ntsc") return kNtsc;
    if (version == "pal") return kPal;
    if (version == "ntsc2") return kNtsc2;
    throw openrac::Error("Unsupported RAC2 disc version");
}

constexpr unsigned kMaxClosingFrames = 120;
constexpr openrac::gaddr kGuestRamSize = 0x02000000;
constexpr openrac::gaddr kActiveCardOffset = 0x148;
constexpr openrac::gaddr kCardStride = 0xA0;
constexpr openrac::gaddr kCardFileOffset = 0x18;
constexpr int kLoadMenuLevel = 98;
constexpr openrac::gaddr kEditorCursorOffset = 0x7CC;
constexpr std::int32_t kPauseGameState = 3;
constexpr std::int32_t kDialogState = 4;
constexpr std::int32_t kQuickSelectArg = 7;
constexpr std::int32_t kRac2MaxItemId = rac2_inventory::kMaxItemId;
constexpr std::uint32_t kRecordStride = 0xE0;

struct CacheEntry {
    std::uint32_t icon;
    std::uint8_t padding[20];
    std::int32_t item;
};
static_assert(sizeof(CacheEntry) == 0x1C, "RAC2 cache layout changed");
using Cache = std::array<CacheEntry, 8>;
// openrac-weapons handles per slot (0: no custom weapon).
using Handles = std::array<std::uint32_t, 8>;
// The framework's quick select calls (openrac-weapons 0.53.0) end with claim_quick_select.
constexpr std::size_t kWeaponSlotCalls =
    offsetof(orw_service_v1, claim_quick_select) + sizeof(void*);

struct KeyBindings {
    std::vector<int> keys;
    std::string label = "UNBOUND";
    void read(std::string_view values) {
        keys.clear(); label = "UNBOUND";
        while (!values.empty()) {
            const auto start=values.find_first_not_of(", ");
            if (start==std::string_view::npos) break;
            values.remove_prefix(start);
            const auto end=values.find_first_of(", ");
            const auto name=values.substr(0,end);
            const int key=openrac::bind_from_name(name);
            if (key!=OPENRAC_BIND_NONE) {
                if (keys.empty()) label=rac2_keyboard::key_label(name);
                keys.push_back(key);
            }
            if (end==std::string_view::npos) break;
            values.remove_prefix(end+1);
        }
    }
    bool held(const openrac::Input& input) const {
        for (int key:keys) if (input.held(key) || input.pressed(key)) return true;
        return false;
    }
};


class Runtime {
public:
    explicit Runtime(openrac::Mod& m)
        : mod(m), addresses(profile_for(m.version())),
          store(std::filesystem::path(m.data_dir()) / addresses.data_folder, kRac2MaxItemId),
          custom_store(std::filesystem::path(m.data_dir()) / addresses.data_folder / "custom", kRac2MaxItemId),
          weapon_store(std::filesystem::path(m.data_dir()) / addresses.data_folder / "weapons"),
          banks({}, kRac2MaxItemId) {
        debug_logging = m.setting<bool>("debug_logging");
        const auto count = m.setting<std::string>("wheel_count");
        const auto profile = m.setting<std::string>("rac2_layout_profile");
        if (profile.size() == 1 && profile[0] >= '1' && profile[0] <= '4')
            manual_profile = 100 + (profile[0] - '1');
        banks.set_page_count(count.size() == 1 && count[0] >= '1' && count[0] <= '8'
                             ? static_cast<std::size_t>(count[0] - '0') : 2);
        editor_left.read(m.setting<std::string>("rac2_editor_prev"));
        editor_right.read(m.setting<std::string>("rac2_editor_next"));
        editor_clear.read(m.setting<std::string>("rac2_editor_clear"));
    }

    void on_pad(int port, std::uint8_t* report, int size) {
        if (port != 0 || !report || size < 2) return;
        const auto held = rac2_input::held(report, size);
        const bool triangle = (held & rac2_input::kTriangle) != 0;
        const bool l1 = (held & rac2_input::kL1) != 0;
        const bool r1 = (held & rac2_input::kR1) != 0;
        last_l1 = l1;
        last_r1 = r1;
        const auto status = mod.play_status();
        // A press can start a speculative bank session before the native wheel
        // opens (or can open a vendor instead). Never show its gameplay label yet.
        if (!native_wheel_visible(status) && visible_page.load(std::memory_order_relaxed) > 0)
            visible_page.store(0, std::memory_order_relaxed);
        if (handle_close(status, triangle, false)) {
            if (closing) rac2_input::consume_page_buttons(report, size);
            return;
        }
        restore();
        if (handle_editor(status, held, report, size, true)) return;
        if (!wheel_phase(status)) {
            cancel_wheel(l1, r1);
            return;
        }
        // Refresh before opening so loading a sidecar cannot cancel the session.
        refresh_slot();
        const auto current = mod.memory().read<Slots>(mod.relocate(addresses.kNativeSlots));
        if (!valid_game_slots(current, kRac2MaxItemId)) {
            cancel_wheel(l1, r1);
            return;
        }
        banks.set_primary(current);
        if (native_wheel_menu(status) && triangle && !banks.wheel_open()) {
            banks.open_wheel();
            wheel = WheelSession{};
        }
        const bool was_open = banks.wheel_open();
        last_triangle = triangle;
        // Don't change page on the release tick: commit the last shown page.
        const auto previous_page = banks.active_page();
        if (triangle || !was_open) wheel.before_update(banks, triangle, l1, r1);
        if (previous_page != banks.active_page())
            if (debug_logging) mod.info("RAC2: requested page " +
                     std::to_string(page_index(banks.active_page()) + 1));
        if ((triangle || was_open) && banks.wheel_open() &&
            banks.active_page() != Page::Primary) {
            Handles handles{};
            const auto page = shown_page(banks.active_page(), handles);
            if (!project(current, page, status.loads, handles)) {
                banks.close_wheel();
                if (triangle) banks.open_wheel();
                return; // preserve native input on a cache mismatch
            }
        }
        if (triangle && banks.page_count() > 1 && banks.wheel_open()) {
            rac2_input::consume_page_buttons(report, size);
        }
    }

    void on_frame() {
        const auto status = mod.play_status();
        if (!native_wheel_visible(status) && visible_page.load(std::memory_order_relaxed) > 0)
            visible_page.store(0, std::memory_order_relaxed);
        if (handle_close(status, last_triangle, true)) return;
        // Keep a shown extra page in the slots between pad reports while the wheel is open,
        // so other mods' ticks (openrac-weapons names and binds custom slots) see that page.
        if (!(projection_active && banks.wheel_open() && native_wheel_menu(status))) restore();
        if (handle_editor(status, 0, nullptr, 0, false)) return;
        if (!wheel_phase(status)) {
            cancel_wheel(last_l1, last_r1);
            return;
        }
        refresh_slot();
        if (native_wheel_menu(status) && last_triangle && !banks.wheel_open()) {
            banks.open_wheel();
        }
        // Native paused wheel commits the selection after its release/fade.
        // Keep the selected page until the native mode exits, not just until
        // the first pad report with Triangle released.
        if (!last_triangle && !native_wheel_menu(status)) {
            native_seen = false;
            wheel.after_update(banks, false);
            wheel.before_update(banks, false, last_l1, last_r1);
            if (status.phase == OPENRAC_PLAY_PLAYING) sync_inventory();
        }
        visible_page.store(rac2_close::show_gameplay_hint(native_wheel_visible(status),
                                                        banks.wheel_open(), banks.page_count())
            ? static_cast<int>(page_index(banks.active_page()) + 1) : 0,
            std::memory_order_relaxed);
    }

    // The device labels are supplied by OpenRAC and safe to query at any time.
    // A keyboard menu may not have prompts for all shoulder buttons, so inspect
    // the always-present confirm/back labels as well.
    bool keyboard_prompts() const {
        for (auto button : {OPENRAC_PAD_CROSS, OPENRAC_PAD_TRIANGLE, OPENRAC_PAD_L1, OPENRAC_PAD_R1}) {
            int kind = 0;
            mod.button_label(button, &kind);
            if (kind == OPENRAC_BUTTONS_KEYS) return true;
        }
        return false;
    }
    std::string pad_prompt(std::uint32_t button, const char* fallback) const {
        const auto label=mod.button_label(button);
        return label.empty() ? fallback : label;
    }
    std::uint16_t editor_keyboard_buttons() const {
        if (!mod.has_input()) return 0;
        const auto input=mod.input();
        if (!input.focused() || input.overlay()) return 0;
        return rac2_keyboard::editor_buttons(editor_left.held(input),
                                              editor_right.held(input), editor_clear.held(input));
    }
    // Unlike hud_text_set, this overlay is drawn over the native menu phase.
    // Only the atomic page number crosses to the render callback; bindings
    // are immutable for this game session.
    void draw_overlay(const openrac_overlay* overlay) const {
        const int page = visible_page.load(std::memory_order_relaxed);
        if (!overlay || page == 0 || !overlay->text || !overlay->text_width) return;
        const bool editing = page < 0;
        const bool keys=keyboard_prompts();
        // Gameplay uses the existing mapped L1/R1 input, so its prompts come
        // from the host. Editor keys are a separate action, not L2/R2 emulation.
        const auto previous=editing && keys ? editor_left.label
            : editing && sticks_page_editor() ? pad_prompt(OPENRAC_PAD_L3, "L3")
            : pad_prompt(editing ? OPENRAC_PAD_L2 : OPENRAC_PAD_L1, editing ? "L2" : "L1");
        const auto next=editing && keys ? editor_right.label
            : editing && sticks_page_editor() ? pad_prompt(OPENRAC_PAD_R3, "R3")
            : pad_prompt(editing ? OPENRAC_PAD_R2 : OPENRAC_PAD_R1, editing ? "R2" : "R1");
        const auto message=rac2_keyboard::page_hint(
            static_cast<unsigned>(editing ? -page : page),
            static_cast<unsigned>(banks.page_count()),previous,next);
        const float height=editing ? 9.0f : 12.0f;
        const float width=overlay->text_width(overlay->context,height,message.c_str());
        const float x=(512.0f-width)*0.5f;
        const float y=editing ? 427.0f : 371.0f;
        overlay->text(overlay->context,x+1,y+1,height,0x000000CCu,message.c_str());
        overlay->text(overlay->context,x,y,height,0xDCDCDCFFu,message.c_str());
        if (editing) {
            const auto hint=(keys ? editor_clear.label : pad_prompt(OPENRAC_PAD_SQUARE,"SQUARE"))
                + ": CLEAR SLOT";
            const auto w=overlay->text_width(overlay->context,8.0f,hint.c_str());
            overlay->text(overlay->context,(512.0f-w)*0.5f,y+10,8.0f,0xDCDCDCFFu,hint.c_str());
        }
    }

    // Native grants must see the canonical slots; inventory sync happens later.
    void before_item_give() { restore(); }

    // openrac-weapons (RAC2 custom weapons), found after every mod loaded. Optional: without it
    // (or with one older than 0.53.0) custom weapons stay off the extra pages.
    void link_weapons(const orw_service_v1* service) {
        if (!service || service->size < offsetof(orw_service_v1, describe) + sizeof(void*) ||
            !service->count || !service->describe) return;
        catalog = service;
        if (service->size < kWeaponSlotCalls || !service->find || !service->slot_weapon ||
            !service->set_slot_weapon || !service->claim_quick_select) {
            mod.info("RAC2: Custom Weapon Framework found, but it is older than 0.53.0: "
                     "its custom weapons stay off the extra wheels");
            return;
        }
        weapons = service;
        // With one wheel EQS places nothing, so the framework keeps giving weapons a slot.
        if (banks.page_count() >= 2) weapons->claim_quick_select(1);
        mod.info("RAC2: Custom Weapon Framework found: custom weapons can go on the extra wheels");
    }

private:
    // Identify the exact pause editor by its registered input callback,
    // not by generic pause phase, menu text, or the radial cache alone.
    // The page's 14 widgets are walked by menu_update_pause_widgets.
    bool editor_context(const openrac_play_status& status) {
        if (mod.loaded_level() < 0 || status.phase != OPENRAC_PLAY_MENU) return false;
        const auto mem = mod.memory();
        if (mem.read<std::int32_t>(mod.relocate(addresses.kGameState)) != kPauseGameState) return false;
        const auto pause = mod.relocate(addresses.kPauseState);
        if (!guest_range(pause, 0x1C)) return false;
        const auto source = mem.read<openrac::gaddr>(pause + 0x14);
        if (!guest_range(source, 0x124) || source % 4 != 0) return false;
        using Fn = int (*)();
        const auto expected = mod.function<Fn>(addresses.callback_name);
        const auto named = mod.function<Fn>(addresses.callback_alias);
        const auto level_copy = editor_copy_for(addresses, mod.loaded_level());
        bool matched = false;
        std::string callbacks;
        for (unsigned i = 0; i < 14; ++i) {
            const auto widget = mem.read<openrac::gaddr>(source + 0xEC + i * 4);
            if (!guest_range(widget, 4) || widget % 4 != 0) continue;
            const auto callback = mem.read<openrac::gaddr>(widget);
            if (!guest_range(callback, 4) || callback % 4 != 0) continue;
            const auto fn = mod.function_at<Fn>(callback);
            if (callback == addresses.kEditorCallback || (level_copy && callback == level_copy) ||
                (fn && (fn == expected || fn == named)))
                matched = true;
            if (source != last_editor_source) callbacks += " " + std::to_string(callback);
        }
        if (source != last_editor_source) {
            last_editor_source = source;
            if (debug_logging) mod.info("RAC2: pause source " + std::to_string(source) +
                     " callbacks:" + callbacks + " expected level copy " + std::to_string(level_copy) +
                     (matched ? " (Quick Select editor)" : ""));
        }
        // Native page is initialised once its widget count becomes nonzero.
        return matched && mem.read<std::int32_t>(pause + 4) > 0;
    }

    bool read_editor_slots(Slots& result) const {
        if (!editor_cache || live_cache() != editor_cache) return false;
        const auto cache = mod.memory().read<Cache>(editor_cache);
        for (std::size_t i = 0; i < result.size(); ++i) {
            result[i] = cache[i].item;
            if (result[i] < 0 || result[i] > kRac2MaxItemId) return false;
            // Each custom weapon's slot shows its own icon, not the item's.
            if (is_proxy(result[i]) ? cache[i].icon == 0 : cache[i].icon != icon_for(result[i]))
                return false;
        }
        return true;
    }

    bool write_editor_slots(const Slots& requested, const Handles& handles) {
        if (!editor_cache || live_cache() != editor_cache ||
            !valid_game_slots(requested, kRac2MaxItemId)) return false;
        const auto mem = mod.memory();
        auto cache = mem.read<Cache>(editor_cache);
        auto slots = requested;
        for (std::size_t i = 0; i < slots.size(); ++i) {
            std::uint32_t icon = 0;
            if (is_proxy(slots[i])) {
                icon = weapon_icon(handles[i]);
                if (icon == 0) slots[i] = 0;  // not usable now: shown empty
            } else {
                icon = icon_for(slots[i]);
                if (slots[i] != 0 && (icon == 0 || icon == 0xEA7E)) return false;
            }
            cache[i].item = slots[i];
            cache[i].icon = icon;
        }
        mem.write(editor_cache, cache);
        tell_weapons(slots, handles);
        return true;
    }

    void capture_editor() {
        Slots current{};
        if (!read_editor_slots(current)) return;
        const auto p = page_at(editor_page);
        // An extra page's custom weapons: the framework knows which one each ring slot shows.
        WeaponIds ids{};
        if (editor_page != 0 && weapons) {
            for (std::size_t i = 0; i < current.size(); ++i)
                if (is_proxy(current[i])) ids[i] = weapon_id(slot_weapon(static_cast<int>(i)));
        }
        if (current == banks.slots(p) && (editor_page == 0 || ids == weapon_ids[editor_page])) return;
        banks.set_page(p, current);
        if (editor_page != 0) weapon_ids[editor_page] = ids;
        if (editor_page == 0) {
            // Native sync happens on exit. Also keep canonical slots current
            // while editing, so an extra page can never replace them.
            mod.memory().write(mod.relocate(addresses.kNativeSlots), current);
        } else {
            customised[editor_page] = true;
            dirty_pages[editor_page] = true;
            if (last_save_slot >= 0) {
                if (save_page(custom_store, last_save_slot, p)) {
                    dirty_pages[editor_page] = false;
                    if (debug_logging) mod.info("RAC2: saved custom page " + std::to_string(editor_page + 1) +
                             " for layout key " + std::to_string(last_save_slot));
                } else if (!warned_store) {
                    warned_store = true;
                    mod.warn("RAC2: custom layout write failed; will retry");
                }
            }
        }
        if (debug_logging) mod.info("RAC2: captured custom editor page " + std::to_string(editor_page + 1));
    }

    void end_editor(const openrac_play_status& status, bool before_exit) {
        if (!editor_active) return;
        if (mod.loaded_level() >= 0 && status.loads == editor_loads) {
            if (before_exit) capture_editor();
            if (editor_page != 0) {
                const auto primary = banks.slots(Page::Primary);
                // Restore primary before the native exit callback syncs
                // cache -> save slots; also repair a late exit on frame.
                if (live_cache() == editor_cache) write_editor_slots(primary, editor_primary_weapons);
                mod.memory().write(mod.relocate(addresses.kNativeSlots), primary);
                tell_weapons(primary, editor_primary_weapons);
            }
        }
        editor_active = false;
        editor_cache = 0;
        editor_page = 0;
        visible_page.store(0, std::memory_order_relaxed);
        if (debug_logging) mod.info("RAC2: left Quick Select editor; primary restored");
    }

    bool handle_editor(const openrac_play_status& status, std::uint16_t held,
                       std::uint8_t* report, int size, bool pad) {
        const bool in_editor = editor_context(status);
        if (!in_editor) {
            if (editor_active) end_editor(status, false);
            editor_exiting = false;
            if (pad) editor_previous = held;
            return false;
        }
        if (editor_exiting) return true; // wait for the native page to change
        // Native menu mapping does not emit L2/R2 for keyboard input.
        // Add editor-only physical binds to our private held word, never
        // inject them into the native game's report.
        if (sticks_page_editor()) held = rac2_input::editor_pages_on_sticks(held);
        held=static_cast<std::uint16_t>(held | editor_keyboard_buttons());
        if (!editor_active) {
            cancel_wheel(last_l1, last_r1);
            refresh_slot();
            editor_cache = live_cache();
            Slots initial{};
            if (!read_editor_slots(initial) ||
                initial != mod.memory().read<Slots>(mod.relocate(addresses.kNativeSlots))) {
                if (!editor_warned) {
                    mod.warn("RAC2: editor cache not initialised/matched; leaving native editor alone");
                    editor_warned = true;
                }
                return true;
            }
            editor_warned = false;
            editor_active = true;
            editor_loads = status.loads;
            editor_page = 0;
            banks.set_primary(initial);
            editor_primary_weapons = slot_weapons();
            editor_previous = held;
            if (debug_logging) mod.info("RAC2: native Quick Select editor entered");
        }
        if (status.loads != editor_loads || live_cache() != editor_cache) {
            end_editor(status, false);
            return true;
        }
        capture_editor();
        if (pad) {
            using namespace rac2_input;
            const auto pressed = static_cast<std::uint16_t>(held & ~editor_previous);
            editor_previous = held;
            if (pressed & kEditorExit) {
                end_editor(status, true);
                editor_exiting = true;
                return true; // native back/confirm still runs
            }
            const bool left = (pressed & kL2) != 0, right = (pressed & kR2) != 0;
            if (left != right && banks.page_count() > 1) {
                const auto count = banks.page_count();
                const auto next = (editor_page + (left ? count - 1 : 1)) % count;
                auto slots = banks.slots(page_at(next));
                // Page 1's custom weapons are the framework's own: keep them for the way back.
                if (editor_page == 0) editor_primary_weapons = slot_weapons();
                const auto handles = next == 0 ? editor_primary_weapons : page_weapons(next);
                if (write_editor_slots(slots, handles)) {
                    editor_page = next;
                    if (debug_logging) mod.info("RAC2: editor page " + std::to_string(next + 1));
                }
            }
            if (pressed & kSquare) {
                const auto mem = mod.memory();
                const auto base = mem.read<openrac::gaddr>(mod.relocate(addresses.kResidentBase));
                if (guest_range(base, addresses.kEditorObjectOffset + kEditorCursorOffset + 4)) {
                    const auto cursor = mem.read<std::int32_t>(
                        base + addresses.kEditorObjectOffset + kEditorCursorOffset);
                    Slots slots{};
                    if (cursor >= 0 && cursor < 8 && read_editor_slots(slots)) {
                        // Native assignment targets cursor+1 (highlight 0
                        // denotes the slot at top-right, gameplay slot 1).
                        slots[static_cast<std::size_t>((cursor + 1) % 8)] = 0;
                        auto handles = slot_weapons();
                        handles[static_cast<std::size_t>((cursor + 1) % 8)] = 0;
                        if (write_editor_slots(slots, handles)) capture_editor();
                    }
                }
            }
            consume(report, size, sticks_page_editor() ? (kL3 | kR3 | kSquare) : (kL2 | kR2 | kSquare));
        }
        visible_page.store(-static_cast<int>(editor_page + 1), std::memory_order_relaxed);
        return true;
    }

    std::uint32_t close_stamp() const {
        return mod.memory().read<std::uint32_t>(mod.relocate(addresses.kWheelCloseFrame));
    }

    // Keep the last visible extra page published during the native closing
    // animation. The menu's pending argument can become 0 *before* the
    // selector's fade reaches zero and it reads the chosen item.
    // Do not let a generic phase/argument transition cancel it early.
    bool handle_close(const openrac_play_status& status, bool triangle, bool frame) {
        if (!closing && (!native_seen || !banks.wheel_open() ||
                         banks.active_page() == Page::Primary)) return false;
        const bool same_level = mod.loaded_level() >= 0 && status.loads == native_loads;
        if (!same_level) {
            if (!closing) return false;
            restore();
            cancel_wheel(last_l1, last_r1);
            return true;
        }
        const auto mem = mod.memory();
        const auto state = mem.read<std::int32_t>(mod.relocate(addresses.kGameState));
        const auto arg = mem.read<std::int32_t>(mod.relocate(addresses.kStateArg));
        const bool wheel_or_fade = rac2_close::context(
            status.phase == OPENRAC_PLAY_MENU,
            status.phase == OPENRAC_PLAY_PLAYING, state, arg);
        const auto stamp = close_stamp();
        if (!closing) {
            if (triangle && arg == kQuickSelectArg) return false;
            if (!wheel_or_fade || stamp != native_close_stamp) return false;
            closing = true;
            closing_frames = 0;
            logged_resume = false;
            if (debug_logging) mod.info("RAC2: retaining page " +
                     std::to_string(page_index(banks.active_page()) + 1) +
                     " until native wheel commit; close stamp " + std::to_string(stamp));
        }
        const bool committed = stamp != native_close_stamp;
        if (state == 0 && arg == 0 && !logged_resume) {
            logged_resume = true;
            if (debug_logging) mod.info("RAC2: gameplay resumed before native wheel close; retaining extra page");
        }
        if (frame) ++closing_frames;
        if (committed || !wheel_or_fade || closing_frames >= kMaxClosingFrames) {
            if (committed) {
                const auto selected = mem.read<std::int32_t>(mod.relocate(addresses.kWheelClosedSelection));
                const auto& page = banks.slots(banks.active_page());
                const auto expected = selected >= 0 && selected < static_cast<int>(page.size())
                    ? page[static_cast<std::size_t>(selected)] : 0;
                if (debug_logging) mod.info("RAC2: native wheel committed slot " + std::to_string(selected) +
                         " on page " + std::to_string(page_index(banks.active_page()) + 1) +
                         "; expected item " + std::to_string(expected) +
                         "; pending item " +
                         std::to_string(mem.read<std::int32_t>(mod.relocate(addresses.kPendingItem))) +
                         "; equipped item " +
                         std::to_string(mem.read<std::int32_t>(mod.relocate(addresses.kEquippedItem))) +
                         "; closing frames " + std::to_string(closing_frames));
            } else {
                mod.warn("RAC2: closing projection ended without observed commit; state=" +
                         std::to_string(state) + " arg=" + std::to_string(arg) +
                         " frames=" + std::to_string(closing_frames));
            }
            restore();
            cancel_wheel(last_l1, last_r1);
            return true;
        }
        // Unlike the held-wheel path, keep the projection live across
        // frame callbacks: the game's selection may happen on a later tick
        // even if no further pad report is received.
        if (!projection_active) {
            const auto primary = mem.read<Slots>(mod.relocate(addresses.kNativeSlots));
            Handles handles{};
            const auto page = shown_page(banks.active_page(), handles);
            if (!valid_game_slots(primary, kRac2MaxItemId) ||
                !project(primary, page, status.loads, handles)) {
                mod.warn("RAC2: unable to retain closing projection");
                cancel_wheel(last_l1, last_r1);
                return true;
            }
        }
        last_triangle = triangle;
        return true;
    }

    // Native HUD slot 3 (0x23 = slot 3 + 0x20 flag) is registered by both
    // paused and unpaused Quick Select. The two native wheel draw routines
    // use the same fade byte at +0x70, ramping from 0 to 8.
    // g_hud_elements: rac2-decomp/include/names/executable.h, regional
    // rac2_version.h maps. Setup/layout: src/game/00288D88-g8.c and
    // 00288D88.c. Do not alter the HUD record or the gameplay session.
    bool native_wheel_visible(const openrac_play_status& status) const {
        if (mod.loaded_level() < 0 ||
            (status.phase != OPENRAC_PLAY_PLAYING && !native_wheel_menu(status)))
            return false;
        const auto base = mod.relocate(addresses.kHudElements);
        if (!guest_range(base, 4 * 0x90)) return false;
        const auto slot = base + 3 * 0x90;
        const auto mem = mod.memory();
        return rac2_close::visible_hud_slot(
            mem.read<std::uint32_t>(slot + 0x04),
            mem.read<std::uint32_t>(slot + 0x20),
            mem.read<std::uint32_t>(slot + 0x24),
            mem.read<openrac::gaddr>(slot + 0x18),
            mem.read<openrac::gaddr>(slot + 0x38),
            mem.read<std::uint8_t>(slot + 0x70));
    }

    bool native_wheel_menu(const openrac_play_status& status) const {
        if (mod.loaded_level() < 0 || status.phase != OPENRAC_PLAY_MENU) return false;
        const auto mem = mod.memory();
        return mem.read<std::int32_t>(mod.relocate(addresses.kGameState)) == kDialogState &&
               mem.read<std::int32_t>(mod.relocate(addresses.kStateArg)) == kQuickSelectArg;
    }

    bool wheel_phase(const openrac_play_status& status) {
        if (mod.loaded_level() < 0) return false;
        if (status.phase == OPENRAC_PLAY_PLAYING) {
            last_game_state = last_state_arg = -1;
            return true;
        }
        if (status.phase == OPENRAC_PLAY_MENU) {
            const auto mem = mod.memory();
            const auto state = mem.read<std::int32_t>(mod.relocate(addresses.kGameState));
            const auto arg = mem.read<std::int32_t>(mod.relocate(addresses.kStateArg));
            const bool quick = state == kDialogState && arg == kQuickSelectArg;
            if (quick && !native_seen) {
                native_seen = true;
                native_loads = status.loads;
                native_close_stamp = close_stamp();
            }
            if ((banks.wheel_open() || quick) &&
                (state != last_game_state || arg != last_state_arg)) {
                last_game_state = state;
                last_state_arg = arg;
                if (debug_logging) mod.info("RAC2: menu transition state=" + std::to_string(state) +
                         " arg=" + std::to_string(arg) +
                         (quick ? " (Quick Select)" : " (not Quick Select)"));
            }
            return quick;
        }
        return false;
    }

    void cancel_wheel(bool l1, bool r1) {
        closing = native_seen = false;
        closing_frames = 0;
        banks.close_wheel();
        wheel.before_update(banks, false, l1, r1);
        last_triangle = false;
        visible_page.store(0, std::memory_order_relaxed);
        last_game_state = last_state_arg = -1;
    }

    void sync_inventory() {
        if (banks.page_count() < 2 || mod.loaded_level() == kLoadMenuLevel) return;
        const auto mem = mod.memory();
        const auto primary = mem.read<Slots>(mod.relocate(addresses.kNativeSlots));
        if (!valid_game_slots(primary, kRac2MaxItemId)) return;
        banks.set_primary(primary);
        const auto order = mem.read<rac2_inventory::Order>(mod.relocate(addresses.kInventoryOrder));
        const auto owned = mem.read<rac2_inventory::Owned>(mod.relocate(addresses.kInventoryOwned));
        // The native list has six-bit IDs and ownership flags. Exclude
        // entries the native ring editor would reject (no icon / 0xEA7E).
        auto eligible = owned;
        for (std::int32_t id = 1; id <= kRac2MaxItemId; ++id) {
            if (!rac2_inventory::is_owned(owned, id)) continue;
            const auto icon = icon_for(id);
            if (icon == 0 || icon == 0xEA7E) eligible[static_cast<std::size_t>(id)] = 0;
        }
        // The framework's item stands for its custom weapons: never a stock item to add.
        const auto px = proxy();
        if (px > 0) eligible[static_cast<std::size_t>(px)] = 0;
        if (!logged_inventory && std::any_of(primary.begin(), primary.end(),
                                              [](auto item) { return item != 0; })) {
            std::string ids;
            for (auto entry : order) {
                const auto id = rac2_inventory::order_item(entry);
                if (rac2_inventory::is_owned(eligible, id))
                    ids += " " + std::to_string(id);
            }
            if (!ids.empty() || !warned_inventory)
                if (debug_logging) mod.info("RAC2: eligible owned list IDs:" + (ids.empty() ? std::string(" (none)") : ids));
            // Retry logging when the inventory becomes available after loading.
            logged_inventory = !ids.empty();
            if (!logged_inventory && !warned_inventory) {
                warned_inventory = true;
                std::string raw;
                for (auto entry : order) raw += " " + std::to_string(entry);
                if (debug_logging) mod.info("RAC2: initial raw inventory list:" + raw);
            }
        }
        auto changed = rac2_inventory::fill_owned_pages(banks, order, eligible, customised);
        if (weapons && px > 0) {
            const auto tidied = rac2_inventory::tidy_weapon_ids(banks, weapon_ids, px);
            std::vector<std::string> candidates, listed;
            const auto count = weapons->count();
            for (std::uint32_t h = 1; h <= count; ++h) {
                orw_catalog_entry e{};
                e.size = sizeof e;
                if (weapons->describe(h, &e) == ORW_OK && e.available && e.id &&
                    WeaponIdStore::valid_id(e.id)) candidates.emplace_back(e.id);
            }
            for (std::size_t i = 0; i < primary.size(); ++i)
                if (primary[i] == px) listed.push_back(weapon_id(slot_weapon(static_cast<int>(i))));
            const auto placed = rac2_inventory::fill_custom_pages(banks, weapon_ids, candidates,
                                                                   listed, px, customised);
            for (std::size_t p = 1; p < kMaxPages; ++p) {
                if (placed[p] && debug_logging)
                    mod.info("RAC2: custom weapon put on wheel " + std::to_string(p + 1));
                changed[p] = changed[p] || tidied[p] || placed[p];
            }
        }
        for (std::size_t p = 1; p < banks.page_count(); ++p) {
            if (changed[p]) {
                dirty_pages[p] = true;
                const auto& slots = banks.slots(page_at(p));
                if (debug_logging) mod.info("RAC2: populated wheel " + std::to_string(p + 1) + " with " +
                         std::to_string(std::count_if(slots.begin(), slots.end(),
                             [](auto item) { return item != 0; })) + " items");
            }
            if (!dirty_pages[p] || last_save_slot < 0) continue;
            auto& destination = customised[p] ? custom_store : store;
            if (save_page(destination, last_save_slot, page_at(p))) {
                dirty_pages[p] = false;
                if (debug_logging) mod.info("RAC2: saved populated extra wheel " + std::to_string(p + 1));
            } else if (!warned_store) {
                warned_store = true;
                mod.warn("RAC2: could not save extra wheel; will retry");
            }
        }
    }

    int native_save_slot() const {
        const auto mem = mod.memory();
        const auto state = mod.relocate(addresses.kMemcardState);
        if (!guest_range(state, kActiveCardOffset + sizeof(std::int32_t))) return -1;
        const auto card = mem.read<std::int32_t>(state + kActiveCardOffset);
        if (card < 0 || card > 1) return -1;
        const auto slot = mem.read<std::int16_t>(state +
            static_cast<openrac::gaddr>(card) * kCardStride + kCardFileOffset);
        return rac2_save_slot::native_key(card, slot);
    }

    void refresh_slot() {
        // Do not adopt a highlighted/queued save while browsing menus or
        // while the loading screen still contains the previous inventory.
        // The editor and gameplay wheel both retain the last confirmed key.
        const auto status = mod.play_status();
        if (status.phase != OPENRAC_PLAY_PLAYING || mod.loaded_level() < 0 ||
            mod.loaded_level() == kLoadMenuLevel || banks.wheel_open() ||
            editor_active || closing) return;
        const int host_slot = mod.save_slot_current();
        const int native_slot = native_save_slot();
        const int slot = rac2_save_slot::choose(host_slot, manual_profile, native_slot);
        if (slot == last_save_slot) return;
        if (debug_logging) mod.info("RAC2: layout key change " + std::to_string(last_save_slot) + " -> " +
                 std::to_string(slot) + " (host=" + std::to_string(host_slot) +
                 ", native=" + std::to_string(native_slot) + ")");
        // Retry any failed writes against the OLD key before discarding it.
        if (last_save_slot >= 0) {
            for (std::size_t p = 1; p < kMaxPages; ++p) {
                if (!dirty_pages[p]) continue;
                auto& destination = customised[p] ? custom_store : store;
                if (!save_page(destination, last_save_slot, page_at(p)))
                    mod.warn("RAC2: could not flush old layout page " + std::to_string(p + 1));
            }
        }
        last_save_slot = slot;
        dirty_pages.fill(false);
        customised.fill(false);
        warned_store = false;
        warned_cache = false;
        logged_projection = false;
        logged_inventory = warned_inventory = false;
        closing = native_seen = false;
        closing_frames = 0;
        wheel = WheelSession{};
        for (std::size_t p = 1; p < kMaxPages; ++p) {
            const auto custom = custom_store.load(slot, page_at(p));
            customised[p] = custom.has_value();
            banks.set_page(page_at(p), custom.value_or(store.load(slot, page_at(p)).value_or(Slots{})));
            weapon_ids[p] = weapon_store.load(slot, page_at(p)).value_or(WeaponIds{});
        }
        place_weapon_ids();
        banks.close_wheel();
        visible_page.store(0, std::memory_order_relaxed);
        if (slot < 0) mod.info("RAC2: no confirmed save slot; extra pages are session-only");
        else if (slot >= 100) mod.info("RAC2: loaded manual layout profile " + std::to_string(slot - 99));
        else mod.info("RAC2: loaded extra wheels for save slot " + std::to_string(slot % 4 + 1) +
                      " (card " + std::to_string(slot / 4 + 1) +
                      ", " + (rac2_save_slot::valid(host_slot) ? "host" : "native") + ")");
        if (slot >= 0) {
            for (std::size_t p = 1; p < kMaxPages; ++p)
                if (customised[p])
                    mod.info("RAC2: restored custom page " + std::to_string(p + 1));
        }
    }

    static bool guest_range(openrac::gaddr addr, std::size_t size) {
        return addr >= 0x10000 && addr < kGuestRamSize &&
               size <= kGuestRamSize - addr;
    }

    // These constants come from the executable, NOT the loaded planet.
    // relocate_level(current, address) returns the input unchanged.
    // Resolve the actual ring through the same pointer chain as its
    // native update/draw code: pages[page_index].
    openrac::gaddr live_cache() const {
        const auto mem = mod.memory();
        const auto count_addr = mod.relocate(addresses.kRadialSlotCount);
        const auto index_addr = mod.relocate(addresses.kRadialPageIndex);
        const auto pages_addr = mod.relocate(addresses.kRadialPages);
        if (!guest_range(count_addr, 4) || !guest_range(index_addr, 4) ||
            !guest_range(pages_addr, 4)) return 0;
        if (mem.read<std::int32_t>(count_addr) != 8 ||
            mem.read<std::int32_t>(index_addr) != 0) return 0;
        const auto pages = mem.read<openrac::gaddr>(pages_addr);
        if (!guest_range(pages, 4) || pages % 4 != 0) return 0;
        const auto cache = mem.read<openrac::gaddr>(pages);
        return guest_range(cache, sizeof(Cache)) && cache % 4 == 0 ? cache : 0;
    }

    // Original weapon_menu_init_slots uses executable g_weapon_table,
    // indexed by g_item_slot_to_record. Use executable-to-active relocation.
    std::uint32_t icon_for(std::int32_t item) const {
        const auto mem = mod.memory();
        const auto map = mod.relocate(addresses.kItemMap);
        const auto records = mod.relocate(addresses.kItemRecords);
        if (item < 0 || item > kRac2MaxItemId ||
            !guest_range(map, kRac2MaxItemId + 1)) return 0;
        const auto mapping = mem.read<std::uint8_t>(map + static_cast<openrac::gaddr>(item));
        if (!guest_range(records, (static_cast<std::size_t>(mapping) + 1) * kRecordStride))
            return 0;
        return mem.read<std::uint16_t>(records + mapping * kRecordStride + 0x3C);
    }

    bool project(const Slots& primary, const Slots& secondary, std::uint32_t loads,
                 const Handles& handles) {
        if (!valid_game_slots(secondary, kRac2MaxItemId)) return false;
        const auto mem = mod.memory();
        const auto cache_addr = live_cache();
        if (!cache_addr) {
            if (!warned_cache) {
                warned_cache = true;
                mod.warn("RAC2: native radial page unavailable; refusing projection");
            }
            return false;
        }
        const auto cache = mem.read<Cache>(cache_addr);
        // Require a native ring that matches the canonical page and item
        // records before writing anything. Never write to an unverified pointer.
        bool good = false;
        for (std::size_t i = 0; i < primary.size(); ++i) {
            const auto expected = icon_for(primary[i]);
            // A custom weapon's slot shows its own icon (the framework sets it): any icon will do.
            const bool icon_ok = is_proxy(primary[i]) ? cache[i].icon != 0
                : cache[i].icon == expected && (primary[i] == 0 || expected != 0);
            if (cache[i].item != primary[i] || !icon_ok) {
                if (!warned_cache) {
                    mod.warn("RAC2 HUD cache mismatch at slot " + std::to_string(i) +
                             ": native item " + std::to_string(primary[i]) +
                             ", cache item " + std::to_string(cache[i].item) +
                             ", cache icon " + std::to_string(cache[i].icon) +
                             ", expected icon " + std::to_string(expected) +
                             ", live cache " + std::to_string(cache_addr) +
                             ", relocated cache " + std::to_string(mod.relocate(addresses.kHudCache)) +
                             ", records " + std::to_string(mod.relocate(addresses.kItemRecords)) +
                             "; skipping extra page");
                    warned_cache = true;
                }
                return false;
            }
            good = good || primary[i] != 0;
        }
        if (!good) return false;
        auto replacement = cache;
        for (std::size_t i = 0; i < secondary.size(); ++i) {
            replacement[i].item = secondary[i];
            replacement[i].icon = is_proxy(secondary[i]) ? weapon_icon(handles[i])
                                                         : icon_for(secondary[i]);
            if (secondary[i] != 0 && replacement[i].icon == 0) {
                if (!warned_cache) {
                    warned_cache = true;
                    mod.warn("RAC2: missing icon for extra item " + std::to_string(secondary[i]));
                }
                return false;
            }
        }
        previous_slots = primary;
        previous_weapons = slot_weapons();
        previous_cache = cache;
        published_slots = secondary;
        published_cache = replacement;
        projected_slots = mod.relocate(addresses.kNativeSlots);
        projected_cache = cache_addr;
        projected_loads = loads;
        mem.write(projected_slots, secondary);
        mem.write(cache_addr, replacement);
        tell_weapons(secondary, handles);
        projection_active = true;
        if (warned_cache || !logged_projection) {
            if (debug_logging) mod.info("RAC2: native HUD cache matched at " + std::to_string(cache_addr) +
                     "; extra pages available");
            warned_cache = false;
            logged_projection = true;
        }
        return true;
    }

    void restore() {
        if (!projection_active) return;
        projection_active = false;
        const auto mem = mod.memory();
        // Undo fields still carrying the projection, not native changes.
        auto slots = mem.read<Slots>(projected_slots);
        for (std::size_t i = 0; i < slots.size(); ++i) {
            if (slots[i] != published_slots[i]) continue;
            slots[i] = previous_slots[i];
            set_slot_weapon(static_cast<int>(i), previous_weapons[i]);
        }
        mem.write(projected_slots, slots);
        // Overlay memory can be replaced by a level load.
        if (mod.loaded_level() < 0 || mod.play_status().loads != projected_loads) return;
        auto cache = mem.read<Cache>(projected_cache);
        for (std::size_t i = 0; i < cache.size(); ++i) {
            // The framework may give a custom weapon's slot its icon again: the item decides.
            if (cache[i].item == published_cache[i].item &&
                (is_proxy(cache[i].item) || cache[i].icon == published_cache[i].icon)) {
                cache[i].item = previous_cache[i].item;
                cache[i].icon = previous_cache[i].icon;
            }
        }
        mem.write(projected_cache, cache);
    }

    // ---- openrac-weapons (optional) ----
    // The native item every custom weapon shows as (33 on RAC2), or -1 without the framework.
    std::int32_t proxy() const {
        if (proxy_item > 0 || !catalog || catalog->count() == 0) return proxy_item;
        orw_catalog_entry e{};
        e.size = sizeof e;
        if (catalog->describe(1, &e) == ORW_OK && e.item > 0 && e.item <= kRac2MaxItemId)
            proxy_item = e.item;
        return proxy_item;
    }
    // With openrac-weapons linked its Weapons grid owns L2/R2 in the editor: EQS uses L3/R3.
    bool sticks_page_editor() const { return weapons != nullptr; }
    bool is_proxy(std::int32_t item) const { return item > 0 && catalog && item == proxy(); }
    std::uint32_t weapon_handle(const std::string& id) const {
        std::uint32_t h = 0;
        if (!weapons || id.empty() || weapons->find(id.c_str(), &h) != ORW_OK) return 0;
        return h;
    }
    std::string weapon_id(std::uint32_t h) const {
        orw_catalog_entry e{};
        e.size = sizeof e;
        if (!weapons || h == 0 || weapons->describe(h, &e) != ORW_OK || !e.id) return {};
        return e.id;
    }
    // The icon a usable custom weapon is shown with on this level; 0 when it can't be shown.
    std::uint32_t weapon_icon(std::uint32_t h) const {
        orw_catalog_entry e{};
        e.size = sizeof e;
        if (!weapons || h == 0 || weapons->describe(h, &e) != ORW_OK || !e.available) return 0;
        if (e.icon != 0 && e.icon != 0xEA7E) return e.icon;
        const auto fallback = icon_for(proxy());
        return fallback == 0xEA7E ? 0 : fallback;
    }
    std::uint32_t slot_weapon(int slot) const {
        std::uint32_t h = 0;
        if (!weapons || weapons->slot_weapon(slot, &h) != ORW_OK) return 0;
        return h;
    }
    Handles slot_weapons() const {
        Handles out{};
        for (std::size_t i = 0; i < out.size(); ++i) out[i] = slot_weapon(static_cast<int>(i));
        return out;
    }
    void set_slot_weapon(int slot, std::uint32_t h) const {
        if (!weapons) return;
        if (weapons->set_slot_weapon(slot, h) != ORW_OK && h != 0) weapons->set_slot_weapon(slot, 0);
    }
    // Tells the framework which custom weapon each slot now stands for (after writing them).
    void tell_weapons(const Slots& slots, const Handles& handles) {
        if (!weapons) return;
        for (std::size_t i = 0; i < slots.size(); ++i)
            set_slot_weapon(static_cast<int>(i), is_proxy(slots[i]) ? handles[i] : 0);
    }
    Handles page_weapons(std::size_t p) const {
        Handles out{};
        for (std::size_t i = 0; i < out.size(); ++i) out[i] = weapon_handle(weapon_ids[p][i]);
        return out;
    }
    // A page as the wheel may show it: items not owned, and custom weapons not usable, empty.
    Slots shown_page(Page p, Handles& handles) {
        auto page = banks.slots(p);
        handles = page_weapons(page_index(p));
        const auto owned = mod.memory().read<rac2_inventory::Owned>(
            mod.relocate(addresses.kInventoryOwned));
        for (std::size_t i = 0; i < page.size(); ++i) {
            if (is_proxy(page[i])) {
                if (weapon_icon(handles[i]) == 0) page[i] = 0;
            } else if (!rac2_inventory::is_owned(owned, page[i])) {
                page[i] = 0;
            }
            if (!is_proxy(page[i])) handles[i] = 0;
        }
        return page;
    }
    // A save's ids go back into empty slots of their pages (EQS saves 0 there).
    void place_weapon_ids() {
        const auto px = proxy();
        if (!weapons || px <= 0) return;
        for (std::size_t p = 1; p < kMaxPages; ++p) {
            for (std::size_t i = 0; i < 8; ++i) {
                auto& id = weapon_ids[p][i];
                if (id.empty()) continue;
                const auto item = banks.slots(page_at(p))[i];
                if (item == 0) banks.set_slot(page_at(p), i, px);
                else if (item != px) id.clear();
            }
        }
    }
    // Saves a page's items (custom weapons as 0) and, with the framework, its weapon ids.
    bool save_page(SlotStore& destination, int slot, Page p) {
        const auto index = page_index(p);
        if (!destination.save(slot, p, rac2_inventory::items_to_save(banks.slots(p), proxy())))
            return false;
        if (weapons && !weapon_store.save(slot, p, weapon_ids[index]) && !warned_weapon_store) {
            warned_weapon_store = true;
            mod.warn("RAC2: could not save custom weapon ids for wheel " + std::to_string(index + 1));
        }
        return true;
    }

    openrac::Mod& mod;
    const AddressProfile& addresses;
    SlotStore store;
    SlotStore custom_store;
    WeaponIdStore weapon_store;
    const orw_service_v1* catalog = nullptr;  // any openrac-weapons service v1
    const orw_service_v1* weapons = nullptr;  // one with the quick select calls (0.53.0+)
    mutable std::int32_t proxy_item = -1;  // found once the framework has a weapon
    rac2_inventory::PageWeaponIds weapon_ids{};
    Handles previous_weapons{}, editor_primary_weapons{};
    bool warned_weapon_store = false;
    Banks banks;
    bool debug_logging = false;
    KeyBindings editor_left, editor_right, editor_clear;
    int manual_profile = -1;
    bool editor_active = false, editor_exiting = false, editor_warned = false;
    std::size_t editor_page = 0;
    std::uint16_t editor_previous = 0;
    std::uint32_t editor_loads = 0;
    openrac::gaddr editor_cache = 0, last_editor_source = 0;
    rac2_inventory::Changed customised{};
    WheelSession wheel;
    int last_save_slot = -2;
    int last_game_state = -1, last_state_arg = -1;
    std::atomic<int> visible_page{0};
    bool last_triangle = false;
    bool last_l1 = false, last_r1 = false;
    bool warned_cache = false;
    bool logged_projection = false;
    bool logged_inventory = false, warned_inventory = false;
    bool projection_active = false;
    bool native_seen = false, closing = false, logged_resume = false;
    std::uint32_t native_loads = 0, native_close_stamp = 0;
    unsigned closing_frames = 0;
    bool warned_store = false;
    std::array<bool, kMaxPages> dirty_pages{};
    openrac::gaddr projected_slots = 0;
    openrac::gaddr projected_cache = 0;
    std::uint32_t projected_loads = 0;
    Slots previous_slots{}, published_slots{};
    Cache previous_cache{}, published_cache{};
};

std::unique_ptr<Runtime> runtime;
} // namespace

void load_rac2(openrac::Mod& mod) {
    if (!mod.has_overlay_phases())
        throw openrac::Error("RAC2 requires OpenRAC mod API 1.31+");
    runtime = std::make_unique<Runtime>(mod);
    Runtime& r = *runtime;
    mod.on_pad([&r](int port, std::uint8_t* report, int size) {
        r.on_pad(port, report, size);
    });
    mod.on_frame([&r]() { r.on_frame(); });
    if (!mod.on_overlay_phases(
            [](void* user, const openrac_overlay* overlay) {
                static_cast<Runtime*>(user)->draw_overlay(overlay);
            }, &r, OPENRAC_OVERLAY_PLAYING | OPENRAC_OVERLAY_MENU))
        throw openrac::Error("RAC2 menu overlay registration refused");
    mod.hook<openrac::rac2::Item_Give>(
        [&r](auto original, std::int32_t item) {
            r.before_item_give();
            original(item);
        });
    // Optional: openrac-weapons' custom weapons on the extra wheels. Either mod works alone.
    if (mod.has_services()) {
        mod.on_mods_loaded([&r, &mod]() {
            // Custom Weapon Framework 0.57.0+ (custom-weapon-framework); before that it was
            // openrac-weapons, whose service had the old name.
            const auto* service = mod.service<orw_service_v1>(ORW_SERVICE_NAME, ORW_SERVICE_VERSION);
            if (!service)
                service = mod.service<orw_service_v1>(ORW_SERVICE_NAME_OLD, ORW_SERVICE_VERSION);
            r.link_weapons(service);
        });
    }
    mod.info("Expanded Quick Select 2.1.1: RAC2 Quick Select enabled (disc " +
             std::string(mod.version()) + ")");
}
} // namespace expanded_quick_select
