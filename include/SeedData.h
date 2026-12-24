#pragma once
#include <filesystem>

// Стартовые данные для демонстрации. Записываются только в «чистую» базу:
// технику — если файл техники пуст или отсутствует и заказов ещё нет;
// пользователей — если файла нет или в нём только администратор.
namespace SeedData {

// Вызывается до загрузки репозиториев. FileException при ошибках ввода-вывода.
void install(const std::filesystem::path& equipmentPath, const std::filesystem::path& customersPath, const std::filesystem::path& ordersPath);

} // namespace SeedData
