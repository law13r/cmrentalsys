#pragma once
#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QSettings>
#include <QString>
#include <QStyleFactory>
#include <QStyleHints>

// Всё оформление в одном месте. Палитра: жёлтый спецтехники, графит гусениц и кабины, серый бетон.
namespace Theme {

struct Colors {
    QColor window;
    QColor surface;
    QColor alternate;
    QColor border;
    QColor hover;
    QColor text;
    QColor muted;
    QColor accentText;
    QColor selection;
    QColor success;
    QColor danger;
    QColor busy;
    QColor overdue;
};

inline const QColor Yellow = QColor::fromRgb(0xffb400);      // заливка кнопок в обеих темах
inline const QColor YellowHover = QColor::fromRgb(0xe9a200);
inline const QColor Graphite = QColor::fromRgb(0x24272b);    // надписи на жёлтом

inline bool isDark() { return QSettings("cmrentalsys", "cmrentalsys").value("darkTheme", false).toBool(); }

inline Colors colors() {
    const auto c = [](QRgb rgb) { return QColor::fromRgb(rgb); };
    if (isDark())
        return {c(0x1b1d20), c(0x24272b), c(0x2a2e33), c(0x3d4248), c(0x31363c), c(0xeeece7), c(0xa3a7ad),
                c(0xffc233), c(0x4a3c14), c(0x6fcf7f), c(0xff7a66), c(0xd99a00), c(0xd9483b)};
    return {c(0xf3f2ee), c(0xffffff), c(0xf8f7f4), c(0xd6d3cb), c(0xecebe5), c(0x24272b), c(0x676b70),
            c(0x8a5a00), c(0xffedbd), c(0x2e7d32), c(0xc0341d), c(0xffc53d), c(0xe4572e)};
}

// Применяет сохранённую тему ко всему приложению
inline void apply(QApplication& app) {
    // Fusion и своя палитра дают одинаковый вид на любой системе
    QApplication::setStyle(QStyleFactory::create("Fusion"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // заголовок окна в цвет темы
    QApplication::styleHints()->setColorScheme(isDark() ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
#endif
    const Colors c = colors();

    QPalette p(c.surface, c.window); // из этих цветов Qt выводит рамки и тени
    p.setColor(QPalette::Window, c.window);
    p.setColor(QPalette::Base, c.surface);
    p.setColor(QPalette::AlternateBase, c.alternate);
    p.setColor(QPalette::Button, c.surface);
    p.setColor(QPalette::Text, c.text);
    p.setColor(QPalette::WindowText, c.text);
    p.setColor(QPalette::ButtonText, c.text);
    p.setColor(QPalette::ToolTipBase, c.surface);
    p.setColor(QPalette::ToolTipText, c.text);
    p.setColor(QPalette::PlaceholderText, c.muted);
    p.setColor(QPalette::Highlight, Yellow);
    p.setColor(QPalette::HighlightedText, Graphite);
    p.setColor(QPalette::Link, c.accentText);
    QApplication::setPalette(p);

    QFont font = QApplication::font();
    font.setPointSize(10);
    QApplication::setFont(font);

    QString style = R"(
        QPushButton {
            background: @surface; color: @text; border: 1px solid @border; border-radius: 4px;
            padding: 7px 16px;
        }
        QPushButton:hover { background: @hover; }
        QPushButton:focus { border-color: @accent; }

        QPushButton[kind="primary"] { background: @yellow; border-color: @yellow; color: @graphite; font-weight: 600; }
        QPushButton[kind="primary"]:hover { background: @yellowHover; }
        QPushButton[kind="primary"]:focus { border-color: @text; }
        QPushButton[kind="danger"] { color: @danger; }
        QPushButton[kind="danger"]:hover { border-color: @danger; }
        QPushButton[kind="link"] { background: transparent; border: none; color: @muted; padding: 4px 6px; }
        QPushButton[kind="link"]:hover, QPushButton[kind="link"]:focus { color: @accent; }

        QLineEdit { background: @surface; border: 1px solid @border; border-radius: 4px; padding: 7px 10px; }
        QLineEdit:focus { border-color: @accent; }

        QTabWidget::pane { border: none; }
        QTabBar::tab {
            background: transparent; color: @muted; padding: 12px 16px;
            border: none; border-bottom: 3px solid transparent;
        }
        QTabBar::tab:hover { color: @text; }
        QTabBar::tab:selected { color: @text; border-bottom-color: @yellow; }

        QTableWidget {
            background: @surface; border: 1px solid @border; gridline-color: @border;
            selection-background-color: @selection; selection-color: @text;
        }
        QTableWidget[list="true"]::item { border-bottom: 1px solid @hover; padding: 0 8px; }
        QTableWidget[list="true"]::item:selected { background: @selection; color: @text; }
        QHeaderView::section {
            background: @alternate; color: @muted; padding: 8px;
            border: none; border-bottom: 1px solid @border;
        }
        QTableCornerButton::section { background: @alternate; border: none; }

        QLabel#title { font-size: 18pt; font-weight: 700; }
        QLabel#muted { color: @muted; }
    )";
    const auto set = [&style](const char* key, const QColor& color) { style.replace(key, color.name()); };
    set("@yellowHover", YellowHover); // раньше, чем @yellow: иначе заменится часть имени
    set("@yellow", Yellow);
    set("@graphite", Graphite);
    set("@surface", c.surface);
    set("@alternate", c.alternate);
    set("@border", c.border);
    set("@hover", c.hover);
    set("@text", c.text);
    set("@muted", c.muted);
    set("@accent", c.accentText);
    set("@selection", c.selection);
    set("@danger", c.danger);
    app.setStyleSheet(style);
}

// Переключает светлую и тёмную тему и запоминает выбор
inline void toggle(QApplication& app) {
    QSettings("cmrentalsys", "cmrentalsys").setValue("darkTheme", !isDark());
    apply(app);
}

inline QString toggleText() { return isDark() ? "Светлая тема" : "Тёмная тема"; }

} // namespace Theme
