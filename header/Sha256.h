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
    using Digest = std::array<std::byte, DigestSize>;

private:
    std::array<std::uint32_t, 8> state{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                       0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::array<std::byte, BlockSize> buffer{};
    std::size_t bufferLength = 0;
    std::uint64_t totalBytes = 0;

    void compress(const std::byte* block);

public:
    void update(std::span<const std::byte> data);
    void update(std::string_view text);
    Digest finish(); // после вызова объект больше использовать нельзя

    static Digest hash(std::span<const std::byte> data);
};
