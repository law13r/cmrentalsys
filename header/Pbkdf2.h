#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// PBKDF2 с HMAC-SHA256 (RFC 8018): из пароля и соли получает ключ заданной длины,
// многократно повторяя HMAC, чтобы перебор паролей был дорогим.
class Pbkdf2 {
public:
    // std::invalid_argument, если iterations или keyLength равны нулю
    static std::vector<std::uint8_t> deriveSha256(std::span<const std::uint8_t> password,
                                                  std::span<const std::uint8_t> salt,
                                                  std::uint32_t iterations, std::size_t keyLength);
};
