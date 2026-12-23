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

int main(int argc, char* argv[]) {
    QApplication qt(argc, argv);
    Theme::apply(qt);
    qt.setWindowIcon(QIcon(":/resources/app.png")); // значок в заголовке всех окон и на панели задач

    // русские надписи на стандартных кнопках («Да», «Нет», «Отмена»)
    QTranslator translator;
    if (translator.load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        qt.installTranslator(&translator);
    try {
        AppContext app;

        // предупреждения о повреждённых строках выводятся в std::cerr — в окне их иначе не видно
        std::ostringstream warnings;
        auto* console = std::cerr.rdbuf(warnings.rdbuf());
        try {
            app.loadAll();
        } catch (...) {
            std::cerr.rdbuf(console);
            throw;
        }
        std::cerr.rdbuf(console);
        if (!warnings.str().empty())
            QMessageBox::warning(nullptr, "Проблемы в файлах данных", Ui::qs(warnings.str()));

        int code = MainWindow::LogoutCode;
        while (code == MainWindow::LogoutCode && Dialogs::login(app)) {
            MainWindow window(app);
            window.show();
            code = qt.exec();
        }
        app.saveAll();
        return 0;
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Критическая ошибка", e.what());
        return 1;
    }
}
