#include "authdialog.h"
#include "dbmanager.h"
#include <QMessageBox>

AuthDialog::AuthDialog(QWidget *parent) : QDialog(parent), userId(-1)
{
    setWindowTitle("Авторизация");
    setFixedSize(300, 150);

    loginEdit = new QLineEdit(this);
    loginEdit->setPlaceholderText("Логин");
    passwordEdit = new QLineEdit(this);
    passwordEdit->setPlaceholderText("Пароль");
    passwordEdit->setEchoMode(QLineEdit::Password);
    loginButton = new QPushButton("Войти", this);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(loginEdit);
    layout->addWidget(passwordEdit);
    layout->addWidget(loginButton);

    connect(loginButton, &QPushButton::clicked, this, &AuthDialog::onLogin);
}

void AuthDialog::onLogin()
{
    QString login = loginEdit->text().trimmed();
    QString password = passwordEdit->text().trimmed();
    if (login.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите логин и пароль");
        return;
    }

    QSqlQuery query(DBManager::instance().database());
    // Теперь сравниваем поле "пароль" напрямую
    query.prepare("SELECT \"ид_пользователя\", \"роль\" FROM public.\"Пользователи\" "
                  "WHERE \"логин\" = :login AND \"пароль\" = :pass AND \"активен\" = TRUE");
    query.bindValue(":login", login);
    query.bindValue(":pass", password);   // без хеширования

    if (!query.exec()) {
        QMessageBox::critical(this, "Ошибка", "Ошибка запроса: " + query.lastError().text());
        return;
    }

    if (query.next()) {
        userId = query.value(0).toInt();
        userRole = query.value(1).toString();
        accept();
    } else {
        QMessageBox::warning(this, "Ошибка", "Неверный логин или пароль");
    }
}
