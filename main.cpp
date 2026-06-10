#include <QApplication>
#include "dbmanager.h"
#include "authdialog.h"
#include "mainwindow.h"
#include <QMessageBox>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setStyleSheet(R"(
        QWidget {
            background-color: #f5f5f5;
            color: #2c3e50;
            font-family: 'Segoe UI', Arial, sans-serif;
        }
        QMainWindow {
            background-color: #f5f5f5;
        }
        QPushButton {
            background-color: #e0e0e0;
            border: 1px solid #bdc3c7;
            border-radius: 4px;
            padding: 5px 10px;
            min-height: 25px;
        }
        QPushButton:hover {
            background-color: #d0d0d0;
            border-color: #95a5a6;
        }
        QPushButton:pressed {
            background-color: #c0c0c0;
        }
        /* Поля ввода */
        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox {
            background-color: white;
            border: 1px solid #bdc3c7;
            border-radius: 3px;
            padding: 3px;
        }
        QTableView {
            background-color: white;
            alternate-background-color: #f9f9f9;
            selection-background-color: #3498db;
            selection-color: white;
            gridline-color: #ddd;
        }
        QHeaderView::section {
            background-color: #ecf0f1;
            padding: 4px;
            border: 1px solid #ddd;
            font-weight: bold;
        }
        QTabWidget::pane {
            border: 1px solid #ccc;
            background-color: white;
        }
        QTabBar::tab {
            background-color: #e0e0e0;
            padding: 6px 12px;
            margin-right: 2px;
            border-top-left-radius: 4px;
            border-top-right-radius: 4px;
        }
        QTabBar::tab:selected {
            background-color: white;
            border-bottom: 2px solid #3498db;
        }
        /* Диалоги */
        QDialog {
            background-color: #fafafa;
        }
        /* ToolBar */
        QToolBar {
            background-color: #ecf0f1;
            border-bottom: 1px solid #ccc;
        }
        QToolBar QToolButton {
            background-color: transparent;
            border: none;
            padding: 4px;
        }
        QToolBar QToolButton:hover {
            background-color: #d5d8dc;
            border-radius: 3px;
        }
        QMessageBox {
            background-color: #fafafa;
        }
QToolBar QToolButton {
    background-color: #e8e8e8;
    border: 1px solid #aaa;
    border-radius: 4px;
    padding: 4px 8px;
    margin: 2px;
    font-weight: bold;
}
QToolBar QToolButton:hover {
    background-color: #d0d0d0;
    border-color: #888;
}
QToolBar QToolButton:pressed {
    background-color: #b8b8b8;
}
QToolBar QToolButton#movementAction {
    background-color: #4caf50;
    color: white;
    border-color: #3e8e41;
}
QToolBar QToolButton#movementAction:hover {
    background-color: #45a049;
}
QToolBar QToolButton:disabled {
    background-color: #cccccc;
    color: #666666;
}
    )");

    // --- Подключение к БД (как было) ---
    if (!DBManager::instance().connectFromIni("dbconfig.ini")) {
        qDebug() << "НЕВОЗМОЖНО ПОДКЛЮЧИТЬСЯ К БАЗЕ ДАННЫХ";
        QMessageBox::critical(nullptr, "Ошибка",
                              "Не удалось подключиться к базе данных.\n"
                              "Проверьте dbconfig.ini и консоль вывода.");
        return 1;
    }

    AuthDialog auth;
    if (auth.exec() != QDialog::Accepted) {
        return 0;
    }

    MainWindow w(auth.getRole(), auth.getUserId());
    w.show();
    return app.exec();
}
