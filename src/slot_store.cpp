#include "expanded_quick_select/slot_store.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <string>
#include <system_error>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace expanded_quick_select {
namespace {
namespace fs = std::filesystem;

constexpr std::size_t kItemCount = 8;
constexpr std::size_t kBodySize = 4 + 2 + 2 + 4 * kItemCount;
constexpr std::size_t kFileSize = kBodySize + 4;
constexpr int kMaxSaveSlot = 127;
// RAC1's quick-select item table is indexed by actual item IDs 0..39.
using Bytes = std::array<std::uint8_t, kFileSize>;

bool valid_slot(int slot) { return slot >= 0 && slot <= kMaxSaveSlot; }
bool valid_items(const Slots& items, std::int32_t max_item_id) {
    for (const std::int32_t id : items) {
        if (id < 0 || id > max_item_id) return false;
    }
    return true;
}

void put_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    for (std::size_t i = 0; i < 4; ++i) {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
}

std::uint32_t get_u32(const Bytes& bytes, std::size_t offset) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(bytes[offset + i]) << (8 * i);
    }
    return value;
}

std::uint32_t checksum(const Bytes& bytes) {
    std::uint32_t hash = 2166136261u; // FNV-1a (corruption check, not security)
    for (std::size_t i = 0; i < kBodySize; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

Bytes encode(const Slots& slots) {
    Bytes bytes{};
    bytes[0] = 'E'; bytes[1] = 'Q'; bytes[2] = 'S'; bytes[3] = '1';
    bytes[4] = 1; // format version, little-endian u16
    for (std::size_t i = 0; i < kItemCount; ++i) {
        put_u32(bytes, 8 + 4 * i, static_cast<std::uint32_t>(slots[i]));
    }
    put_u32(bytes, kBodySize, checksum(bytes));
    return bytes;
}

std::optional<Slots> decode(const Bytes& bytes, std::int32_t max_item_id) {
    if (bytes[0] != 'E' || bytes[1] != 'Q' || bytes[2] != 'S' || bytes[3] != '1'
        || bytes[4] != 1 || bytes[5] != 0 || bytes[6] != 0 || bytes[7] != 0
        || get_u32(bytes, kBodySize) != checksum(bytes)) {
        return std::nullopt;
    }
    Slots slots{};
    for (std::size_t i = 0; i < kItemCount; ++i) {
        const std::uint32_t item = get_u32(bytes, 8 + i * 4);
        if (item > static_cast<std::uint32_t>(max_item_id)) return std::nullopt;
        slots[i] = static_cast<std::int32_t>(item);
    }
    return slots;
}

bool replace_file(const fs::path& source, const fs::path& destination);

// Writes `bytes` to `path` through a temporary file in the same folder.
bool write_atomically(const fs::path& path, const char* bytes, std::size_t size) {
    std::error_code error;
    fs::create_directories(path.parent_path(), error);
    if (error) return false;
    static std::atomic<std::uint64_t> serial{0};
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path temporary = path.string() + "." + std::to_string(unique) + "." +
        std::to_string(serial++) + ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) return false;
        stream.write(bytes, static_cast<std::streamsize>(size));
        stream.flush();
        const bool good = static_cast<bool>(stream);
        stream.close();
        if (!good || !stream) {
            fs::remove(temporary, error);
            return false;
        }
    }
    if (!replace_file(temporary, path)) {
        fs::remove(temporary, error);
        return false;
    }
    return true;
}

bool replace_file(const fs::path& source, const fs::path& destination) {
#ifdef _WIN32
    return ::MoveFileExW(source.c_str(), destination.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code error;
    fs::rename(source, destination, error);
    return !error;
#endif
}
} // namespace

SlotStore::SlotStore(fs::path mod_data_dir, std::int32_t max_item_id)
    : mod_data_dir_(std::move(mod_data_dir)),
      max_item_id_(max_item_id >= 0 && max_item_id <= 255 ? max_item_id : 39) {}

fs::path SlotStore::path_for(int save_slot, Page page) const {
    const auto prefix = "save-slot-" + std::to_string(save_slot);
    // Preserve v0.1.6's exact filename for the already-saved second wheel.
    return mod_data_dir_ / (page == Page::Secondary ? prefix + ".dat"
        : prefix + "-page-" + std::to_string(page_index(page) + 1) + ".dat");
}

std::optional<Slots> SlotStore::load(int save_slot) const {
    return load(save_slot, Page::Secondary);
}
std::optional<Slots> SlotStore::load(int save_slot, Page page) const {
    if (!valid_slot(save_slot) || page_index(page) == 0 ||
        page_index(page) >= kMaxPages || mod_data_dir_.empty()) return std::nullopt;
    std::ifstream stream(path_for(save_slot, page), std::ios::binary);
    if (!stream) return std::nullopt;
    Bytes bytes{};
    stream.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
    if (stream.gcount() != static_cast<std::streamsize>(bytes.size())
        || stream.peek() != std::char_traits<char>::eof()) {
        return std::nullopt;
    }
    return decode(bytes, max_item_id_);
}

bool SlotStore::save(int save_slot, const Slots& secondary) const {
    return save(save_slot, Page::Secondary, secondary);
}
bool SlotStore::save(int save_slot, Page page, const Slots& secondary) const {
    if (!valid_slot(save_slot) || page_index(page) == 0 ||
        page_index(page) >= kMaxPages || !valid_items(secondary, max_item_id_) ||
        mod_data_dir_.empty()) {
        return false;
    }
    std::error_code error;
    fs::create_directories(mod_data_dir_, error);
    if (error) return false;

    static std::atomic<std::uint64_t> serial{0};
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path temporary = path_for(save_slot, page).string() + "." +
        std::to_string(unique) + "." + std::to_string(serial++) + ".tmp";
    const Bytes bytes = encode(secondary);
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) return false;
        stream.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        stream.flush();
        if (!stream) {
            stream.close();
            fs::remove(temporary, error);
            return false;
        }
        stream.close();
        if (!stream) {
            fs::remove(temporary, error);
            return false;
        }
    }
    if (!replace_file(temporary, path_for(save_slot, page))) {
        fs::remove(temporary, error);
        return false;
    }
    return true;
}

constexpr char kWeaponMagic[] = "EQSW1";
constexpr std::size_t kMaxWeaponId = 96;

WeaponIdStore::WeaponIdStore(fs::path dir) : dir_(std::move(dir)) {}

bool WeaponIdStore::valid_id(const std::string& id) {
    if (id.size() > kMaxWeaponId) return false;
    for (const char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                        c == '-' || c == '_' || c == '/' || c == '.';
        if (!ok) return false;
    }
    return true;
}

fs::path WeaponIdStore::path_for(int save_slot, Page page) const {
    return dir_ / ("save-slot-" + std::to_string(save_slot) + "-page-" +
                   std::to_string(page_index(page) + 1) + ".txt");
}

std::optional<WeaponIds> WeaponIdStore::load(int save_slot, Page page) const {
    if (!valid_slot(save_slot) || page_index(page) == 0 ||
        page_index(page) >= kMaxPages || dir_.empty()) return std::nullopt;
    std::ifstream stream(path_for(save_slot, page), std::ios::binary);
    if (!stream) return std::nullopt;
    std::string line;
    if (!std::getline(stream, line) || line != kWeaponMagic) return std::nullopt;
    WeaponIds ids;
    for (auto& id : ids) {
        if (!std::getline(stream, line) || !valid_id(line)) return std::nullopt;
        id = line;
    }
    return ids;
}

bool WeaponIdStore::save(int save_slot, Page page, const WeaponIds& ids) const {
    if (!valid_slot(save_slot) || page_index(page) == 0 ||
        page_index(page) >= kMaxPages || dir_.empty()) return false;
    std::string text = std::string(kWeaponMagic) + "\n";
    for (const auto& id : ids) {
        if (!valid_id(id)) return false;
        text += id + "\n";
    }
    return write_atomically(path_for(save_slot, page), text.data(), text.size());
}

} // namespace expanded_quick_select
