#pragma once
#include "Sha256.h"
#include <cstdint>
#include <span>

// HMAC-SHA256 (RFC 2104). Состояния после обработки ключа считаются один раз в конструкторе,
// поэтому каждый вызов compute() стоит всего 2 сжатия SHA-256 — это важно для PBKDF2.
class HmacSha256 {
    Sha256 innerState; // уже обработал key XOR ipad
    Sha256 outerState; // уже обработал key XOR opad

public:
    explicit HmacSha256(std::span<const std::uint8_t> key);

    Sha256::Digest compute(std::span<const std::uint8_t> message) const;
};
