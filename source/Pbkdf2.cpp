#include "Pbkdf2.h"
#include "HmacSha256.h"
#include <stdexcept>

std::vector<std::byte> Pbkdf2::deriveSha256(std::span<const std::byte> password,
                                            std::span<const std::byte> salt,
                                            std::uint32_t iterations, std::size_t keyLength) {
    if (iterations == 0) throw std::invalid_argument("PBKDF2: число итераций должно быть положительным");
    if (keyLength == 0) throw std::invalid_argument("PBKDF2: длина ключа должна быть положительной");

    const HmacSha256 prf(password);
    const std::size_t blockCount = (keyLength + Sha256::DigestSize - 1) / Sha256::DigestSize;
    std::vector<std::byte> derived;
    derived.reserve(blockCount * Sha256::DigestSize);

    std::vector<std::byte> message(salt.begin(), salt.end());
    message.resize(salt.size() + 4);

    for (std::size_t blockIndex = 1; blockIndex <= blockCount; ++blockIndex) {
        // U1 = PRF(пароль, соль || INT_32_BE(номер блока))
        for (std::size_t i = 0; i < 4; ++i)
            message[salt.size() + i] = static_cast<std::byte>(blockIndex >> (24 - 8 * i));
        Sha256::Digest u = prf.compute(message);
        Sha256::Digest t = u;
        for (std::uint32_t round = 1; round < iterations; ++round) {
            u = prf.compute(u);
            for (std::size_t i = 0; i < t.size(); ++i) t[i] ^= u[i];
        }
        derived.insert(derived.end(), t.begin(), t.end());
    }
    derived.resize(keyLength); // последний блок может быть использован не целиком
    return derived;
}
