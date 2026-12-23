#pragma once
#include "Clock.h"
#include "JsonLog.h"
#include <string>
#include <string_view>
#include <vector>

// Журнал действий: кто, когда и что сделал. Записи только добавляются в конец файла.
// Формат строки: дата и время|логин|действие|подробности
// Те же записи дублируются в log.json
class ActionLog {
    std::string filePath;
    const Clock& clock;
    JsonLog json; // log.json в той же папке, что и журнал

public:
    ActionLog(std::string path, const Clock& systemClock);

    // Не бросает исключений о файлах: само действие уже выполнено, поэтому сбой журнала
    // не должен выглядеть как его неудача — выводится только предупреждение в std::cerr
    void record(std::string_view actor, std::string_view action, std::string_view details = {}) const;

    // Все записи в порядке добавления; FileException, если файл не читается
    std::vector<std::string> entries() const;
};
