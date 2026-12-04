#pragma once
#include <cstdint>
#include <cstddef>

namespace expanded_quick_select::rac2_close {
// The native paused wheel may return to state 0 before its HUD selector
// finishes. Only use this predicate inside an already observed session,
// with the same load generation and a bounded timeout.
constexpr bool context(bool menu_phase, bool playing_phase,
                       std::int32_t state, std::int32_t arg) noexcept {
    return (menu_phase && state == 4 && (arg == 7 || arg == 0)) ||
           ((playing_phase || menu_phase) && state == 0 && arg == 0);
}
// Both native draw routines use slot 3 with flag 0x20, id 0 and the
// same 0..8 fade counter. Require the active and requested draw callbacks
// to agree, so a pending replacement or closed slot cannot show the hint.
constexpr bool visible_hud_slot(std::uint32_t active_flags, std::uint32_t id,
                                std::uint32_t pending_flags, std::uint32_t draw,
                                std::uint32_t pending_draw, std::uint8_t fade) noexcept {
    return (active_flags & 0x20u) && (pending_flags & 0x20u) &&
           id == 0 && draw != 0 && draw == pending_draw && fade > 0 && fade <= 8;
}
// The speculative input session and retained closing projection are not proof
// that the native Quick Select screen is visible. Keep presentation independent.
constexpr bool show_gameplay_hint(bool native_wheel_visible, bool wheel_open,
                                  std::size_t page_count) noexcept {
    return native_wheel_visible && wheel_open && page_count > 1;
}
} // namespace expanded_quick_select::rac2_close
