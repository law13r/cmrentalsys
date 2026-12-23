#include "AnalyticsPage.h"
#include "RentalException.h"
#include "Ui.h"

#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace {
enum class Mode { Month, Year, Range };
}

AnalyticsPage::AnalyticsPage(AppContext& context) : app(context), analytics(context.orders, context.clock) {
    auto* layout = Ui::make<QVBoxLayout>(this);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);

    mode->addItems({"За месяц", "За год", "За период"});
    toEdit->setDisplayFormat("dd.MM.yyyy");
    toEdit->setCalendarPopup(true);

    auto* top = Ui::make<QHBoxLayout>();
    top->addWidget(mode);
    top->addWidget(fromEdit);
    top->addWidget(toLabel);
    top->addWidget(toEdit);
    top->addStretch();
    layout->addLayout(top);

    totalLabel->setObjectName("title");
    detailsLabel->setObjectName("muted");
    layout->addWidget(totalLabel);
    layout->addWidget(detailsLabel);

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
    const auto current = static_cast<Mode>(mode->currentIndex());
    QString format = "dd.MM.yyyy";
    if (current == Mode::Month)
        format = "MM.yyyy";
    else if (current == Mode::Year)
        format = "yyyy";
    fromEdit->setDisplayFormat(format);
    fromEdit->setCalendarPopup(current == Mode::Range);
    toLabel->setVisible(current == Mode::Range);
    toEdit->setVisible(current == Mode::Range);
}

void AnalyticsPage::refresh() {
    QDate from = fromEdit->date();
    QDate to = toEdit->date();
    if (const auto current = static_cast<Mode>(mode->currentIndex()); current == Mode::Month) {
        from = QDate(from.year(), from.month(), 1);
        to = from.addMonths(1).addDays(-1);
    } else if (current == Mode::Year) {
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
