#include "PasswordHasher.h"
#include "Pbkdf2.h"
#include "RentalException.h"
#include <algorithm>
#include <charconv>
#include <functional>
#include <random>

namespace {
std::span<const std::uint8_t> asBytes(std::string_view s) {
    return {reinterpret_cast<const std::uint8_t*>(s.data()), s.size()};
}
} // namespace

bool PasswordHasher::isLegacy(std::string_view stored) {
    return !stored.starts_with(Prefix);
}

std::vector<std::uint8_t> PasswordHasher::randomBytes(std::size_t count) {
    try {
        std::random_device source;
        std::vector<std::uint8_t> out(count);
        for (auto& b : out) b = static_cast<std::uint8_t>(source());
        return out;
    } catch (const std::exception&) {
        throw RentalException("Не удалось получить случайные данные для соли пароля");
    }
}

std::string PasswordHasher::toHex(std::span<const std::uint8_t> bytes) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string s;
    s.reserve(bytes.size() * 2);
    for (const std::uint8_t b : bytes) {
        s.push_back(digits[b >> 4]);
        s.push_back(digits[b & 0x0f]);
    }
    return s;
}

std::optional<std::vector<std::uint8_t>> PasswordHasher::fromHex(std::string_view text) {
    if (text.empty() || text.size() % 2 != 0) return std::nullopt;
    std::vector<std::uint8_t> out;
    out.reserve(text.size() / 2);
    for (std::size_t i = 0; i < text.size(); i += 2) {
        unsigned value = 0;
        const auto [ptr, ec] = std::from_chars(text.data() + i, text.data() + i + 2, value, 16);
        if (ec != std::errc{} || ptr != text.data() + i + 2) return std::nullopt;
        out.push_back(static_cast<std::uint8_t>(value));
    }
    return out;
}

// Время сравнения не зависит от того, в каком байте различие
bool PasswordHasher::constantTimeEquals(std::span<const std::uint8_t> a, std::span<const std::uint8_t> b) {
    if (a.size() != b.size()) return false;
    std::uint8_t diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i) diff |= static_cast<std::uint8_t>(a[i] ^ b[i]);
    return diff == 0;
}

std::optional<PasswordHasher::Parsed> PasswordHasher::parse(std::string_view stored) {
    // pbkdf2-sha256 $ итерации $ соль $ хеш
    std::string_view parts[4];
    std::size_t count = 0;
    while (count < 4) {
        const std::size_t pos = stored.find('$');
        if (pos == std::string_view::npos) {
            parts[count++] = stored;
            stored = {};
            break;
        }
        parts[count++] = stored.substr(0, pos);
        stored.remove_prefix(pos + 1);
    }
    if (count != 4 || !stored.empty() || parts[0] != Prefix) return std::nullopt;

    Parsed p{};
    const auto [ptr, ec] = std::from_chars(parts[1].data(), parts[1].data() + parts[1].size(), p.iterations);
    if (ec != std::errc{} || ptr != parts[1].data() + parts[1].size() ||
        p.iterations == 0 || p.iterations > MaxIterations)
        return std::nullopt;

    auto salt = fromHex(parts[2]);
    auto hash = fromHex(parts[3]);
    if (!salt || !hash || hash->size() != HashSize) return std::nullopt;
    p.salt = std::move(*salt);
    p.hash = std::move(*hash);
    return p;
}

std::string PasswordHasher::hash(std::string_view password, std::uint32_t iterations) {
    const std::vector<std::uint8_t> salt = randomBytes(SaltSize);
    const std::vector<std::uint8_t> derived = Pbkdf2::deriveSha256(asBytes(password), salt, iterations, HashSize);
    return std::string(Prefix) + '$' + std::to_string(iterations) + '$' + toHex(salt) + '$' + toHex(derived);
}

bool PasswordHasher::verify(std::string_view password, std::string_view stored) {
    if (isLegacy(stored)) {
        // Прежний формат: десятичное число от std::hash. Только для миграции при входе.
        return stored == std::to_string(std::hash<std::string_view>{}(password));
    }
    const auto parsed = parse(stored);
    if (!parsed) return false;
    const std::vector<std::uint8_t> derived =
        Pbkdf2::deriveSha256(asBytes(password), parsed->salt, parsed->iterations, parsed->hash.size());
    return constantTimeEquals(derived, parsed->hash);
}

bool PasswordHasher::needsUpgrade(std::string_view stored) {
    if (isLegacy(stored)) return true;
    const auto parsed = parse(stored);
    return parsed && parsed->iterations < DefaultIterations;
}
