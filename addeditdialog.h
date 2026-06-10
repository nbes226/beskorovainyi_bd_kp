#ifndef ADDEDITDIALOG_H
#define ADDEDITDIALOG_H

#include <QDialog>
#include <QSqlTableModel>
#include <QDataWidgetMapper>

class AddEditDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddEditDialog(const QString &tableName, int id, QWidget *parent = nullptr);
    ~AddEditDialog();

private slots:
    void save();

private:
    QSqlTableModel *model;
    QDataWidgetMapper *mapper;
    QString table;
};

#endif // ADDEDITDIALOG_H
