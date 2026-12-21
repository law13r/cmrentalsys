#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Хеширование и проверка паролей: PBKDF2-HMAC-SHA256 со случайной солью.
//
// Формат хранимой строки (без '|', чтобы не конфликтовать с разделителем файла данных):
//     pbkdf2-sha256$<итерации>$<соль, hex>$<хеш, hex>
// Число итераций хранится в самой строке, поэтому его можно увеличить в будущем:
// старые записи продолжат проверяться, а needsUpgrade() подскажет, что их пора перехешировать.
//
// Строки без такого префикса считаются устаревшими хешами (std::hash из прежней версии программы).
// Они только проверяются — для миграции при первом входе; новые устаревшие хеши не создаются.
class PasswordHasher {
public:
    static constexpr std::uint32_t DefaultIterations = 600'000; // рекомендация OWASP для PBKDF2-HMAC-SHA256

private:
    static constexpr std::string_view Prefix = "pbkdf2-sha256";
    static constexpr std::size_t SaltSize = 16;
    static constexpr std::size_t HashSize = 32;
    static constexpr std::uint32_t MaxIterations = 10'000'000; // защита от «взрывных» значений в испорченном файле

    struct Parsed {
        std::uint32_t iterations;
        std::vector<std::uint8_t> salt;
        std::vector<std::uint8_t> hash;
    };

    static std::optional<Parsed> parse(std::string_view stored);
    static std::vector<std::uint8_t> randomBytes(std::size_t count); // RentalException, если источник недоступен
    static std::string toHex(std::span<const std::uint8_t> bytes);
    static std::optional<std::vector<std::uint8_t>> fromHex(std::string_view text);
    static bool constantTimeEquals(std::span<const std::uint8_t> a, std::span<const std::uint8_t> b);
    static bool isLegacy(std::string_view stored);

public:
    // Хеш с новой случайной солью. Один и тот же пароль каждый раз даёт разные строки.
    static std::string hash(std::string_view password, std::uint32_t iterations = DefaultIterations);

    // Проверяет пароль по хранимой строке (нового или устаревшего формата).
    // Некорректная строка не бросает исключений: пароль просто не подходит.
    static bool verify(std::string_view password, std::string_view stored);

    // true, если запись устаревшая или хеширована меньшим числом итераций, чем сейчас принято
    static bool needsUpgrade(std::string_view stored);
};
