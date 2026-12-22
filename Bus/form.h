#pragma once
#include "City.h"
#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QComboBox>
namespace Ui { class Form; }
class Form : public QWidget
{
    Q_OBJECT
    Ui::Form *ui;
    City city;
    QStringList names;
    QList<QComboBox*> via;
    QGraphicsScene scene;
    QGraphicsView *view;
    QGraphicsPixmapItem *base;
    QStringList files{"places.txt","bus.txt","walk.txt"};
    bool load();
    void useFolder(QString dir);
    void addPoint(int id);
    void draw(const std::vector<std::vector<int>>& path);
    void saveHistory();
public:
    Form();
    ~Form();
private slots:
    void on_manage_clicked();
    void on_randomData_clicked();
    void on_importData_clicked();
    void on_restore_clicked();
    void on_query_textChanged(const QString& text);
    void on_addVia_clicked();
    void on_planButton_clicked();
    void on_deleteOne_clicked();
    void on_clearAll_clicked();
    void on_reload_clicked();
};
