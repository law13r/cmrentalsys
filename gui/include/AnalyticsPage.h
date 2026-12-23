#pragma once
#include "AppContext.h"
#include "Analytics.h"

#include <QWidget>

class QComboBox;
class QDateEdit;
class QLabel;
class QTableWidget;

// Вкладка администратора: выручка за месяц, год или произвольный период
class AnalyticsPage : public QWidget {
    AppContext& app;
    Analytics analytics;

    QComboBox* mode = nullptr;
    QDateEdit* fromEdit = nullptr;
    QDateEdit* toEdit = nullptr;
    QLabel* toLabel = nullptr;
    QLabel* totalLabel = nullptr;
    QLabel* detailsLabel = nullptr;
    QTableWidget* table = nullptr;

    void applyMode(); // настраивает поля дат под выбранный вид периода

public:
    explicit AnalyticsPage(AppContext& context);
    void refresh();
};
