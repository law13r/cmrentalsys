#include "Sha256.h"
#include <algorithm>

namespace {

constexpr std::array<std::uint32_t, 64> K = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

constexpr std::uint32_t rotr(std::uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

// i-е слово блока: 4 байта в порядке от старшего к младшему
std::uint32_t wordAt(const std::byte* block, std::size_t i) {
    return (std::to_integer<std::uint32_t>(block[i * 4]) << 24) | (std::to_integer<std::uint32_t>(block[i * 4 + 1]) << 16) |
           (std::to_integer<std::uint32_t>(block[i * 4 + 2]) << 8) | std::to_integer<std::uint32_t>(block[i * 4 + 3]);
}

} // namespace

void Sha256::compress(const std::byte* block) {
    std::array<std::uint32_t, 64> w{};
    for (std::size_t i = 0; i < 16; ++i)
        w[i] = wordAt(block, i);
    for (std::size_t i = 16; i < 64; ++i) {
        const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    std::uint32_t a = state[0];
    std::uint32_t b = state[1];
    std::uint32_t c = state[2];
    std::uint32_t d = state[3];
    std::uint32_t e = state[4];
    std::uint32_t f = state[5];
    std::uint32_t g = state[6];
    std::uint32_t h = state[7];
    for (std::size_t i = 0; i < 64; ++i) {
        const std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        const std::uint32_t ch = (e & f) ^ (~e & g);
        const std::uint32_t t1 = h + s1 + ch + K[i] + w[i];
        const std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const std::uint32_t t2 = s0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

void Sha256::update(std::span<const std::byte> data) {
    totalBytes += data.size();
    std::size_t pos = 0;

    if (bufferLength > 0) { // дополняем незавершённый блок
        const std::size_t take = std::min(BlockSize - bufferLength, data.size());
        std::copy_n(data.begin(), take, buffer.begin() + static_cast<std::ptrdiff_t>(bufferLength));
        bufferLength += take;
        pos = take;
        if (bufferLength < BlockSize) return;
        compress(buffer.data());
        bufferLength = 0;
    }
    while (data.size() - pos >= BlockSize) {
        compress(data.data() + pos);
        pos += BlockSize;
    }
    std::copy(data.begin() + static_cast<std::ptrdiff_t>(pos), data.end(), buffer.begin());
    bufferLength = data.size() - pos;
}

void Sha256::update(std::string_view text) {
    update(std::as_bytes(std::span(text.data(), text.size())));
}

Sha256::Digest Sha256::finish() {
    const std::uint64_t bitLength = totalBytes * 8;

    buffer[bufferLength++] = std::byte{0x80};
    if (bufferLength > BlockSize - 8) { // длина не помещается в этот блок
        std::fill(buffer.begin() + static_cast<std::ptrdiff_t>(bufferLength), buffer.end(), std::byte{0});
        compress(buffer.data());
        bufferLength = 0;
    }
    std::fill(buffer.begin() + static_cast<std::ptrdiff_t>(bufferLength), buffer.end() - 8, std::byte{0});
    for (std::size_t i = 0; i < 8; ++i)
        buffer[BlockSize - 1 - i] = static_cast<std::byte>(bitLength >> (8 * i));
    compress(buffer.data());

    Digest out{};
    for (std::size_t i = 0; i < 8; ++i)
        for (std::size_t j = 0; j < 4; ++j)
            out[i * 4 + j] = static_cast<std::byte>(state[i] >> (24 - 8 * j));
    return out;
}

Sha256::Digest Sha256::hash(std::span<const std::byte> data) {
    Sha256 h;
    h.update(data);
    return h.finish();
}
