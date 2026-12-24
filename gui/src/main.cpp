#include "AppContext.h"
#include "Dialogs.h"
#include "MainWindow.h"
#include "Theme.h"
#include "Ui.h"

#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QTranslator>
#include <iostream>
#include <sstream>
#include <string>

namespace {

// Загружает данные. Предупреждения о повреждённых строках идут в std::cerr — в окне их иначе не видно,
// поэтому они перехватываются и возвращаются строкой.
std::string loadData(AppContext& app) {
    std::ostringstream warnings;
    auto* console = std::cerr.rdbuf(warnings.rdbuf());
    try {
        app.loadAll();
    } catch (...) {
        std::cerr.rdbuf(console);
        throw;
    }
    std::cerr.rdbuf(console);
    return warnings.str();
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication qt(argc, argv);
    Theme::apply(qt);
    QApplication::setWindowIcon(QIcon(":/resources/app.png")); // значок в заголовке всех окон и на панели задач

    // русские надписи на стандартных кнопках («Да», «Нет», «Отмена»)
    // владелец переводчика — qt, поэтому он живёт, пока работает приложение
    if (auto* translator = Ui::make<QTranslator>(&qt);
        translator->load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QApplication::installTranslator(translator);
    try {
        AppContext app;

        if (const std::string warnings = loadData(app); !warnings.empty())
            QMessageBox::warning(nullptr, "Проблемы в файлах данных", Ui::qs(warnings));

        int code = MainWindow::LogoutCode;
        while (code == MainWindow::LogoutCode && Dialogs::login(app)) {
            MainWindow window(app);
            window.show();
            code = QApplication::exec();
        }
        app.saveAll();
        return 0;
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Критическая ошибка", e.what());
        return 1;
    }
}
