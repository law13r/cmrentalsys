#include "SeedData.h"
#include "FileStorage.h"
#include <vector>

namespace {

// тип|ID|название|тариф|свободна|характеристики
const std::vector<std::string> Equipment = {
    R"(Excavator|1|Komatsu PC200|320|1|1.2)",
    R"(Excavator|2|Hitachi ZX330|420|1|1.6)",
    R"(Crane|3|Ивановец КС-45717|380|1|25|31)",
    R"(Crane|4|Liebherr LTM 1050|690|1|50|38)",
    R"(Bulldozer|5|Komatsu D65|350|1|3.4|220)",
    R"(Bulldozer|6|CAT D6|340|1|3.3|215)",
    R"(ConcreteMixer|7|СБР-500|40|1|0.5)",
    R"(ConcreteMixer|8|КамАЗ АБС-7|260|1|7)",
    R"(Loader|9|АМКОДОР 333В|210|1|3.3)",
    R"(Loader|10|SDLG LG956|240|1|5)",
    R"(DumpTruck|11|МАЗ-6501|230|1|20|13)",
    R"(DumpTruck|12|КамАЗ-6520|240|1|20|16)",
    R"(Grader|13|ГС-14.02|270|1|3.7|150)",
    R"(Grader|14|CAT 140|360|1|3.7|190)",
    R"(Roller|15|BOMAG BW 213|220|1|12.5|2.1)",
    R"(Roller|16|HAMM HD 90|190|1|9|1.7)",
    R"(TowerCrane|17|КБ-408|520|1|10|47)",
    R"(TowerCrane|18|Potain MDT 219|780|1|10|60)",
    R"(ConcretePump|19|Putzmeister M36|560|1|36|160)",
    R"(ConcretePump|20|SANY SY5418|620|1|47|170)",
};

// ID|логин|хеш пароля|ФИО|телефон|администратор
// пароли: admin — admin, остальные — логин и «123» (например ivanov123)
const std::vector<std::string> Customers = {
    R"(1|admin|pbkdf2-sha256$600000$27a6676f96c139d5817638686626e314$c42240b517b5b3b9a6fb1273251b3e7a60d4e60c92d5678a7d30f4b0ed470a70|Администратор|-|1)",
    R"(2|ivanov|pbkdf2-sha256$600000$bf8ca4b10031e5b84b9a839c117c6b3e$9df18296819d0f73598bb5d6ece462eeb7503d0be075d9234b7b2de67459533f|Иванов Иван Сергеевич|+375290000001|0)",
    R"(3|petrova|pbkdf2-sha256$600000$00b69068259223089cc47ad5d18b3887$615a51f6940ca9fac63183834059e45bdbffa24b03d969dc02f71746f5c526a5|Петрова Анна Викторовна|+375290000002|0)",
    R"(4|sidorov|pbkdf2-sha256$600000$aec9010abdb65e6d6c95e67cb0f4da34$c453ae43d7813c63b66d4e6d682d2d41f64d40cec6fc4ceb67cb087929f1e618|Сидоров Павел Андреевич|+375290000003|0)",
    R"(5|kozlova|pbkdf2-sha256$600000$177ce330cb92aad301993137456670b6$f9946607535a67e3a579c1cd989ba6eb1a9d32ab56eb775c148b57f47b7ef421|Козлова Мария Игоревна|+375290000004|0)",
};

} // namespace

void SeedData::install(const std::filesystem::path& equipmentPath, const std::filesystem::path& customersPath,
                       const std::filesystem::path& ordersPath) {
    if (FileStorage::readLines(equipmentPath).empty() && FileStorage::readLines(ordersPath).empty())
        FileStorage::writeLines(equipmentPath, Equipment);

    const auto users = FileStorage::readLines(customersPath);
    if (users.empty() || (users.size() == 1 && users.front().starts_with("1|admin|")))
        FileStorage::writeLines(customersPath, Customers);
}
