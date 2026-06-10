#include "mainwindow.h"
#include "addeditdialog.h"
#include "dbmanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolBar>
#include <QAction>
#include <QMessageBox>
#include <QSqlRecord>
#include <QComboBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QDateEdit>
#include <QTextEdit>
#include <QDialogButtonBox>
#include <QTableView>
#include <QSqlQuery>
#include <QDebug>
#include <QLabel>

MainWindow::MainWindow(const QString &role, int userId, QWidget *parent)
    : QMainWindow(parent), userRole(role), currentUserId(userId)
{
    setupUI();
    setPermissions();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    setWindowTitle("Система учёта партий сырья и продукции");
    resize(1000, 600);

    // Сначала создаём модели
    modelRaw     = createModel("Партии_сырья");
    modelProd    = createModel("Партии_продукции");
    modelHistory = createModel("История_перемещений");

    viewRaw     = createTableView(modelRaw);
    viewProd    = createTableView(modelProd);
    viewHistory = createTableView(modelHistory);

    tabWidget = new QTabWidget(this);
    tabWidget->addTab(viewRaw,     "Партии сырья");
    tabWidget->addTab(viewProd,    "Партии продукции");
    tabWidget->addTab(viewHistory, "История перемещений");
    setCentralWidget(tabWidget);

    // Создаём экшены ДО подключения сигналов — чтобы не словить UB
    addAction      = new QAction("Добавить", this);
    editAction     = new QAction("Редактировать", this);
    deleteAction   = new QAction("Удалить", this);
    movementAction = new QAction("Новое перемещение", this);
    QAction *refreshAction = new QAction("Обновить", this);

    QToolBar *toolBar = addToolBar("Действия");
    toolBar->addAction(addAction);
    toolBar->addAction(editAction);
    toolBar->addAction(deleteAction);
    toolBar->addAction(refreshAction);
    toolBar->addAction(movementAction);

    // Теперь безопасно подключаем сигнал смены вкладки
    connect(tabWidget, &QTabWidget::currentChanged,
            this, &MainWindow::onTabChanged);

    connect(addAction, &QAction::triggered, this, [this]() {
        int idx = tabWidget->currentIndex();
        if      (idx == 0) addRecord("Партии_сырья");
        else if (idx == 1) addRecord("Партии_продукции");
    });

    connect(editAction, &QAction::triggered, this, [this]() {
        int idx = tabWidget->currentIndex();
        QTableView *view = qobject_cast<QTableView*>(tabWidget->currentWidget());
        if (!view || !view->currentIndex().isValid()) {
            QMessageBox::information(this, "Редактирование",
                                     "Выберите строку для редактирования.");
            return;
        }
        int row = view->currentIndex().row();
        if      (idx == 0) editRecord("Партии_сырья", row);
        else if (idx == 1) editRecord("Партии_продукции", row);
    });

    connect(deleteAction, &QAction::triggered, this, [this]() {
        int idx = tabWidget->currentIndex();
        QTableView *view = qobject_cast<QTableView*>(tabWidget->currentWidget());
        if (!view || !view->currentIndex().isValid()) {
            QMessageBox::information(this, "Удаление",
                                     "Выберите строку для удаления.");
            return;
        }
        int row = view->currentIndex().row();
        if      (idx == 0) deleteRecord("Партии_сырья", row);
        else if (idx == 1) deleteRecord("Партии_продукции", row);
    });

    connect(refreshAction, &QAction::triggered,
            this, &MainWindow::refreshModels);

    connect(movementAction, &QAction::triggered,
            this, &MainWindow::addMovement);

    // Применяем права сразу после того как всё готово
    onTabChanged(0);
}

void MainWindow::setPermissions()
{
    onTabChanged(tabWidget->currentIndex());
}

void MainWindow::onTabChanged(int index)
{
    bool isAdmin   = (userRole == "Администратор");
    bool isHistory = (index == 2);

    // Добавить / Редактировать / Удалить:
    //   - только Администратор
    //   - только на вкладках сырья и продукции (не история)
    addAction->setEnabled(isAdmin && !isHistory);
    editAction->setEnabled(isAdmin && !isHistory);
    deleteAction->setEnabled(isAdmin && !isHistory);

    // Новое перемещение — доступно всем на любой вкладке
    movementAction->setEnabled(true);
}
QSqlTableModel* MainWindow::createModel(const QString &tableName)
{
    QSqlTableModel *model = new QSqlTableModel(this, DBManager::instance().database());
    model->setTable("public.\"" + tableName + "\"");
    model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    model->select();
    return model;
}

QTableView* MainWindow::createTableView(QSqlTableModel *model)
{
    QTableView *view = new QTableView(this);
    view->setModel(model);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->resizeColumnsToContents();
    return view;
}

void MainWindow::addRecord(const QString &table)
{
    AddEditDialog dialog(table, -1, this);
    if (dialog.exec() == QDialog::Accepted) {
        refreshModels();
    }
}

void MainWindow::editRecord(const QString &table, int row)
{
    QSqlTableModel *model = (table == "Партии_сырья") ? modelRaw : modelProd;

    QSqlRecord rec = model->record(row);

    // Явно берём правильное поле в зависимости от таблицы
    QString idField = (table == "Партии_сырья")
                          ? "ид_партии_сырья"
                          : "ид_партии_продукции";

    QVariant idVal = rec.value(idField);

    // Защита: если поле не найдено или NULL — не открываем диалог
    if (!idVal.isValid() || idVal.isNull() || idVal.toInt() <= 0) {
        QMessageBox::warning(this, "Ошибка",
                             "Не удалось определить ID записи.\nПопробуйте обновить таблицу.");
        return;
    }

    int id = idVal.toInt();

    AddEditDialog dialog(table, id, this);
    if (dialog.exec() == QDialog::Accepted) {
        refreshModels();
    }
}

void MainWindow::deleteRecord(const QString &table, int row)
{
    QSqlTableModel *model = (table == "Партии_сырья") ? modelRaw : modelProd;

    QSqlRecord rec = model->record(row);

    // Определяем ID и номер партии для отображения в подтверждении
    QString idField     = (table == "Партии_сырья")
                          ? "ид_партии_сырья"
                          : "ид_партии_продукции";
    QString batchNumber = rec.value("номер_партии").toString();

    QVariant idVal = rec.value(idField);
    if (!idVal.isValid() || idVal.isNull() || idVal.toInt() <= 0) {
        QMessageBox::warning(this, "Ошибка",
                             "Не удалось определить ID записи.\nПопробуйте обновить таблицу.");
        return;
    }

    // Показываем номер партии в диалоге подтверждения
    QString msg = QString("Удалить запись?\n\nПартия: %1").arg(
        batchNumber.isEmpty() ? QString("ID %1").arg(idVal.toInt()) : batchNumber);

    if (QMessageBox::question(this, "Удаление", msg) != QMessageBox::Yes)
        return;

    model->removeRow(row);

    if (model->submitAll()) {
        refreshModels();
    } else {
        QString err = model->lastError().text();
        model->revertAll();
        // После revertAll обязательно перечитываем — иначе индексы съедут
        model->select();
        QMessageBox::warning(this, "Ошибка удаления",
                             "Не удалось удалить запись.\n\n" + err +
                                 "\n\nВозможно, на эту партию есть записи в истории перемещений.");
    }
}

void MainWindow::addMovement()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Новое перемещение");
    QFormLayout *form = new QFormLayout(&dialog);

    QComboBox *typeBox = new QComboBox;
    typeBox->addItems({"Приход сырья","Расход сырья","Выпуск продукции","Отгрузка продукции"});

    // --- Партия сырья ---
    QComboBox *rawCombo = new QComboBox;
    rawCombo->addItem("(не выбрано)", QVariant());
    QSqlQuery qRaw(DBManager::instance().database());
    qRaw.exec("SELECT \"ид_партии_сырья\", \"номер_партии\" FROM public.\"Партии_сырья\"");
    while (qRaw.next())
        rawCombo->addItem(qRaw.value(1).toString(), qRaw.value(0).toInt());

    // --- Партия продукции ---
    QComboBox *prodCombo = new QComboBox;
    prodCombo->addItem("(не выбрано)", QVariant());
    QSqlQuery qProd(DBManager::instance().database());
    qProd.exec("SELECT \"ид_партии_продукции\", \"номер_партии\" FROM public.\"Партии_продукции\"");
    while (qProd.next())
        prodCombo->addItem(qProd.value(1).toString(), qProd.value(0).toInt());

    // --- Количество ---
    QLineEdit *quantityEdit = new QLineEdit;

    // --- Откуда / Куда ---
    QComboBox *fromCombo = new QComboBox;
    QComboBox *toCombo   = new QComboBox;
    fromCombo->setEditable(true);
    toCombo->setEditable(true);

    QSqlQuery qLoc(DBManager::instance().database());
    qLoc.exec("SELECT DISTINCT \"откуда\" FROM public.\"История_перемещений\" "
              "WHERE \"откуда\" IS NOT NULL AND \"откуда\" != '' "
              "UNION "
              "SELECT DISTINCT \"куда\" FROM public.\"История_перемещений\" "
              "WHERE \"куда\" IS NOT NULL AND \"куда\" != '' "
              "ORDER BY 1");
    QStringList locations;
    while (qLoc.next())
        locations << qLoc.value(0).toString();
    for (const QString &s : {"Склад сырья №1","Склад сырья №2",
                             "Склад готовой продукции","Цех штамповки",
                             "Цех сборки","Поставщик"}) {
        if (!locations.contains(s)) locations << s;
    }
    fromCombo->addItems(locations);
    toCombo->addItems(locations);

    QTextEdit *commentEdit = new QTextEdit;
    commentEdit->setMaximumHeight(80);

    QLabel *rawLabel  = new QLabel("Партия сырья:");
    QLabel *prodLabel = new QLabel("Партия продукции:");

    form->addRow("Тип операции:", typeBox);
    form->addRow(rawLabel,  rawCombo);
    form->addRow(prodLabel, prodCombo);
    form->addRow("Количество:", quantityEdit);
    form->addRow("Откуда:", fromCombo);
    form->addRow("Куда:", toCombo);
    form->addRow("Комментарий:", commentEdit);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(buttons);

    // --- Видимость комбобоксов по типу операции ---
    auto updateVisibility = [&](const QString &type) {
        bool needRaw  = (type == "Приход сырья"  ||
                        type == "Расход сырья"   ||
                        type == "Перемещение");
        bool needProd = (type == "Выпуск продукции" ||
                         type == "Отгрузка продукции");
        rawCombo->setEnabled(needRaw);
        rawLabel->setEnabled(needRaw);
        prodCombo->setEnabled(needProd);
        prodLabel->setEnabled(needProd);
        if (!needRaw)  rawCombo->setCurrentIndex(0);
        if (!needProd) prodCombo->setCurrentIndex(0);
    };

    updateVisibility(typeBox->currentText());
    connect(typeBox, &QComboBox::currentTextChanged, updateVisibility);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) return;

    QString type    = typeBox->currentText();
    double  qty     = quantityEdit->text().replace(',', '.').toDouble();
    QString fromTxt = fromCombo->currentText().trimmed();
    QString toTxt   = toCombo->currentText().trimmed();

    // --- Валидация ---
    if (qty <= 0) {
        QMessageBox::warning(this, "Ошибка", "Количество должно быть больше 0");
        return;
    }

    QVariant rawId  = rawCombo->currentData();
    QVariant prodId = prodCombo->currentData();

    bool needRaw  = (type == "Приход сырья" || type == "Расход сырья" || type == "Перемещение");
    bool needProd = (type == "Выпуск продукции" || type == "Отгрузка продукции");

    if (needRaw && !rawId.isValid()) {
        QMessageBox::warning(this, "Ошибка",
                             "Выберите партию сырья для операции «" + type + "»");
        return;
    }
    if (needProd && !prodId.isValid()) {
        QMessageBox::warning(this, "Ошибка",
                             "Выберите партию продукции для операции «" + type + "»");
        return;
    }

    // --- INSERT ---
    QSqlQuery ins(DBManager::instance().database());
    ins.prepare("INSERT INTO public.\"История_перемещений\" "
                "(\"тип_операции\", \"партия_сырья_ид\", \"партия_продукции_ид\", "
                "\"количество\", \"откуда\", \"куда\", \"пользователь_ид\", \"комментарий\") "
                "VALUES (:type, :raw, :prod, :qty, :from, :to, :user, :comment)");
    ins.bindValue(":type",    type);
    ins.bindValue(":raw",     needRaw  ? rawId  : QVariant(QMetaType(QMetaType::Int)));
    ins.bindValue(":prod",    needProd ? prodId : QVariant(QMetaType(QMetaType::Int)));
    ins.bindValue(":qty",     qty);
    ins.bindValue(":from",    fromTxt.isEmpty() ? QVariant(QMetaType(QMetaType::QString)) : fromTxt);
    ins.bindValue(":to",      toTxt.isEmpty()   ? QVariant(QMetaType(QMetaType::QString)) : toTxt);
    ins.bindValue(":user",    currentUserId);
    ins.bindValue(":comment", commentEdit->toPlainText());

    if (!ins.exec()) {
        QMessageBox::critical(this, "Ошибка",
                              "Не удалось добавить перемещение:\n" + ins.lastError().text());
    } else {
        refreshModels();
        QMessageBox::information(this, "Успех", "Перемещение добавлено");
    }
}

void MainWindow::refreshModels()
{
    modelRaw->select();
    modelProd->select();
    modelHistory->select();

    // Явно обновляем представления
    viewRaw->reset();
    viewProd->reset();
    viewHistory->reset();

    viewRaw->resizeColumnsToContents();
    viewProd->resizeColumnsToContents();
    viewHistory->resizeColumnsToContents();
}
