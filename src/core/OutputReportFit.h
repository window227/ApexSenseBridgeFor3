#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

namespace asb {

// Flydigi protocol reports are fixed-size arrays whose unused tail is zero
// padding (the Apex 3/4 force-trigger report is 15 bytes but only the first 11
// carry data). A narrow HID interface - the APEX 3 2.4 GHz receiver exposes a
// 12-byte vendor output report - can still deliver the payload as long as the
// dropped bytes carry no information, so trim them instead of failing.
//
// Returns the report unchanged when it already fits or when a non-zero byte
// would be lost; callers must keep treating that case as an error.
[[nodiscard]] inline std::span<const std::uint8_t> fitOutputReport(
    std::span<const std::uint8_t> report, std::size_t limit) noexcept {
    if (limit == 0 || report.size() <= limit) {
        return report;
    }
    const auto tail = report.subspan(limit);
    const bool paddingOnly =
        std::all_of(tail.begin(), tail.end(), [](std::uint8_t byte) {
            return byte == 0;
        });
    return paddingOnly ? report.first(limit) : report;
}

} // namespace asb
