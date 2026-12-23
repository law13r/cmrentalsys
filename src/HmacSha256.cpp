#include "HmacSha256.h"
#include <algorithm>
#include <array>

HmacSha256::HmacSha256(std::span<const std::byte> key) {
    std::array<std::byte, Sha256::BlockSize> block{}; // ключ, дополненный нулями до размера блока
    if (key.size() > block.size()) {
        const Sha256::Digest hashed = Sha256::hash(key); // длинный ключ сначала хешируется
        std::ranges::copy(hashed, block.begin());
    } else {
        std::ranges::copy(key, block.begin());
    }

    std::array<std::byte, Sha256::BlockSize> ipad{};
    std::array<std::byte, Sha256::BlockSize> opad{};
    for (std::size_t i = 0; i < block.size(); ++i) {
        ipad[i] = block[i] ^ std::byte{0x36};
        opad[i] = block[i] ^ std::byte{0x5c};
    }
    innerState.update(ipad);
    outerState.update(opad);
}

Sha256::Digest HmacSha256::compute(std::span<const std::byte> message) const {
    Sha256 inner = innerState;
    inner.update(message);
    const Sha256::Digest innerDigest = inner.finish();

    Sha256 outer = outerState;
    outer.update(innerDigest);
    return outer.finish();
}
