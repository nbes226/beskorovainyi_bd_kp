#include "addeditdialog.h"
#include "dbmanager.h"
#include <QFormLayout>
#include <QLineEdit>
#include <QDateEdit>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QSqlRecord>

AddEditDialog::AddEditDialog(const QString &tableName, int id, QWidget *parent)
    : QDialog(parent), table(tableName)
{
    setWindowTitle((id == -1 ? "Добавление" : "Редактирование") + tableName);
    model = new QSqlTableModel(this, DBManager::instance().database());
    model->setTable("public.\"" + tableName + "\"");
    model->select();

    mapper = new QDataWidgetMapper(this);
    mapper->setModel(model);
    mapper->setSubmitPolicy(QDataWidgetMapper::ManualSubmit);

    QFormLayout *form = new QFormLayout(this);

    if (tableName == "Партии_сырья") {
        QLineEdit *num = new QLineEdit; form->addRow("Номер партии:", num);
        QLineEdit *mat = new QLineEdit; form->addRow("Материал:", mat);
        QLineEdit *sup = new QLineEdit; form->addRow("Поставщик:", sup);
        QDateEdit *prodDate = new QDateEdit; prodDate->setCalendarPopup(true); form->addRow("Дата производства:", prodDate);
        QDateEdit *expDate = new QDateEdit; expDate->setCalendarPopup(true); form->addRow("Срок годности:", expDate);
        QLineEdit *sn = new QLineEdit; form->addRow("Серийный номер:", sn);
        QLineEdit *qty = new QLineEdit; form->addRow("Количество:", qty);
        QComboBox *unit = new QComboBox; unit->addItems({"кг", "шт", "л", "м"}); form->addRow("Ед. изм.:", unit);
        QComboBox *status = new QComboBox; status->addItems({"Принята", "Частично израсходована", "Списана"}); form->addRow("Статус:", status);

        mapper->addMapping(num, model->fieldIndex("номер_партии"));
        mapper->addMapping(mat, model->fieldIndex("материал"));
        mapper->addMapping(sup, model->fieldIndex("поставщик"));
        mapper->addMapping(prodDate, model->fieldIndex("дата_производства"));
        mapper->addMapping(expDate, model->fieldIndex("срок_годности"));
        mapper->addMapping(sn, model->fieldIndex("серийный_номер"));
        mapper->addMapping(qty, model->fieldIndex("количество"));
        mapper->addMapping(unit, model->fieldIndex("единица_измерения"));
        mapper->addMapping(status, model->fieldIndex("статус"));
    }
    else if (tableName == "Партии_продукции") {
        QLineEdit *num = new QLineEdit; form->addRow("Номер партии:", num);
        QLineEdit *name = new QLineEdit; form->addRow("Наименование продукции:", name);
        QDateEdit *prodDate = new QDateEdit; prodDate->setCalendarPopup(true); form->addRow("Дата производства:", prodDate);
        QDateEdit *expDate = new QDateEdit; expDate->setCalendarPopup(true); form->addRow("Срок годности:", expDate);
        QLineEdit *sn = new QLineEdit; form->addRow("Серийный номер:", sn);
        QLineEdit *qty = new QLineEdit; form->addRow("Количество:", qty);
        QComboBox *unit = new QComboBox; unit->addItems({"шт", "кг", "уп"}); form->addRow("Ед. изм.:", unit);
        QComboBox *status = new QComboBox; status->addItems({"Готова", "Отгружена", "Частично отгружена"}); form->addRow("Статус:", status);

        mapper->addMapping(num, model->fieldIndex("номер_партии"));
        mapper->addMapping(name, model->fieldIndex("наименование_продукции"));
        mapper->addMapping(prodDate, model->fieldIndex("дата_производства"));
        mapper->addMapping(expDate, model->fieldIndex("срок_годности"));
        mapper->addMapping(sn, model->fieldIndex("серийный_номер"));
        mapper->addMapping(qty, model->fieldIndex("количество"));
        mapper->addMapping(unit, model->fieldIndex("единица_измерения"));
        mapper->addMapping(status, model->fieldIndex("статус"));
    }

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &AddEditDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    if (id != -1) {
        for (int i = 0; i < model->rowCount(); ++i) {
            int curId = model->record(i).value(0).toInt();
            if (curId == id) {
                mapper->setCurrentIndex(i);
                break;
            }
        }
    } else {
        mapper->toFirst(); // пустая запись
        model->insertRow(0);
        mapper->setCurrentIndex(0);
    }
}

AddEditDialog::~AddEditDialog() {}

void AddEditDialog::save()
{
    if (!mapper->submit()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить данные: " + model->lastError().text());
        return;
    }
    if (model->submitAll()) {
        accept();
    } else {
        QMessageBox::warning(this, "Ошибка", "Ошибка базы данных: " + model->lastError().text());
        model->revertAll();
    }
}
