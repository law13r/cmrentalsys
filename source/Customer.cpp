#include "Customer.h"
#include "DataFormatException.h"
#include "Equipment.h" // splitString
#include "Parsing.h"
#include "PasswordHasher.h"
#include "Validation.h"
#include <sstream>

Customer::Customer(int customerId, const std::string& userLogin, const std::string& hash,
                   const std::string& userName, const std::string& phoneNumber, bool adminFlag)
    : id(customerId), login(userLogin), passwordHash(hash),
      fullName(userName), phone(phoneNumber), admin(adminFlag) {
    if (id <= 0) throw ValidationException("ID клиента должен быть положительным");
    requireNotEmpty(login, "логин");
    requireNotEmpty(passwordHash, "пароль");
    requireNotEmpty(fullName, "ФИО");
    requireNotEmpty(phone, "телефон");
}

void Customer::setPhone(const std::string& newPhone) {
    requireNotEmpty(newPhone, "телефон");
    phone = newPhone;
}

void Customer::setFullName(const std::string& newName) {
    requireNotEmpty(newName, "ФИО");
    fullName = newName;
}

void Customer::validatePassword(std::string_view password) {
    if (password.size() < 4)
        throw ValidationException("Пароль должен быть не короче 4 символов");
}

void Customer::changePassword(const std::string& newPassword) {
    validatePassword(newPassword);
    passwordHash = PasswordHasher::hash(newPassword);
}

bool Customer::checkPassword(std::string_view password) const {
    return PasswordHasher::verify(password, passwordHash);
}

bool Customer::passwordNeedsUpgrade() const {
    return PasswordHasher::needsUpgrade(passwordHash);
}

void Customer::upgradePasswordHash(std::string_view password) {
    passwordHash = PasswordHasher::hash(password);
}

std::string Customer::serialize() const {
    std::ostringstream os;
    os << id << '|' << login << '|' << passwordHash << '|'
       << fullName << '|' << phone << '|' << (admin ? 1 : 0);
    return os.str();
}

Customer Customer::deserialize(const std::string& line) {
    const auto f = splitString(line, '|');
    if (f.size() < 6)
        throw DataFormatException("Недостаточно полей в записи о клиенте");
    return Customer(parseInt(f[0], "ID"), f[1], f[2], f[3], f[4], parseBool(f[5], "администратор"));
}
