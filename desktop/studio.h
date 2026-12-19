#pragma once
#include "project.h"
#include <QtWidgets>
namespace studio {
using namespace de;
inline QString home() {
    return QCoreApplication::applicationDirPath();
}
inline QString resources() {
    return home() + "/Resources";
}
inline QString config() {
    auto dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    return dir;
}
inline void log(QString s) {
    QFile out(config() + "/session.log");
    if (out.open(QFile::WriteOnly | QFile::Append))
        out.write((QDateTime::currentDateTime().toString(Qt::ISODate) + "  " + s + "\n").toUtf8());
}
inline void problem(QString reason) {
    log(reason);
    QMessageBox::critical(QApplication::activeWindow(), "DOT ENGINE", reason);
}
template <class F> bool attempt(F f) {
    try {
        f();
        return true;
    } catch (std::exception& ex) {
        problem(QString::fromUtf8(ex.what()));
        return false;
    }
}
inline QIcon glyph(ushort code, QColor color = "#afbbc7") {
    QPixmap px(48, 48);
    px.fill(Qt::transparent);
    QPainter p(&px);
    QFont font("Segoe Fluent Icons");
    font.setPixelSize(36);
    p.setFont(font);
    p.setPen(color);
    p.drawText(px.rect(), Qt::AlignCenter, QString(QChar(code)));
    p.end();
    return QIcon(px);
}
inline QLabel* label(QString text, QString style = {}) {
    auto l = new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setStyleSheet(style);
    return l;
}
inline QPushButton* button(QString text, ushort code = 0, bool primary = false) {
    auto b = new QPushButton(text);
    if (code)
        b->setIcon(glyph(code, primary ? "#13221f" : "#b1bdcc"));
    if (primary)
        b->setObjectName("primary");
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
inline void theme(bool light = false) {
    qApp->setStyle("Fusion");
    QPalette p;
    auto bg = light ? "#edf1f4" : "#1b2025", fg = light ? "#222934" : "#e1e7eb",
         base = light ? "#fafbfc" : "#14181c", line = light ? "#ccd3da" : "#333c43",
         muted = light ? "#576471" : "#a1afb9", surface = light ? "#e0e6eb" : "#252d33",
         accent = light ? "#08765f" : "#65dfbc", sel = light ? "#b9e9dd" : "#20483f";
    p.setColor(QPalette::Window, QColor(bg));
    p.setColor(QPalette::WindowText, QColor(fg));
    p.setColor(QPalette::Base, QColor(base));
    p.setColor(QPalette::AlternateBase, QColor(bg));
    p.setColor(QPalette::Button, QColor(surface));
    p.setColor(QPalette::ButtonText, QColor(fg));
    p.setColor(QPalette::Text, QColor(fg));
    p.setColor(QPalette::Highlight, QColor(sel));
    p.setColor(QPalette::HighlightedText, QColor(fg));
    p.setColor(QPalette::PlaceholderText, QColor(muted));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(muted));
    qApp->setPalette(p);
    qApp->setFont(QFont("Segoe UI", 10));
    qApp->setStyleSheet(QString(R"(
QToolTip {color:#edf6fc; background:#23262d; border:1px solid #49515f; padding:4px}
QMainWindow::separator {background:%3;width:4px;height:4px}
QMainWindow::separator:hover {background:%7}
QSpinBox::up-button,QSpinBox::down-button,QDoubleSpinBox::up-button,QDoubleSpinBox::down-button {width:14px;background:%6;border:0}
QToolBar {spacing:4px;padding:5px;border:0;border-bottom:1px solid %4;background:%1}
QToolBar::separator {width:1px;background:%4;margin:5px}
QMenuBar {background:%3;padding:3px}
QMenuBar::item {padding:4px 9px}
QMenu {background:%1;border:1px solid %4;padding:5px}
QMenu::item {padding:6px 28px 6px 16px}
QMenu::item:selected,QMenuBar::item:selected {background:%8}
QPushButton,QToolButton {border:1px solid %4;border-radius:4px;background:%6;padding:6px 11px;font-weight:500}
QToolButton {padding:5px 7px;background:transparent;border-color:transparent}
QPushButton:hover,QToolButton:hover {background:%4}
QPushButton:checked,QToolButton:checked {background:%8;color:%7}
QPushButton#primary {background:#67dfbe;border-color:#67dfbe;color:#142620;font-weight:600}
QPushButton#primary:hover {background:#98eed5}
QPushButton#rail {text-align:left;border:0;padding:11px;}
QPushButton#rail:!checked:!hover {background:transparent}
QDockWidget {font-weight:600;color:%2}
QDockWidget::title {background:%1;padding:9px 10px;border-bottom:1px solid %4}
QLineEdit,QComboBox,QSpinBox,QDoubleSpinBox,QPlainTextEdit {border:1px solid %4;border-radius:3px;padding:4px 6px;background:%3;selection-background-color:%8}
QLineEdit:focus,QComboBox:focus,QSpinBox:focus,QDoubleSpinBox:focus,QPlainTextEdit:focus {border-color:%7}
QListView,QTreeView,QTableView,QScrollArea {outline:none;border:0;background:%1}
QListView::item,QTreeView::item {padding:5px 3px}
QListView::item:hover,QTreeView::item:hover {background:%6}
QListView::item:selected,QTreeView::item:selected,QTableView::item:selected {background:%8;color:%2}
QHeaderView::section {background:%1;padding:7px;border:0;color:%5;border-bottom:1px solid %4;text-align:left}
QTabWidget::pane {border:0}
QTabBar::tab {border:0;background:%3;color:%5;padding:9px 14px;border-bottom:2px solid %3}
QTabBar::tab:selected {background:%1;color:%2;border-bottom-color:%7}
QGroupBox {border:0;border-top:1px solid %4;margin-top:15px;padding-top:11px;font-weight:600}
QGroupBox::title {subcontrol-origin:margin;left:9px;padding:0 5px;color:%7}
QStatusBar {background:%3;color:%5;padding:2px}
QSplitter::handle {background:%4}
QScrollBar:vertical {background:transparent;width:10px}
QScrollBar::handle:vertical {background:%4;min-height:24px;border-radius:4px}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0}
)")
                            .arg(bg, fg, base, line, muted, surface, accent, sel));
}
inline void init(QString app) {
    qApp->setOrganizationName("DS_DEX_DEV Studios");
    qApp->setApplicationName(app);
    auto profile = qEnvironmentVariable("DE_TEST_PROFILE");
    if (!profile.isEmpty()) {
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile);
    }
    qApp->setWindowIcon(QIcon(resources() + "/dot.png"));
    theme(QSettings().value("light").toBool());
    log("Started " + app);
}
inline void toggleTheme() {
    QSettings s;
    bool light = !s.value("light").toBool();
    s.setValue("light", light);
    theme(light);
}
inline void manual() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(resources() + "/Manual.html"));
}
inline QStringList keysFor(int key) {
    QStringList list{QKeySequence(key).toString().toUpper()};
    if (key == Qt::Key_A)
        list << "LEFT";
    if (key == Qt::Key_D)
        list << "RIGHT";
    if (key == Qt::Key_S)
        list << "DOWN";
    if (key == Qt::Key_W)
        list << "UP";
    return list;
}
inline void useLua(Project& p) {
    for (auto& e : p.scene.entities)
        if (!e.flow.isEmpty()) {
            e.lua = e.flow == "motion" ? "moveLua" : "pickupLua";
            e.flow.clear();
        }
    p.saveScene();
}
} // namespace studio
