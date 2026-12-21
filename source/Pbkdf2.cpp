#include "Pbkdf2.h"
#include "HmacSha256.h"
#include <algorithm>
#include <stdexcept>

std::vector<std::uint8_t> Pbkdf2::deriveSha256(std::span<const std::uint8_t> password,
                                               std::span<const std::uint8_t> salt,
                                               std::uint32_t iterations, std::size_t keyLength) {
    if (iterations == 0) throw std::invalid_argument("PBKDF2: число итераций должно быть положительным");
    if (keyLength == 0) throw std::invalid_argument("PBKDF2: длина ключа должна быть положительной");

    const HmacSha256 prf(password);
    std::vector<std::uint8_t> derived;
    derived.reserve(keyLength);

    std::vector<std::uint8_t> message(salt.begin(), salt.end());
    message.resize(salt.size() + 4);

    for (std::uint32_t blockIndex = 1; derived.size() < keyLength; ++blockIndex) {
        // U1 = PRF(пароль, соль || INT_32_BE(номер блока))
        for (std::size_t i = 0; i < 4; ++i)
            message[salt.size() + i] = static_cast<std::uint8_t>(blockIndex >> (24 - 8 * i));
        Sha256::Digest u = prf.compute(message);
        Sha256::Digest t = u;
        for (std::uint32_t round = 1; round < iterations; ++round) {
            u = prf.compute(u);
            for (std::size_t i = 0; i < t.size(); ++i) t[i] ^= u[i];
        }
        const std::size_t take = std::min(t.size(), keyLength - derived.size());
        derived.insert(derived.end(), t.begin(), t.begin() + static_cast<std::ptrdiff_t>(take));
    }
    return derived;
}
