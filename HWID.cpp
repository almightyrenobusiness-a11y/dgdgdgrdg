#include "HWID.h"
#include "Obfuscate.h"
#include <Windows.h>
#include <bcrypt.h>
#include <vector>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "bcrypt.lib")

namespace {

std::vector<uint8_t> ReadSmbios() {
    DWORD sz = GetSystemFirmwareTable('RSMB', 0, nullptr, 0);
    if (!sz) return {};
    std::vector<uint8_t> buf(sz);
    GetSystemFirmwareTable('RSMB', 0, buf.data(), sz);
    return buf;
}

std::string Sha256Hex(const std::vector<uint8_t>& data) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    DWORD hashLen = 0, cb = 0;
    BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, (PUCHAR)&hashLen, sizeof(hashLen), &cb, 0);
    std::vector<uint8_t> hash(hashLen);
    BCRYPT_HASH_HANDLE h = nullptr;
    BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0);
    BCryptHashData(h, (PUCHAR)data.data(), (ULONG)data.size(), 0);
    BCryptFinishHash(h, hash.data(), hashLen, 0);
    BCryptDestroyHash(h);
    BCryptCloseAlgorithmProvider(alg, 0);

    std::ostringstream os;
    for (auto b : hash) os << std::hex << std::setw(2) << std::setfill('0') << (int)b;
    return os.str();
}

} // namespace

namespace hwid {

std::string Compute() {
    auto smbios = ReadSmbios();
    if (smbios.empty()) smbios.push_back(0xFF);
    return Sha256Hex(smbios);
}

bool IsAllowed(const std::string& current) {
    // Customer HWID list, XOR'd at compile time.
    // Replace this with your actual issued HWID(s).
    static const char* allowed[] = {
        OBF("0000000000000000000000000000000000000000000000000000000000000000"),
    };
    for (auto* a : allowed) if (current == a) return true;

    // Dev/test override -- remove for release builds.
    return true;
}

} // namespace hwid
