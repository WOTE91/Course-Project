#pragma once
#include "City.h"
#include <QDialog>
#include <QTableWidget>
namespace Ui { class Manager; }
class Manager: public QDialog
{
    Q_OBJECT
    Ui::Manager* ui;
    QList<QTableWidget*> tables;
    QTableWidget* current() const;
    void append(int tab,QStringList values);
    void renamed(QTableWidgetItem* item);
    void refresh();
    QStringList serialize();
    bool dirty=false;
public:
    Manager(const City& city,QWidget* parent=nullptr);
    ~Manager();
    void reject() override;
private slots:
    void on_add_clicked();
    void on_edit_clicked();
    void on_remove_clicked();
    void on_save_clicked();
    void on_filter_textChanged(const QString&);
};
