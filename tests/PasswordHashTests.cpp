// Автотесты хеширования паролей. Эталонные значения получены из Python hashlib / hmac
// и опубликованных тестовых векторов (RFC 6070-style для SHA-256, RFC 4231).
//
// Сборка и запуск (из корня проекта, одной строкой):
//   g++ -std=c++23 -O2 -Iheader tests/PasswordHashTests.cpp source/Sha256.cpp source/HmacSha256.cpp source/Pbkdf2.cpp source/PasswordHasher.cpp -o password_tests && ./password_tests
#include "HmacSha256.h"
#include "PasswordHasher.h"
#include "Pbkdf2.h"
#include "Sha256.h"
#include <format>
#include <iostream>
#include <functional>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

// Счётчик провалов хранится в статической переменной функции, а не в глобальной
int& failureCount() {
    static int count = 0;
    return count;
}

void check(bool condition, std::source_location where = std::source_location::current()) {
    if (!condition) {
        std::cout << std::format("ПРОВАЛ: проверка в строке {}\n", where.line());
        ++failureCount();
    }
}

std::span<const std::byte> bytes(std::string_view s) {
    return std::as_bytes(std::span(s.data(), s.size()));
}

std::string hex(std::span<const std::byte> b) {
    static constexpr std::string_view digits = "0123456789abcdef";
    std::string s;
    for (const std::byte v : b) {
        const auto value = std::to_integer<unsigned>(v);
        s.push_back(digits[value >> 4]);
        s.push_back(digits[value & 0x0f]);
    }
    return s;
}

void testSha256() {
    check(hex(Sha256::hash(bytes(""))) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    check(hex(Sha256::hash(bytes("abc"))) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    // потоковая подача кусками должна давать тот же результат, что и разовая; 1 000 000 символов 'a'
    Sha256 s;
    const std::string chunk(1000, 'a');
    for (int i = 0; i < 1000; ++i) s.update(chunk);
    check(hex(s.finish()) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

    // границы паддинга: 55 и 56 байт (длина не/помещается в последний блок)
    check(hex(Sha256::hash(bytes(std::string(55, 'a')))) == "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318");
    check(hex(Sha256::hash(bytes(std::string(56, 'a')))) == "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a");
}

void testHmac() {
    // RFC 4231, тест 2
    check(hex(HmacSha256(bytes("Jefe")).compute(bytes("what do ya want for nothing?"))) ==
          "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    // RFC 4231, тест 6: ключ длиннее блока
    check(hex(HmacSha256(bytes(std::string(131, static_cast<char>(0xaa))))
                  .compute(bytes("Test Using Larger Than Block-Size Key - Hash Key First"))) ==
          "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54");
}

void testPbkdf2() {
    const auto d = [](const char* p, const char* s, unsigned it, std::size_t len) {
        return hex(Pbkdf2::deriveSha256(bytes(p), bytes(s), it, len));
    };
    check(d("password", "salt", 1, 32) == "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");
    check(d("password", "salt", 2, 32) == "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43");
    check(d("password", "salt", 4096, 32) == "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a");
    // ключ длиннее одного блока SHA-256 (40 байт)
    check(d("passwordPASSWORDpassword", "saltSALTsaltSALTsaltSALTsaltSALTsalt", 4096, 40) ==
          "348c89dbcbd32b2f32d814b8116e84cf2b17347ebc1800181c4e2a1fb8dd53e1c635518c7dac47e9");

    bool threw = false;
    try { Pbkdf2::deriveSha256(bytes("p"), bytes("s"), 0, 32); } catch (const std::invalid_argument&) { threw = true; }
    check(threw);
}

void testPasswordHasher() {
    constexpr std::uint32_t fast = 1000; // для скорости тестов

    const std::string h1 = PasswordHasher::hash("секрет-123", fast);
    const std::string h2 = PasswordHasher::hash("секрет-123", fast);
    check(h1.starts_with("pbkdf2-sha256$1000$"));
    check(!h1.contains('|'));        // не ломает формат файла данных
    check(h1 != h2);                                  // соль каждый раз новая
    check(!h1.contains("секрет"));

    check(PasswordHasher::verify("секрет-123", h1));
    check(PasswordHasher::verify("секрет-123", h2));
    check(!PasswordHasher::verify("секрет-124", h1));
    check(!PasswordHasher::verify("", h1));
    check(PasswordHasher::verify(std::string(500, 'x'), PasswordHasher::hash(std::string(500, 'x'), fast))); // длинный пароль

    // подмена любого байта хеша ломает проверку
    std::string tampered = h1;
    tampered.back() = tampered.back() == '0' ? '1' : '0';
    check(!PasswordHasher::verify("секрет-123", tampered));

    // повреждённые записи: просто «не подходит», без исключений
    for (const char* bad : {"", "garbage", "pbkdf2-sha256", "pbkdf2-sha256$1000$aabb", "pbkdf2-sha256$0$aabb$00",
                            "pbkdf2-sha256$1000$zz$00", "pbkdf2-sha256$99999999999$aabbccdd$00",
                            "pbkdf2-sha256$1000$aabbccdd$00$extra"})
        check(!PasswordHasher::verify("x", bad));

    // устаревший формат (std::hash): проверяется, но требует обновления
    const std::string legacy = std::to_string(std::hash<std::string_view>{}("old-pass"));
    check(PasswordHasher::verify("old-pass", legacy));
    check(!PasswordHasher::verify("other", legacy));
    check(PasswordHasher::needsUpgrade(legacy));

    check(PasswordHasher::needsUpgrade(h1));                                                // 1000 < текущего числа итераций
    check(!PasswordHasher::needsUpgrade("pbkdf2-sha256$600000$aabbccdd$" + std::string(64, '0')));
}

} // namespace

int main() {
    testSha256();
    testHmac();
    testPbkdf2();
    testPasswordHasher();
    if (failureCount() == 0) std::cout << "Все тесты пройдены\n";
    else std::cout << std::format("Провалено проверок: {}\n", failureCount());
    return failureCount() == 0 ? 0 : 1;
}
