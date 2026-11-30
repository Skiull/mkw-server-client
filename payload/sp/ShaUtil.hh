#pragma once

#include <Common.hh>

#include <array>
#include <optional>
#include <string_view>

using Sha1 = std::array<u8, 0x14>;

constexpr char hexDigit(u8 nibble) {
    return nibble < 10 ? static_cast<char>('0' + nibble) : static_cast<char>('a' + (nibble - 10));
}

constexpr std::array<char, 40 + 1> sha1ToHex(const Sha1 &sha1) {
    std::array<char, 40 + 1> out{};
    for (u32 i = 0; i < sha1.size(); i++) {
        out[i * 2] = hexDigit(sha1[i] >> 4);
        out[i * 2 + 1] = hexDigit(sha1[i] & 0xf);
    }
    out[40] = '\0';
    return out;
}

constexpr std::optional<u8> hexNibble(char c) {
    if (c >= '0' && c <= '9') {
        return static_cast<u8>(c - '0');
    }
    if (c >= 'a' && c <= 'f') {
        return static_cast<u8>(c - 'a' + 10);
    }
    if (c >= 'A' && c <= 'F') {
        return static_cast<u8>(c - 'A' + 10);
    }
    return std::nullopt;
}

constexpr std::optional<Sha1> sha1FromHex(std::string_view sv) {
    if (sv.size() != 40) {
        return std::nullopt;
    }
    Sha1 out{};
    for (u32 i = 0; i < out.size(); i++) {
        auto hi = hexNibble(sv[i * 2]);
        auto lo = hexNibble(sv[i * 2 + 1]);
        if (!hi || !lo) {
            return std::nullopt;
        }
        out[i] = static_cast<u8>((*hi << 4) | *lo);
    }
    return out;
}