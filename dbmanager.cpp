#include "dbmanager.h"
#include <QFileInfo>
#include <QDebug>

DBManager& DBManager::instance()
{
    static DBManager manager;
    return manager;
}

bool DBManager::connectFromIni(const QString &iniFilePath)
{
    QFileInfo iniFile(iniFilePath);
    qDebug() << "=== ПОДКЛЮЧЕНИЕ К БД ===";
    qDebug() << "Ищем файл конфигурации:" << iniFile.absoluteFilePath();

    if (!iniFile.exists()) {
        qDebug() << "ОШИБКА: Файл не существует!";
        qDebug() << "Проверьте, что файл" << iniFilePath << "лежит в рабочей папке.";
        return false;
    }
    qDebug() << "Файл найден, размер:" << iniFile.size() << "байт";

    // 2. Читаем параметры
    QSettings settings(iniFilePath, QSettings::IniFormat);
    QStringList groups = settings.childGroups();
    qDebug() << "Группы в ini:" << groups;

    if (!groups.contains("PostgreSQL")) {
        qDebug() << "ОШИБКА: в файле нет группы [PostgreSQL]";
        return false;
    }

    QString host = settings.value("PostgreSQL/host", "localhost").toString();
    int port = settings.value("PostgreSQL/port", 5432).toInt();
    QString dbName = settings.value("PostgreSQL/dbname").toString();
    QString user = settings.value("PostgreSQL/user").toString();
    QString password = settings.value("PostgreSQL/password").toString();

    qDebug() << "Прочитанные параметры:";
    qDebug() << "  host =" << host;
    qDebug() << "  port =" << port;
    qDebug() << "  dbname =" << dbName;
    qDebug() << "  user =" << user;
    qDebug() << "  password =" << (password.isEmpty() ? "<пусто>" : "*****");

    if (dbName.isEmpty() || user.isEmpty()) {
        qDebug() << "ОШИБКА: dbname или user не указаны (пустые строки)";
        return false;
    }

    // 3. Подключаемся
    db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName(host);
    db.setPort(port);
    db.setDatabaseName(dbName);
    db.setUserName(user);
    db.setPassword(password);

    qDebug() << "Пытаемся открыть соединение с PostgreSQL...";
    if (!db.open()) {
        qDebug() << "ОШИБКА ПОДКЛЮЧЕНИЯ:";
        qDebug() << "  текст:" << db.lastError().text();
        qDebug() << "  тип:" << db.lastError().type();
        return false;
    }

    return true;
}
