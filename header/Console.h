#pragma once
#include "Date.h"
#include <iostream>
#include <optional>
#include <string>

// Консольный ввод-вывод. Единственный класс, который работает с потоками ввода/вывода напрямую
// (кроме предупреждений загрузчика файлов), поэтому остальные классы можно проверять с подменой потоков.
class Console {
    std::istream& input;
    std::ostream& output;
    std::ostream& errors;

    static std::optional<int> tryParseInt(const std::string& s);
    static std::optional<double> tryParseDouble(const std::string& s);

public:
    explicit Console(std::istream& in = std::cin, std::ostream& out = std::cout, std::ostream& err = std::cerr);

    std::ostream& out() { return output; }
    std::ostream& err() { return errors; }

    // Бросает InputClosedException, если поток ввода закрыт.
    // Символ '|' заменяется на '/': он служит разделителем в файлах данных.
    std::string readLine(const std::string& prompt);
    // Повторяет запрос, пока не будет введено корректное значение
    int readInt(const std::string& prompt, int minV, int maxV);
    double readDouble(const std::string& prompt, double minV);
    // Пустой ввод (Enter) возвращает defaultValue; формат даты — ГГГГ-ММ-ДД или ДД.ММ.ГГГГ
    Date readDate(const std::string& prompt, const Date& defaultValue);
};
