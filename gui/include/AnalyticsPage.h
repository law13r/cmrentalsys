#pragma once
#include "AppContext.h"
#include "Analytics.h"
#include "Ui.h"

#include <QComboBox>
#include <QDateEdit>
#include <QLabel>
#include <QWidget>

// Вкладка администратора: выручка за месяц, год или произвольный период
class AnalyticsPage : public QWidget {
    AppContext& app;
    Analytics analytics;

    QComboBox* mode = Ui::make<QComboBox>();
    QDateEdit* fromEdit = Ui::make<QDateEdit>(Ui::toQDate(app.clock.today()));
    QDateEdit* toEdit = Ui::make<QDateEdit>(Ui::toQDate(app.clock.today()));
    QLabel* toLabel = Ui::make<QLabel>("по");
    QLabel* totalLabel = Ui::make<QLabel>();
    QLabel* detailsLabel = Ui::make<QLabel>();
    QTableWidget* table = Ui::makeTable({"Техника", "Аренд", "Выручка"});

    void applyMode(); // настраивает поля дат под выбранный вид периода

public:
    explicit AnalyticsPage(AppContext& context);
    void refresh();
};
