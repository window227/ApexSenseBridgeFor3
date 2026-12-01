#ifdef NDEBUG
#undef NDEBUG
#endif

#include "flydigi/ApexIdentityCache.h"
#include "flydigi/Apex4Protocol.h"
#include "flydigi/Apex5Identity.h"

#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <span>
#include <string>
#include <thread>
#include <vector>

namespace {

using namespace asb;
using namespace asb::flydigi;

std::filesystem::path uniqueCachePath(const std::string& tag) {
    const auto base = std::filesystem::temp_directory_path() / "asb_identity_cache_tests";
    std::filesystem::create_directories(base);
    static unsigned counter = 0;
    return base / ("cache_" + tag + "_" + std::to_string(counter++) + ".txt");
}

HidDeviceInfo apex3Info() {
    HidDeviceInfo info{};
    info.vendorId = kApex4VendorId;
    info.productId = kApex4ProductId;
    info.usagePage = kApex4VendorUsagePage;
    info.interfaceNumber = L"MI_02";
    info.product = L"Flydigi 2.4G Android";
    info.serial = L"APEX3-SERIAL";
    info.inputReportLength = 32;
    info.outputReportLength = 12;
    return info;
}

// A valid 32-byte V1 identity reply for APEX 3 (DeviceType 24).
std::array<std::uint8_t, 32> apex3Reply(std::uint8_t deviceType = 24) {
    std::array<std::uint8_t, 32> reply{};
    reply[3] = deviceType;
    reply[9] = 0x63;
    reply[10] = 0x64;
    reply[13] = 1; // connection mode: wireless
    reply[15] = kApex4CmdGetInfo;
    return reply;
}

void testStoreLoadRoundTrip() {
    const auto path = uniqueCachePath("roundtrip");
    std::error_code ec;
    std::filesystem::remove(path, ec);

    ApexIdentityCache cache(path);
    const auto info = apex3Info();
    const auto reply = apex3Reply(24);
    std::string error;
    assert(cache.store(info, reply, error));
    assert(error.empty());
    assert(std::filesystem::exists(path));

    const auto loaded = cache.load(info, error);
    assert(loaded.has_value());
    assert(loaded->size() == reply.size());
    assert(std::equal(loaded->begin(), loaded->end(), reply.begin()));

    const auto parsed = Apex5Identity::parseApex4Reply(*loaded);
    assert(parsed.has_value());
    assert(parsed->isApex4());
    assert(parsed->isApex3());
    assert(parsed->supportsAdaptiveTriggers());
    assert(parsed->firmwareVersion() == 0x6463);
}

void testFingerprintMismatchRejected() {
    const auto path = uniqueCachePath("mismatch");
    std::error_code ec;
    std::filesystem::remove(path, ec);

    ApexIdentityCache cache(path);
    std::string error;
    assert(cache.store(apex3Info(), apex3Reply(24), error));

    auto other = apex3Info();
    other.serial = L"DIFFERENT-SERIAL";
    assert(!cache.load(other, error).has_value());

    auto wired = apex3Info();
    wired.product = L"Flydigi APEX3";
    assert(!cache.load(wired, error).has_value());
}

void testExpiredRejected() {
    const auto path = uniqueCachePath("expired");
    std::error_code ec;
    std::filesystem::remove(path, ec);

    ApexIdentityCache cache(path);
    cache.setFreshnessWindow(std::chrono::milliseconds(1));
    std::string error;
    assert(cache.store(apex3Info(), apex3Reply(24), error));
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    assert(!cache.load(apex3Info(), error).has_value());
}

void testCorruptFileIsMiss() {
    const auto path = uniqueCachePath("corrupt");
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << "GARBAGE\nnot-a-cache\n";
    }
    ApexIdentityCache cache(path);
    std::string error;
    assert(!cache.load(apex3Info(), error).has_value());
}

void testWrongSizeRejected() {
    const auto path = uniqueCachePath("wrongsize");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    ApexIdentityCache cache(path);
    std::string error;
    std::vector<std::uint8_t> tooShort(12, 0);
    assert(!cache.store(apex3Info(), tooShort, error));
    assert(!error.empty());
}

void testNoCacheFileIsMiss() {
    const auto path = uniqueCachePath("missing");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    ApexIdentityCache cache(path);
    std::string error;
    assert(!cache.load(apex3Info(), error).has_value());
    assert(error.empty());
}

} // namespace

int main() {
    testStoreLoadRoundTrip();
    testFingerprintMismatchRejected();
    testExpiredRejected();
    testCorruptFileIsMiss();
    testWrongSizeRejected();
    testNoCacheFileIsMiss();
    std::cout << "Identity cache tests passed\n";
    return 0;
}
