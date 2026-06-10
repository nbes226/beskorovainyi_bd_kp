#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTabWidget>
#include <QTableView>
#include <QSqlTableModel>
#include <QPushButton>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &role, int userId, QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void addRecord(const QString &table);
    void editRecord(const QString &table, int row);
    void deleteRecord(const QString &table, int row);
    void refreshModels();
    void addMovement();
    void onTabChanged(int index);

private:
    void setupUI();
    QSqlTableModel* createModel(const QString &tableName);
    QTableView* createTableView(QSqlTableModel *model);
    void setPermissions();

    QString userRole;
    int currentUserId;
    QTabWidget *tabWidget;
    QSqlTableModel *modelRaw;
    QSqlTableModel *modelProd;
    QSqlTableModel *modelHistory;
    QAction *addAction;
    QAction *editAction;
    QAction *deleteAction;
    QAction *movementAction;
    QTableView *viewRaw;
    QTableView *viewProd;
    QTableView *viewHistory;
};

#endif // MAINWINDOW_H
