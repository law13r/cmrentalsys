#include "AnalyticsPage.h"
#include "RentalException.h"
#include "Ui.h"

#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace {
enum Mode { Month, Year, Range };
}

AnalyticsPage::AnalyticsPage(AppContext& context) : app(context), analytics(context.orders, context.clock) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);

    const QDate today = Ui::toQDate(app.clock.today());
    mode = new QComboBox;
    mode->addItems({"За месяц", "За год", "За период"});
    fromEdit = new QDateEdit(today);
    toEdit = new QDateEdit(today);
    toEdit->setDisplayFormat("dd.MM.yyyy");
    toEdit->setCalendarPopup(true);
    toLabel = new QLabel("по");

    auto* top = new QHBoxLayout;
    top->addWidget(mode);
    top->addWidget(fromEdit);
    top->addWidget(toLabel);
    top->addWidget(toEdit);
    top->addStretch();
    layout->addLayout(top);

    totalLabel = new QLabel;
    totalLabel->setObjectName("title");
    detailsLabel = new QLabel;
    detailsLabel->setObjectName("muted");
    layout->addWidget(totalLabel);
    layout->addWidget(detailsLabel);

    table = Ui::makeTable({"Техника", "Аренд", "Выручка"});
    layout->addWidget(table);

    connect(mode, &QComboBox::currentIndexChanged, this, [this] {
        applyMode();
        refresh();
    });
    connect(fromEdit, &QDateEdit::dateChanged, this, [this] { refresh(); });
    connect(toEdit, &QDateEdit::dateChanged, this, [this] { refresh(); });
    applyMode();
}

void AnalyticsPage::applyMode() {
    const int current = mode->currentIndex();
    fromEdit->setDisplayFormat(current == Month ? "MM.yyyy" : current == Year ? "yyyy" : "dd.MM.yyyy");
    fromEdit->setCalendarPopup(current == Range);
    toLabel->setVisible(current == Range);
    toEdit->setVisible(current == Range);
}

void AnalyticsPage::refresh() {
    QDate from = fromEdit->date();
    QDate to = toEdit->date();
    if (mode->currentIndex() == Month) {
        from = QDate(from.year(), from.month(), 1);
        to = from.addMonths(1).addDays(-1);
    } else if (mode->currentIndex() == Year) {
        from = QDate(from.year(), 1, 1);
        to = QDate(from.year(), 12, 31);
    }

    table->setRowCount(0);
    try {
        const RevenueSummary s = analytics.summarize(Ui::toDate(from), Ui::toDate(to));
        totalLabel->setText("Выручка: " + Ui::money(s.revenue));
        detailsLabel->setText(QString("Аренд: %1, средний чек: %2. Ожидается по броням: %3 (%4 шт.)")
                                  .arg(s.rentals)
                                  .arg(Ui::money(s.rentals ? s.revenue / s.rentals : 0.0), Ui::money(s.expected))
                                  .arg(s.bookings));
        for (const auto& [id, sum] : s.byEquipment) {
            const Equipment* e = app.equipment.find(id);
            Ui::addRow(table, {e ? Ui::qs(e->getName()) : QString("ID %1 (удалена)").arg(id),
                               QString::number(s.countByEquipment.at(id)), Ui::money(sum)});
        }
    } catch (const RentalException& e) {
        totalLabel->setText("Выручка: —");
        detailsLabel->setText(e.what());
    }
}
