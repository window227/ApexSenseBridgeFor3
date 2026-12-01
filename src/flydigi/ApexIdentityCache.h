#pragma once

#include "core/DeviceInfo.h"

#include <chrono>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace asb::flydigi {

// Persists the last successfully verified 0xEC identity reply so a bridge
// process can reuse it when a Flydigi V1 receiver refuses a second GetInfo
// query after entering its continuous 0x04 state-report stream. This is a
// known firmware behaviour of the APEX 3 / APEX 4 2.4 GHz receiver: GetInfo
// is answered only in the short window right after enumeration.
//
// Entries are keyed by a stable device fingerprint (VID/PID, usage page,
// interface number, product and serial strings) and expire after a short
// window. The cached payload is the raw 32-byte reply; it is replayed through
// Apex5Identity::parseApex4Reply so every existing model/capability check
// still applies. Files are written atomically and partial reads are treated
// as a cache miss, so an identify probe and a bridge process can share the
// cache safely.
class ApexIdentityCache {
public:
    static constexpr auto kFreshnessWindow = std::chrono::minutes(10);

    explicit ApexIdentityCache(std::filesystem::path path);

    [[nodiscard]] static std::filesystem::path defaultPath();

    void setFreshnessWindow(std::chrono::milliseconds window) noexcept;

    // Store a verified reply keyed by the device fingerprint.
    [[nodiscard]] bool store(const HidDeviceInfo& info,
                             std::span<const std::uint8_t> reply,
                             std::string& error) noexcept;

    // Return a fresh, fingerprint-matching reply, or std::nullopt on a miss.
    // A miss is not an error; `error` is only populated on a genuine I/O or
    // parse fault that is worth surfacing in diagnostics.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> load(
        const HidDeviceInfo& info, std::string& error) const noexcept;

    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
    std::chrono::milliseconds window_{kFreshnessWindow};
};

} // namespace asb::flydigi
