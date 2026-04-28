#pragma once
#include <string>

namespace hwid {
    // Returns SHA-256 of (SMBIOS UUID || disk0 serial), 64-char lowercase hex.
    std::string Compute();

    // Hardcode allowed HWIDs at build time (per-customer issued).
    bool IsAllowed(const std::string& current);
}
