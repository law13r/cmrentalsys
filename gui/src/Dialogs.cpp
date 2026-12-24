#include "Dialogs.h"
#include "BookingLimits.h"
#include "EquipmentFactory.h"
#include "HazardStripe.h"
#include "RentalException.h"
#include "Theme.h"
#include "Ui.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <format>

using Ui::qs;

namespace {

QDialogButtonBox* okCancel(const QDialog& dialog, const QString& okText) {
    auto* buttons = Ui::make<QDialogButtonBox>(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(okText);
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    buttons->button(QDialogButtonBox::Ok)->setProperty("kind", "primary");
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    return buttons;
}

void registerCustomer(QWidget* parent, AppContext& app) {
    QDialog dialog(parent);
    dialog.setWindowTitle("Регистрация");
    auto* form = Ui::make<QFormLayout>(&dialog);
    form->setContentsMargins(24, 20, 24, 20);
    form->setSpacing(10);
    auto* userEdit = Ui::make<QLineEdit>();
    auto* passEdit = Ui::make<QLineEdit>();
    passEdit->setEchoMode(QLineEdit::Password);
    auto* nameEdit = Ui::make<QLineEdit>();
    auto* phoneEdit = Ui::make<QLineEdit>();
    form->addRow("Логин:", userEdit);
    form->addRow("Пароль:", passEdit);
    form->addRow("ФИО:", nameEdit);
    form->addRow("Телефон:", phoneEdit);
    form->addRow(okCancel(dialog, "Зарегистрироваться"));

    while (dialog.exec() == QDialog::Accepted) {
        try {
            const std::string user = Ui::text(userEdit);
            const std::string name = Ui::text(nameEdit);
            app.auth.registerCustomer(user, Ui::text(passEdit), name, Ui::text(phoneEdit));
            app.journal.record(user, "Регистрация", name);
            QMessageBox::information(parent, "Готово", "Регистрация успешна. Теперь можно войти.");
            return;
        } catch (const RentalException& e) {
            QMessageBox::warning(&dialog, "Ошибка", e.what());
        }
    }
}

} // namespace

bool Dialogs::login(AppContext& app) {
    QDialog dialog;
    dialog.setWindowTitle("Белобог Строительная Техника");
    dialog.setFixedWidth(360);
    auto* outer = Ui::make<QVBoxLayout>(&dialog);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(Ui::make<HazardStripe>());
    auto* layout = Ui::make<QVBoxLayout>();
    outer->addLayout(layout);
    layout->setContentsMargins(36, 24, 36, 24);
    layout->setSpacing(10);

    auto* title = Ui::make<QLabel>("Аренда техники");
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);
    auto* subtitle = Ui::make<QLabel>("Войдите, чтобы продолжить");
    subtitle->setObjectName("muted");
    subtitle->setAlignment(Qt::AlignCenter);
    auto* userEdit = Ui::make<QLineEdit>();
    userEdit->setPlaceholderText("Логин");
    auto* passEdit = Ui::make<QLineEdit>();
    passEdit->setPlaceholderText("Пароль");
    passEdit->setEchoMode(QLineEdit::Password);

    auto* enter = Ui::button("Войти", "primary");
    auto* signUp = Ui::button("Регистрация", "link");
    enter->setDefault(true);
    signUp->setAutoDefault(false);
    auto* theme = Ui::button(Theme::toggleText(), "link");
    theme->setAutoDefault(false);
    QObject::connect(theme, &QPushButton::clicked, &dialog, [theme] {
        Theme::toggle(*qApp);
        theme->setText(Theme::toggleText());
    });

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(12);
    layout->addWidget(userEdit);
    layout->addWidget(passEdit);
    layout->addSpacing(6);
    layout->addWidget(enter);
    layout->addWidget(signUp);
    layout->addWidget(theme);

    const auto tryLogin = [&app, &dialog, userEdit, passEdit] {
        try {
            const Customer& user = app.auth.login(Ui::text(userEdit), Ui::text(passEdit));
            app.journal.record(user.getLogin(), user.isAdmin() ? "Вход администратора" : "Вход в систему");
            dialog.accept();
        } catch (const RentalException& e) {
            app.journal.record(Ui::text(userEdit), "Неудачный вход", e.what());
            QMessageBox::warning(&dialog, "Ошибка", e.what());
        }
    };
    QObject::connect(enter, &QPushButton::clicked, &dialog, tryLogin);
    QObject::connect(signUp, &QPushButton::clicked, &dialog, [&dialog, &app] { registerCustomer(&dialog, app); });

    return dialog.exec() == QDialog::Accepted;
}

bool Dialogs::book(QWidget* parent, AppContext& app, int equipmentId) {
    try {
        const Equipment& item = app.rental.requireEquipment(equipmentId);
        const Date today = app.clock.today();

        QDialog dialog(parent);
        dialog.setWindowTitle("Аренда: " + qs(item.getName()));
        auto* form = Ui::make<QFormLayout>(&dialog);
        form->setContentsMargins(24, 20, 24, 20);
        form->setSpacing(10);
        auto* startEdit = Ui::make<QDateEdit>(Ui::toQDate(today));
        startEdit->setDisplayFormat("dd.MM.yyyy");
        startEdit->setCalendarPopup(true);
        startEdit->setDateRange(Ui::toQDate(today), Ui::toQDate(today.plusDays(BookingLimits::MaxAdvanceDays)));
        auto* daysSpin = Ui::make<QSpinBox>();
        daysSpin->setRange(1, BookingLimits::MaxRentalDays);
        auto* costLabel = Ui::make<QLabel>();
        const auto updateCost = [costLabel, &item, daysSpin] { costLabel->setText(Ui::money(item.calculateCost(daysSpin->value()))); };
        QObject::connect(daysSpin, &QSpinBox::valueChanged, &dialog, updateCost);
        updateCost();
        form->addRow("Дата начала:", startEdit);
        form->addRow("Количество суток:", daysSpin);
        form->addRow("Стоимость:", costLabel);
        form->addRow(okCancel(dialog, "Оформить"));
        if (dialog.exec() != QDialog::Accepted) return false;

        Date start = Ui::toDate(startEdit->date());
        int days = daysSpin->value();
        app.rental.validatePeriod(start, days);

        if (!app.availability.isFree(equipmentId, start, days)) {
            QString message = "Техника занята в выбранный период.\n";
            if (const auto analogs = app.advisor.freeAnalogs(item, start, days); !analogs.empty()) {
                message += "\nСвободна на эти даты техника того же типа:\n";
                for (const Equipment* a : analogs)
                    message += QString("  ID %1 %2 — %3\n")
                                   .arg(a->getId()).arg(qs(a->getName()), Ui::money(a->calculateCost(days)));
            }
            const auto window = app.advisor.nearestFreeStart(equipmentId, start, days);
            if (!window) {
                QMessageBox::information(parent, "Занято", message + "\nСвободных окон в пределах года нет.");
                return false;
            }
            message += QString("\nЗабронировать с %1?").arg(qs(window->toString()));
            if (!Ui::ask(parent, message)) return false;
            start = *window;
        }

        if (const auto tip = app.advisor.cheaperDuration(item, days, start)) {
            if (Ui::ask(parent, QString("На %1 сут. выйдет дешевле: %2 вместо %3. Взять %1 сут.?")
                                    .arg(tip->days).arg(Ui::money(tip->cost), Ui::money(tip->baseCost))))
                days = tip->days;
        }

        if (!Ui::ask(parent, QString("С %1 на %2 сут., стоимость %3. Подтвердить?")
                                 .arg(qs(start.toString())).arg(days).arg(Ui::money(item.calculateCost(days)))))
            return false;

        const Order order = app.rental.rent(app.auth.currentUser().getId(), equipmentId, start, days);
        app.journal.record(app.auth.currentUser().getLogin(), start > today ? "Бронирование" : "Аренда",
                           std::format("заказ #{}, техника ID {} ({}), с {}, {} сут., сумма {:.2f}", order.id,
                                       equipmentId, item.getName(), order.startDate, order.days, order.totalCost));
        return true;
    } catch (const RentalException& e) {
        QMessageBox::warning(parent, "Ошибка", e.what());
        return false;
    }
}

bool Dialogs::addEquipment(QWidget* parent, AppContext& app) {
    const auto& types = EquipmentFactory::types();

    QDialog dialog(parent);
    dialog.setWindowTitle("Добавить технику");
    dialog.setMinimumWidth(380);
    auto* layout = Ui::make<QVBoxLayout>(&dialog);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(10);
    auto* form = Ui::make<QFormLayout>();
    auto* typeBox = Ui::make<QComboBox>();
    for (const auto& type : types) typeBox->addItem(qs(type.title));
    auto* nameEdit = Ui::make<QLineEdit>();
    auto* rateSpin = Ui::make<QDoubleSpinBox>();
    rateSpin->setRange(0.01, 1e9);
    form->addRow("Тип:", typeBox);
    form->addRow("Название/модель:", nameEdit);
    form->addRow("Тариф за сутки:", rateSpin);
    layout->addLayout(form);

    // поля, зависящие от типа техники, строятся по реестру EquipmentFactory
    auto* extrasForm = Ui::make<QFormLayout>();
    layout->addLayout(extrasForm);
    std::vector<QAbstractSpinBox*> inputs;
    const auto rebuild = [&types, typeBox, extrasForm, &inputs] {
        while (extrasForm->rowCount() > 0) extrasForm->removeRow(0);
        inputs.clear();
        for (const auto& field : types[static_cast<std::size_t>(typeBox->currentIndex())].fields) {
            QAbstractSpinBox* input;
            if (field.integer) {
                auto* spin = Ui::make<QSpinBox>();
                spin->setRange(static_cast<int>(field.minValue), static_cast<int>(field.maxValue));
                input = spin;
            } else {
                auto* spin = Ui::make<QDoubleSpinBox>();
                spin->setRange(field.minValue, 1e9);
                input = spin;
            }
            extrasForm->addRow(qs(field.label) + ":", input);
            inputs.push_back(input);
        }
    };
    QObject::connect(typeBox, &QComboBox::currentIndexChanged, &dialog, rebuild);
    rebuild();
    layout->addWidget(okCancel(dialog, "Добавить"));

    while (dialog.exec() == QDialog::Accepted) {
        try {
            const auto& type = types[static_cast<std::size_t>(typeBox->currentIndex())];
            const std::string name = Ui::text(nameEdit);
            std::vector<std::string> extras;
            for (auto* input : inputs) {
                if (const auto* whole = qobject_cast<QSpinBox*>(input))
                    extras.push_back(std::to_string(whole->value()));
                else
                    extras.push_back(numToString(static_cast<QDoubleSpinBox*>(input)->value()));
            }
            const int id = app.catalog.addEquipment(type, name, rateSpin->value(), extras);
            app.journal.record(app.auth.currentUser().getLogin(), "Добавление техники",
                               std::format("ID {} ({}), {}, тариф {:.2f}", id, name, type.title, rateSpin->value()));
            return true;
        } catch (const RentalException& e) {
            QMessageBox::warning(&dialog, "Ошибка", e.what());
        }
    }
    return false;
}

bool Dialogs::editProfile(QWidget* parent, AppContext& app) {
    const Customer& user = app.auth.currentUser();

    QDialog dialog(parent);
    dialog.setWindowTitle("Настройки учётной записи");
    dialog.setMinimumWidth(420);
    auto* form = Ui::make<QFormLayout>(&dialog);
    form->setContentsMargins(24, 20, 24, 20);
    form->setSpacing(10);
    auto* info = Ui::make<QLabel>(QString("Логин: %1 (%2)")
                                .arg(qs(user.getLogin()), user.isAdmin() ? "администратор" : "клиент"));
    info->setObjectName("muted");
    auto* nameEdit = Ui::make<QLineEdit>(qs(user.getFullName()));
    auto* phoneEdit = Ui::make<QLineEdit>(qs(user.getPhone()));
    auto* hint = Ui::make<QLabel>("Чтобы не менять пароль, оставьте поля ниже пустыми.");
    hint->setObjectName("muted");
    const auto passwordEdit = [] {
        auto* edit = Ui::make<QLineEdit>();
        edit->setEchoMode(QLineEdit::Password);
        return edit;
    };
    auto* currentEdit = passwordEdit();
    auto* newEdit = passwordEdit();
    auto* repeatEdit = passwordEdit();
    form->addRow(info);
    form->addRow("ФИО:", nameEdit);
    form->addRow("Телефон:", phoneEdit);
    form->addRow(hint);
    form->addRow("Текущий пароль:", currentEdit);
    form->addRow("Новый пароль:", newEdit);
    form->addRow("Повторите новый:", repeatEdit);
    form->addRow(okCancel(dialog, "Сохранить"));

    while (dialog.exec() == QDialog::Accepted) {
        const std::string current = Ui::text(currentEdit);
        const std::string fresh = Ui::text(newEdit);
        if (fresh != Ui::text(repeatEdit)) {
            QMessageBox::warning(&dialog, "Ошибка", "Новые пароли не совпадают.");
            continue;
        }
        if (fresh.empty() && !current.empty()) {
            QMessageBox::warning(&dialog, "Ошибка", "Введите новый пароль или очистите поле текущего.");
            continue;
        }
        try {
            const std::string name = nameEdit->text().trimmed().replace('|', '/').toStdString();
            const std::string phone = phoneEdit->text().trimmed().replace('|', '/').toStdString();
            app.auth.updateProfile(name, phone, current, fresh);
            app.journal.record(app.auth.currentUser().getLogin(), "Изменение профиля",
                               fresh.empty() ? "личные данные" : "личные данные и пароль");
            QMessageBox::information(parent, "Готово", "Изменения сохранены.");
            return true;
        } catch (const RentalException& e) {
            QMessageBox::warning(&dialog, "Ошибка", e.what());
        }
    }
    return false;
}
