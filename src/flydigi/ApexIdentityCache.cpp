#include "flydigi/ApexIdentityCache.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <utility>

namespace asb::flydigi {
namespace {

constexpr std::string_view kMagic = "ASB_IDENTITY_CACHE_V1";
constexpr std::size_t kExpectedReplySize = 32;

std::string wideToBytes(const std::wstring& value) {
    std::string result;
    result.reserve(value.size() * 2);
    for (const wchar_t ch : value) {
        result.push_back(static_cast<char>((ch >> 8) & 0xFFU));
        result.push_back(static_cast<char>(ch & 0xFFU));
    }
    return result;
}

std::string hexEncode(std::span<const std::uint8_t> bytes) {
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (const std::uint8_t byte : bytes) {
        out << std::setw(2) << static_cast<unsigned int>(byte);
    }
    return out.str();
}

std::vector<std::uint8_t> hexDecode(const std::string& text) {
    std::vector<std::uint8_t> bytes;
    if (text.size() % 2 != 0) return bytes;
    bytes.reserve(text.size() / 2);
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i < text.size(); i += 2) {
        const int high = nibble(text[i]);
        const int low = nibble(text[i + 1]);
        if (high < 0 || low < 0) return {};
        bytes.push_back(static_cast<std::uint8_t>((high << 4) | low));
    }
    return bytes;
}

// Fingerprint fields that identify the physical receiver/interface. The HID
// path is intentionally excluded: it changes when the receiver re-enumerates,
// which is exactly when the cache must still match.
std::string fingerprint(const HidDeviceInfo& info) {
    std::ostringstream out;
    out << std::hex << std::setfill('0')
        << std::setw(4) << info.vendorId << ':'
        << std::setw(4) << info.productId << ':'
        << std::setw(4) << info.usagePage << ':'
        << wideToBytes(info.interfaceNumber) << ':'
        << wideToBytes(info.product) << ':'
        << wideToBytes(info.serial);
    return out.str();
}

std::string hexEncodeString(const std::string& value) {
    std::vector<std::uint8_t> bytes(value.begin(), value.end());
    return hexEncode(bytes);
}

} // namespace

ApexIdentityCache::ApexIdentityCache(std::filesystem::path path)
    : path_(std::move(path)) {}

std::filesystem::path ApexIdentityCache::defaultPath() {
    // Allows tests and advanced users to relocate/disable the cache. An empty
    // value falls through to the standard per-user location.
    if (const char* overridePath = std::getenv("ASB_IDENTITY_CACHE_PATH")) {
        if (*overridePath != '\0') {
            return std::filesystem::path(overridePath);
        }
    }
#if defined(_WIN32)
    if (const char* localAppData = std::getenv("LOCALAPPDATA")) {
        return std::filesystem::path(localAppData) / "ApexSenseBridge" /
               "apex-identity-cache.txt";
    }
#endif
    if (const char* temp = std::getenv("TMPDIR")) {
        return std::filesystem::path(temp) / "apex-identity-cache.txt";
    }
    return std::filesystem::temp_directory_path() / "apex-identity-cache.txt";
}

void ApexIdentityCache::setFreshnessWindow(std::chrono::milliseconds window) noexcept {
    window_ = window;
}

bool ApexIdentityCache::store(const HidDeviceInfo& info,
                              std::span<const std::uint8_t> reply,
                              std::string& error) noexcept {
    if (reply.size() != kExpectedReplySize) {
        error = "Refusing to cache an identity reply of unexpected size";
        return false;
    }

    try {
        const auto parent = path_.parent_path();
        if (!parent.empty()) {
            std::error_code ec;
            std::filesystem::create_directories(parent, ec);
            if (ec) {
                error = "Could not create identity cache directory: " + ec.message();
                return false;
            }
        }

        const auto now = std::chrono::system_clock::now();
        const auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                                   now.time_since_epoch())
                                   .count();
        const std::string fp = fingerprint(info);

        std::ostringstream out;
        out << kMagic << '\n'
            << std::dec << timestamp << '\n'
            << hexEncodeString(fp) << '\n'
            << hexEncode(reply) << '\n';
        const std::string content = out.str();

        // Atomic replace via a sibling temp file so a concurrent reader never
        // observes a partially written cache.
        const std::filesystem::path tempPath = path_.string() + ".tmp";
        {
            std::ofstream file(tempPath, std::ios::binary | std::ios::trunc);
            if (!file) {
                error = "Could not open identity cache temp file for writing";
                return false;
            }
            file.write(content.data(), static_cast<std::streamsize>(content.size()));
            file.flush();
            if (!file) {
                error = "Could not write identity cache temp file";
                return false;
            }
        }
        std::error_code ec;
        std::filesystem::rename(tempPath, path_, ec);
        if (ec) {
            std::error_code removeEc;
            std::filesystem::remove(path_, removeEc);
            std::filesystem::rename(tempPath, path_, ec);
            if (ec) {
                error = "Could not finalize identity cache file: " + ec.message();
                return false;
            }
        }
        error.clear();
        return true;
    } catch (const std::exception& ex) {
        error = std::string("Identity cache write failed: ") + ex.what();
        return false;
    } catch (...) {
        error = "Identity cache write failed";
        return false;
    }
}

std::optional<std::vector<std::uint8_t>> ApexIdentityCache::load(
    const HidDeviceInfo& info, std::string& error) const noexcept {
    error.clear();
    try {
        std::ifstream file(path_, std::ios::binary);
        if (!file) return std::nullopt;

        std::string magic;
        std::string timestampText;
        std::string fpText;
        std::string replyText;
        if (!std::getline(file, magic) || magic != kMagic ||
            !std::getline(file, timestampText) ||
            !std::getline(file, fpText) ||
            !std::getline(file, replyText)) {
            return std::nullopt;
        }

        long long timestamp = 0;
        try {
            std::size_t consumed = 0;
            timestamp = std::stoll(timestampText, &consumed);
            if (consumed != timestampText.size()) return std::nullopt;
        } catch (...) {
            return std::nullopt;
        }

        const auto expectedFp = hexEncodeString(fingerprint(info));
        if (fpText != expectedFp) return std::nullopt;

        const auto now = std::chrono::system_clock::now();
        const auto age = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch() -
            std::chrono::milliseconds(timestamp));
        if (age.count() < 0 || age > window_) return std::nullopt;

        auto reply = hexDecode(replyText);
        if (reply.size() != kExpectedReplySize) return std::nullopt;

        return reply;
    } catch (const std::exception& ex) {
        error = std::string("Identity cache read failed: ") + ex.what();
        return std::nullopt;
    } catch (...) {
        error = "Identity cache read failed";
        return std::nullopt;
    }
}

} // namespace asb::flydigi
