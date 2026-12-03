#pragma once
#include "rac2_input.hpp"
#include <string>
#include <string_view>

namespace expanded_quick_select::rac2_keyboard {
inline std::uint16_t editor_buttons(bool previous, bool next, bool clear) noexcept {
    return (previous ? rac2_input::kL2 : 0) | (next ? rac2_input::kR2 : 0) |
           (clear ? rac2_input::kSquare : 0);
}
inline std::string key_label(std::string_view name) {
    if (name.size()==4 && name.substr(0,3)=="Key") return std::string(name.substr(3));
    if (name.size()==6 && name.substr(0,5)=="Digit") return std::string(name.substr(5));
    if (name=="ControlLeft" || name=="ControlRight") return "CTRL";
    if (name=="ShiftLeft" || name=="ShiftRight") return "SHIFT";
    if (name=="AltLeft" || name=="AltRight") return "ALT";
    if (name=="MouseLeft") return "LMB";
    if (name=="MouseRight") return "RMB";
    if (name=="MouseMiddle") return "MMB";
    if (name=="MouseBack") return "MOUSE 4";
    if (name=="MouseForward") return "MOUSE 5";
    if (name=="Delete") return "DEL";
    if (name=="Backspace") return "BACKSPACE";
    std::string result(name);
    for (auto& c : result) if (c>='a' && c<='z') c=static_cast<char>(c-'a'+'A');
    return result;
}
inline std::string page_hint(unsigned page, unsigned count,
                             const std::string& previous, const std::string& next) {
    auto number="PAGE " + std::to_string(page) + " / " + std::to_string(count);
    return count>1 ? previous+"   "+number+"   "+next : number;
}
} // namespace expanded_quick_select::rac2_keyboard
