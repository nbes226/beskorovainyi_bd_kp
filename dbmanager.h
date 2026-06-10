#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QSettings>

class DBManager
{
public:
    static DBManager& instance();
    bool connectFromIni(const QString &iniFilePath = "dbconfig.ini");
    QSqlDatabase database() const { return db; }
    bool isOpen() const { return db.isOpen(); }
    QString lastError() const { return db.lastError().text(); }

private:
    DBManager() {}
    ~DBManager() { if (db.isOpen()) db.close(); }
    DBManager(const DBManager&) = delete;
    DBManager& operator=(const DBManager&) = delete;

    QSqlDatabase db;
};

#endif // DBMANAGER_H
