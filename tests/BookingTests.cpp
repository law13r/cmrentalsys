// Автотесты бронирования: даты, календарь занятости, подсказки, аренда/отмена/возврат.
// Время подменяется (FixedClock), поэтому результаты не зависят от сегодняшней даты.
//
// Сборка и запуск (из корня проекта, одной строкой):
//   g++ -std=c++23 -O2 -Iheader tests/BookingTests.cpp $(ls source/*.cpp | grep -v main.cpp) -o booking_tests && ./booking_tests
#include "AvailabilityService.h"
#include "BookingAdvisor.h"
#include "BusinessRuleException.h"
#include "Bulldozer.h"
#include "CatalogService.h"
#include "DataFormatException.h"
#include "Clock.h"
#include "Date.h"
#include "EquipmentRepository.h"
#include "Excavator.h"
#include "NotFoundException.h"
#include "OrderRepository.h"
#include "RentalService.h"
#include "ValidationException.h"
#include <cstdio>
#include <filesystem>

namespace {

int failures = 0;

#define CHECK(cond)                                                                           \
    do {                                                                                      \
        if (!(cond)) { std::printf("ПРОВАЛ: %s (строка %d)\n", #cond, __LINE__); ++failures; } \
    } while (0)

#define CHECK_THROWS(expr, ExceptionType)                                                     \
    do {                                                                                      \
        bool thrown = false;                                                                  \
        try { expr; } catch (const ExceptionType&) { thrown = true; }                         \
        if (!thrown) { std::printf("ПРОВАЛ: %s не бросило %s (строка %d)\n", #expr, #ExceptionType, __LINE__); ++failures; } \
    } while (0)

class FixedClock : public Clock {
public:
    Date current;
    explicit FixedClock(const Date& d) : current(d) {}
    Date today() const override { return current; }
};

Date D(const char* iso) { return Date::parse(iso); }

// Окружение: «сегодня» 2026-12-21 (понедельник), две техники одного типа и одна другого
struct World {
    std::filesystem::path dir;
    FixedClock clock{D("2026-12-21")};
    EquipmentRepository equipment;
    OrderRepository orders;
    AvailabilityService availability;
    BookingAdvisor advisor;
    RentalService rental;
    CatalogService catalog;

    static std::filesystem::path makeDir() {
        static int counter = 0;
        auto d = std::filesystem::temp_directory_path() / ("cmrental_booking_test_" + std::to_string(++counter));
        std::filesystem::remove_all(d);
        std::filesystem::create_directories(d);
        return d;
    }

    explicit World(std::filesystem::path d = makeDir())
        : dir(d), equipment((d / "equipment.txt").string()), orders((d / "orders.txt").string()),
          availability(orders, clock), advisor(equipment, availability, clock),
          rental(equipment, orders, availability, clock), catalog(equipment, orders) {
        equipment.add(std::make_unique<Bulldozer>(1, "Komatsu", 250.0, 3.4, 200));
        equipment.add(std::make_unique<Bulldozer>(2, "CAT D6", 240.0, 3.2, 180));
        equipment.add(std::make_unique<Excavator>(3, "Hitachi", 100.0, 1.2));
    }
    ~World() { std::filesystem::remove_all(dir); }
};

void testDate() {
    CHECK(Date::parse("2026-12-21").toString() == "2026-12-21");
    CHECK(Date::parse("21.12.2026").toString() == "2026-12-21");
    CHECK(Date::parse("2026-12-21").plusDays(11).toString() == "2027-01-01");   // переход через год
    CHECK(Date::parse("2028-02-28").plusDays(1).toString() == "2028-02-29");     // високосный год
    CHECK(Date::parse("2027-02-28").plusDays(1).toString() == "2027-03-01");
    CHECK(Date::parse("2026-12-21").daysUntil(Date::parse("2027-01-01")) == 11);
    CHECK(Date::parse("2026-12-21").isoWeekday() == 1);                          // понедельник
    CHECK(Date::parse("2026-12-27").isoWeekday() == 7);                          // воскресенье
    CHECK(Date::parse("2026-12-21") < Date::parse("2026-12-22"));
    CHECK(Date::parse("2026-12-21") == Date::parse("21.12.2026"));
    for (const char* bad : {"", "2027-02-29", "2026-13-01", "2026-00-10", "2026-12-32", "1999-01-01", "2026/12/21",
                            "2026-1-1", "abcd-ef-gh", "21.12.26", "-026-12-21"})
        CHECK(!Date::tryParse(bad).has_value());
    CHECK_THROWS(Date::parse("мусор"), DataFormatException);
}

void testAvailability() {
    World w;
    // бронь 25–29 декабря (30-е уже свободно)
    w.orders.add({1, 10, 1, 5, 1000, "2026-12-25", false});
    CHECK(w.availability.isFree(1, D("2026-12-21"), 4));    // 21..24 — встык до начала брони
    CHECK(!w.availability.isFree(1, D("2026-12-21"), 5));   // заходит на 25-е
    CHECK(!w.availability.isFree(1, D("2026-12-27"), 1));
    CHECK(w.availability.isFree(1, D("2026-12-30"), 3));    // встык после окончания
    CHECK(w.availability.isFree(2, D("2026-12-25"), 5));    // другая техника не затронута

    // вернули досрочно (или отменили): календарь освобождается
    w.orders.findActive(1, 10)->returned = true;
    CHECK(w.availability.isFree(1, D("2026-12-25"), 5));

    // аренда, идущая сегодня: занято сегодня, свободно после окончания
    World w2;
    w2.orders.add({1, 10, 1, 3, 750, "2026-12-20", false}); // 20,21,22 → возврат 23-го
    CHECK(w2.availability.isBusyOn(1, D("2026-12-21")));
    CHECK(!w2.availability.isBusyOn(1, D("2026-12-23")));
    CHECK(w2.availability.isFree(1, D("2026-12-23"), 2));

    // последний день: сегодня == день возврата; техника ещё у клиента, «с сегодня» занять нельзя
    World w3;
    w3.orders.add({1, 10, 1, 2, 500, "2026-12-19", false}); // конец 21-го
    CHECK(w3.availability.isBusyOn(1, D("2026-12-21")));
    CHECK(!w3.availability.isFree(1, D("2026-12-21"), 1));
    CHECK(w3.availability.isFree(1, D("2026-12-22"), 1));
    CHECK(!w3.availability.busyPeriods(1)[0].overdue);

    // просрочка: срок вышел 13-го, не возвращено — занято сегодня и помечено
    World w4;
    w4.orders.add({1, 10, 1, 3, 750, "2026-12-10", false});
    const auto p = w4.availability.busyPeriods(1);
    CHECK(p.size() == 1 && p[0].overdue && p[0].to == D("2026-12-22"));
    CHECK(!w4.availability.isFree(1, D("2026-12-21"), 1));
    CHECK(w4.availability.isFree(1, D("2026-12-22"), 1));
}

void testAdvisor() {
    World w;
    w.orders.add({1, 10, 1, 5, 1000, "2026-12-25", false}); // 25..29
    w.orders.add({2, 10, 1, 2, 500, "2026-12-31", false});  // 31..01

    // 4 суток (21–24) помещаются встык до брони; 5 — уже нет, а окно между бронями (30-е) слишком узкое
    CHECK(*w.advisor.nearestFreeStart(1, D("2026-12-21"), 4) == D("2026-12-21"));
    CHECK(*w.advisor.nearestFreeStart(1, D("2026-12-21"), 5) == D("2027-01-02"));
    CHECK(*w.advisor.nearestFreeStart(1, D("2026-12-21"), 1) == D("2026-12-21"));
    CHECK(*w.advisor.nearestFreeStart(1, D("2026-12-25"), 1) == D("2026-12-30"));
    CHECK(*w.advisor.nearestFreeStart(1, D("2026-12-01"), 1) == D("2026-12-21")); // прошлое не предлагается
    CHECK(*w.advisor.nearestFreeStart(2, D("2026-12-27"), 5) == D("2026-12-27"));

    // аналоги: техника того же типа (бульдозер 2), экскаватор — другой тип
    auto analogs = w.advisor.freeAnalogs(*w.equipment.find(1), D("2026-12-26"), 2);
    CHECK(analogs.size() == 1 && analogs[0]->getId() == 2);
    w.orders.add({3, 10, 2, 5, 1000, "2026-12-26", false});
    CHECK(w.advisor.freeAnalogs(*w.equipment.find(1), D("2026-12-26"), 2).empty());

    // «горизонт»: окна дальше года не предлагаем
    World far;
    far.orders.add({1, 10, 1, 365, 1000, "2026-12-21", false});
    far.orders.add({2, 10, 1, 365, 1000, "2027-12-21", false});
    CHECK(!far.advisor.nearestFreeStart(1, D("2026-12-21"), 5).has_value());
}

void testPriceTip() {
    World w;
    const Equipment& dozer = *w.equipment.find(1);   // скидка 15% с 14 суток
    const auto tip = w.advisor.cheaperDuration(dozer, 13, D("2026-12-21"));
    CHECK(tip.has_value() && tip->days == 14);
    CHECK(tip && tip->baseCost > tip->cost && tip->saving() > 0);
    CHECK(!w.advisor.cheaperDuration(dozer, 14, D("2026-12-21")).has_value());   // уже выгодно
    CHECK(!w.advisor.cheaperDuration(dozer, 5, D("2026-12-21")).has_value());    // далеко от порога
    CHECK(!w.advisor.cheaperDuration(*w.equipment.find(3), 6, D("2026-12-21")).has_value()); // нет «ловушки»

    // 14-е сутки заняты бронью: совет невыполним и не даётся
    w.orders.add({1, 10, 1, 3, 750, "2027-01-03", false}); // 03.01 — 14-е сутки при старте 21.12
    CHECK(!w.advisor.cheaperDuration(dozer, 13, D("2026-12-21")).has_value());
}

void testRent() {
    World w;
    const Date today = w.clock.today();

    // аренда сегодня: техника становится «не свободна сейчас»
    const Order a = w.rental.rent(5, 1, today, 3);
    CHECK(a.id == 1 && a.startDate == "2026-12-21" && a.totalCost == 750.0);
    CHECK(!w.equipment.find(1)->isAvailable());

    // бронь на будущее не меняет «свободна сейчас» другой техники и ставит заказ в календарь
    const Order b = w.rental.rent(5, 2, D("2027-01-10"), 2);
    CHECK(b.id == 2 && w.equipment.find(2)->isAvailable());
    CHECK(!w.availability.isFree(2, D("2027-01-11"), 1));

    // конфликты и валидация
    CHECK_THROWS(w.rental.rent(6, 1, today, 1), BusinessRuleException);                 // занята сегодня
    CHECK_THROWS(w.rental.rent(6, 2, D("2027-01-09"), 2), BusinessRuleException);       // заходит на бронь
    CHECK_THROWS(w.rental.rent(6, 1, D("2026-12-20"), 1), ValidationException);         // прошлое
    CHECK_THROWS(w.rental.rent(6, 1, D("2028-06-01"), 1), ValidationException);         // дальше года
    CHECK_THROWS(w.rental.rent(6, 1, D("2026-12-30"), 0), ValidationException);
    CHECK_THROWS(w.rental.rent(6, 1, D("2026-12-30"), 366), ValidationException);
    CHECK_THROWS(w.rental.rent(6, 99, today, 1), NotFoundException);
    CHECK(w.orders.all().size() == 2);                                                  // ничего лишнего не создано
    w.rental.rent(6, 2, D("2027-01-12"), 1);                                            // встык после брони — можно

    // чужой заказ вернуть нельзя; свою бронь — отмена; свою аренду — возврат
    CHECK_THROWS(w.rental.returnOrder(2, 6), NotFoundException);
    CHECK(w.rental.returnOrder(2, 5) == ReturnOutcome::BookingCancelled);
    CHECK(w.availability.isFree(2, D("2027-01-10"), 2));
    CHECK(w.rental.returnOrder(1, 5) == ReturnOutcome::Returned);
    CHECK(w.equipment.find(1)->isAvailable());
    CHECK_THROWS(w.rental.returnOrder(1, 5), NotFoundException);                        // повторно нельзя
}

void testPersistenceAndSync() {
    const auto dir = World::makeDir();
    {
        World w(dir);
        w.rental.rent(5, 1, D("2026-12-22"), 3); // бронь на завтра
        CHECK(w.equipment.find(1)->isAvailable());
        w.orders.save();
        w.equipment.save();
        w.dir = World::makeDir(); // чтобы деструктор не удалил данные: они нужны ниже
    }
    // «завтра»: перезапуск программы — бронь стала арендой, флаг должен пересчитаться
    FixedClock tomorrow(D("2026-12-22"));
    EquipmentRepository equipment((dir / "equipment.txt").string());
    OrderRepository orders((dir / "orders.txt").string());
    equipment.load();
    orders.load();
    CHECK(equipment.find(1)->isAvailable());          // в файле осталось «свободна»
    AvailabilityService availability(orders, tomorrow);
    RentalService rental(equipment, orders, availability, tomorrow);
    rental.syncAvailability();
    CHECK(!equipment.find(1)->isAvailable());          // а теперь выведено из заказов
    CHECK(equipment.find(2)->isAvailable());
    std::filesystem::remove_all(dir);
}

void testCatalogRules() {
    World w;
    w.rental.rent(5, 1, D("2027-02-01"), 2); // только будущая бронь
    CHECK_THROWS(w.catalog.removeEquipment(1), BusinessRuleException);  // нельзя оставить бронь без техники
    CHECK_THROWS(w.catalog.removeEquipment(99), NotFoundException);
    w.catalog.removeEquipment(2);                                       // у неё броней нет
    CHECK(w.equipment.find(2) == nullptr);
    w.rental.returnOrder(1, 5);                                         // отмена брони
    w.catalog.removeEquipment(1);
    CHECK(w.equipment.find(1) == nullptr);
}

void testOrderFile() {
    CHECK(Order::deserialize("1|2|3|4|100|2026-12-21|0").startDate == "2026-12-21");
    CHECK(Order::deserialize("1|2|3|4|100|21.12.2026|0").startDate == "2026-12-21"); // нормализуется
    CHECK_THROWS(Order::deserialize("1|2|3|4|100|вчера|0"), DataFormatException);
    CHECK_THROWS(Order::deserialize("1|2|3|4|100|2026-02-30|0"), DataFormatException);
    const Order o = Order::deserialize("1|2|3|4|100|2026-12-21|0");
    CHECK(o.start() == D("2026-12-21") && o.end() == D("2026-12-25"));
}

} // namespace

int main() {
    testDate();
    testAvailability();
    testAdvisor();
    testPriceTip();
    testRent();
    testPersistenceAndSync();
    testCatalogRules();
    testOrderFile();
    if (failures == 0) std::printf("Все тесты пройдены\n");
    else std::printf("Провалено проверок: %d\n", failures);
    return failures == 0 ? 0 : 1;
}
