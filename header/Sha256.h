#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

// SHA-256 (FIPS 180-4). Потоковый интерфейс; объект можно копировать, сохраняя промежуточное состояние
// (на этом построен быстрый HMAC).
class Sha256 {
public:
    static constexpr std::size_t DigestSize = 32;
    static constexpr std::size_t BlockSize = 64;
    using Digest = std::array<std::uint8_t, DigestSize>;

private:
    std::array<std::uint32_t, 8> state;
    std::array<std::uint8_t, BlockSize> buffer{};
    std::size_t bufferLength = 0;
    std::uint64_t totalBytes = 0;

    void compress(const std::uint8_t* block);

public:
    Sha256();

    void update(std::span<const std::uint8_t> data);
    void update(std::string_view text);
    Digest finish(); // после вызова объект больше использовать нельзя

    static Digest hash(std::span<const std::uint8_t> data);
};
