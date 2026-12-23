#pragma once
#include "Date.h"

#include <QDate>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include <QTableWidget>
#include <string>
#include <utility>

// Мелкие помощники, общие для всех окон
namespace Ui {

// Создаёт объект Qt. Удаляет его Qt: вместе с родителем (или таблицей для ячеек),
// который назначается здесь же или при добавлении в layout, поэтому unique_ptr не нужен.
template <class T, class... Args>
T* make(Args&&... args) {
    return new T(std::forward<Args>(args)...); // NOSONAR (cpp:S5025): владелец — Qt
}

inline QString qs(const std::string& s) { return QString::fromStdString(s); }
inline QString money(double value) { return QString::number(value, 'f', 2); }

// '|' — разделитель в файлах данных, поэтому заменяется (как в консольной версии)
inline std::string text(const QLineEdit* edit) { return edit->text().replace('|', '/').toStdString(); }

inline QDate toQDate(const Date& d) { return QDate::fromString(qs(d.toString()), "yyyy-MM-dd"); }
inline Date toDate(const QDate& d) { return Date::parse(d.toString("yyyy-MM-dd").toStdString()); }

inline bool ask(QWidget* parent, const QString& question) {
    return QMessageBox::question(parent, "Подтверждение", question) == QMessageBox::Yes;
}

inline QTableWidget* makeTable(const QStringList& headers) {
    auto* table = Ui::make<QTableWidget>(0, headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setProperty("list", true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setHighlightSections(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(38);
    table->setShowGrid(false);
    table->setFocusPolicy(Qt::NoFocus);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    return table;
}

inline void addRow(QTableWidget* table, const QStringList& cells) {
    const int row = table->rowCount();
    table->insertRow(row);
    for (int i = 0; i < cells.size(); ++i)
        table->setItem(row, i, Ui::make<QTableWidgetItem>(cells[i]));
}

// Вид кнопки из Theme.h: "primary", "danger" или "link"
inline QPushButton* button(const QString& text, const char* kind = "") {
    auto* b = Ui::make<QPushButton>(text);
    b->setProperty("kind", kind);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

// ID из первого столбца выбранной строки; 0 — ничего не выбрано
inline int selectedId(const QTableWidget* table) {
    const auto rows = table->selectionModel()->selectedRows();
    return rows.isEmpty() ? 0 : table->item(rows.first().row(), 0)->text().toInt();
}

} // namespace Ui
