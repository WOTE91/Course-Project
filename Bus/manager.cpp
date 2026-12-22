#include "manager.h"
#include "ui_manager.h"
#include <QtWidgets>

Manager::Manager(const City& city,QWidget* parent):QDialog(parent),ui(new Ui::Manager)
{
    ui->setupUi(this);
    tables={ui->table0,ui->table1,ui->table2,ui->table3};
    for(auto& p:city.all()){
        QString name=QString::fromStdString(p.name);
        append(p.stationID==-1?0:1,{name,QString::number(p.x),QString::number(p.y)});
        for(auto [u,t]:city.walks()[p.id])
            append(3,{name,QString::fromStdString(city.getName(u)),QString::number(t)});
    }
    for(auto& line:city.buses()){
        QStringList stops,times;
        for(int i:line.station) stops<<QString::fromStdString(city.getName(i));
        for(int t:line.time)times<<QString::number(t);
        append(2,{QString::number(line.busID),QString::number(line.price),stops.join(" "),times.join(" ")});
    }
    for(auto t:tables){
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        t->verticalHeader()->setDefaultSectionSize(36);
        connect(t,&QTableWidget::itemChanged,this,&Manager::renamed);
    }
    ui->table2->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    for(int i:{0,1}){
        ui->table2->horizontalHeader()->setSectionResizeMode(i,QHeaderView::Fixed);
        ui->table2->setColumnWidth(i,95);
    }
    connect(ui->cancel,&QPushButton::clicked,this,&Manager::reject);
    connect(ui->tabs,&QTabWidget::currentChanged,this,[this]{ui->filter->clear();refresh();});
    refresh();
}
Manager::~Manager(){ delete ui; }
void Manager::reject()
{
    if(!dirty || QMessageBox::question(this,"取消编辑","放弃本次未保存的修改？")==QMessageBox::Yes)
        QDialog::reject();
}
QTableWidget* Manager::current() const {return tables[ui->tabs->currentIndex()];}
void Manager::append(int tab,QStringList values)
{
    auto t=tables[tab];
    QSignalBlocker guard(t);
    int row=t->rowCount();
    t->insertRow(row);
    for(int i=0;i<t->columnCount();i++){
        auto cell=new QTableWidgetItem(values.value(i));
        cell->setData(Qt::UserRole,cell->text());
        t->setItem(row,i,cell);
    }
}
void Manager::refresh()
{
    QStringList tips={"地点名称不可重复。X、Y 为地图像素坐标，双击单元格修改。",
        "站点改名会同步更新公交线路与步行接入。删除前请先移除关联。",
        "按行车顺序输入站名，空格分隔。三个站填写两个区间时间，如 5 10。站数自动计算。",
        "填写地点、公交站和步行分钟数。未指定接入站时自动选择附近车站。"};
    ui->hint->setText(tips[ui->tabs->currentIndex()]);
    on_filter_textChanged(ui->filter->text());
}
void Manager::on_filter_textChanged(const QString& text)
{
    auto t=current();
    int count=0;
    for(int i=0;i<t->rowCount();i++){
        bool show=text.isEmpty();
        for(int j=0;j<t->columnCount()&&!show;j++)
            show=t->item(i,j)->text().contains(text.trimmed(),Qt::CaseInsensitive);
        t->setRowHidden(i,!show);
        count+=show;
    }
    ui->count->setText(QString("显示 %1 / %2 条    %3").arg(count).arg(t->rowCount()).arg(dirty?"有未保存修改":""));
}
void Manager::on_add_clicked()
{
    ui->filter->clear();
    int k=ui->tabs->currentIndex();
    append(k,k<2?QStringList{"","2700","2160"}:QStringList{});
    dirty=true;
    auto t=current();
    refresh();
    t->setCurrentCell(t->rowCount()-1,0);
    t->scrollToBottom();
    on_edit_clicked();
}
void Manager::on_edit_clicked()
{
    auto t=current();
    if(t->currentRow()>=0 && !t->isRowHidden(t->currentRow())) t->editItem(t->currentItem());
}
void Manager::renamed(QTableWidgetItem* item)
{
    auto t=item->tableWidget();
    int k=tables.indexOf(t);
    if(k<2 && item->column()==0){
        QString old=item->data(Qt::UserRole).toString(),name=item->text().trimmed();
        QSignalBlocker guard(t);
        bool invalid=name.isEmpty()||name.contains(QRegularExpression("\\s"));
        for(int j:{0,1})for(int r=0;r<tables[j]->rowCount();r++){
            auto a=tables[j]->item(r,0);
            if(a!=item && a->text()==name) invalid=true;
        }
        if(invalid){item->setText(old);ui->hint->setText("名称不能为空、重复或包含空格。");return;}
        item->setText(name);
        item->setData(Qt::UserRole,name);
        if(!old.isEmpty()){
            for(int r=0;r<ui->table3->rowCount();r++){
                auto a=ui->table3->item(r,k);
                if(a->text().trimmed()==old)a->setText(name);
            }
            if(k==1)for(int r=0;r<ui->table2->rowCount();r++){
                auto a=ui->table2->item(r,2);
                auto list=a->text().simplified().split(' ');
                if(list.contains(old)){for(auto& s:list)if(s==old)s=name;a->setText(list.join(" "));}
            }
        }
    }
    dirty=true;
    refresh();
}
void Manager::on_remove_clicked()
{
    auto t=current();
    int r=t->currentRow(),k=ui->tabs->currentIndex();
    if(r<0||t->isRowHidden(r))return;
    auto name=t->item(r,0)->text();
    if(k<2&&!name.isEmpty()){
        for(int i=0;i<ui->table3->rowCount();i++)
            if(ui->table3->item(i,k)->text().trimmed()==name){
                ui->hint->setText("请先删除步行接入表中的关联记录");return;
            }
        if(k==1)for(int i=0;i<ui->table2->rowCount();i++)
            if(ui->table2->item(i,2)->text().simplified().split(' ').contains(name)){
                ui->hint->setText("请先修改引用该站的 "+ui->table2->item(i,0)->text()+" 路");return;
            }
    }
    if(QMessageBox::question(this,"确认删除","删除选中行？保存后写入文件。")!=QMessageBox::Yes)return;
    t->removeRow(r);dirty=true;refresh();
}
QStringList Manager::serialize()
{
    QStringList data{"","",""};
    QSet<QString> keys,places,stops;
    for(int k=0;k<4;k++){
        auto t=tables[k];
        if(k==2)keys.clear();
        for(int r=0;r<t->rowCount();r++){
            auto get=[&](int j){return t->item(r,j)->text().simplified();};
            auto fail=[&](QString msg){
                ui->tabs->setCurrentIndex(k);ui->filter->clear();t->setCurrentCell(r,0);
                ui->hint->setText(QString("第 %1 行  ").arg(r+1)+msg);
                return QStringList{};
            };
            auto valid=[](QString s,int lo,int hi){
                bool ok;int v=s.toInt(&ok);return ok&&v>=lo&&v<=hi;
            };
            QString a=get(0),b=get(1),c=get(2);
            if(k<2){
                if(a.isEmpty()||a.contains(' ')||keys.contains(a)||!valid(b,0,5399)||!valid(c,0,4319))
                    return fail("检查名称与坐标范围 0~5399、0~4319");
                keys.insert(a);(k?stops:places).insert(a);
                data[0]+=a+" "+b+" "+c+" "+QString::number(k)+"\n";
            }else if(k==2){
                auto seq=c.split(' '),times=get(3).split(' ');
                if(!valid(a,1,999999)||keys.contains(QString::number(a.toInt()))||!valid(b,0,9999))
                    return fail("线路号需为不重复的正整数，票价为非负整数");
                keys.insert(QString::number(a.toInt()));
                if(seq.size()<2 || times.size()!=seq.size()-1)return fail("时间个数应为站数减一");
                for(auto name:seq)if(!stops.contains(name))return fail("公交站不存在 "+name);
                for(auto time:times)if(!valid(time,1,1440))return fail("区间分钟应在 1~1440");
                data[1]+=a+" "+QString::number(seq.size())+" "+c+" "+get(3)+" "+b+"\n";
            }else{
                if(!places.contains(a)||!stops.contains(b)||!valid(c,0,1440)||keys.contains(a+" "+b))
                    return fail("检查地点、站名、时间及重复接入");
                keys.insert(a+" "+b);
                data[2]+=a+" "+b+" "+c+"\n";
            }
        }
    }
    if(stops.isEmpty()||data[1].isEmpty()){ui->hint->setText("请至少保留车站和一条公交线路");return {};}
    return data;
}
void Manager::on_save_clicked()
{
    auto data=serialize();
    if(data.isEmpty()) return;
    QStringList files
    {
        "places.txt",
        "bus.txt",
        "walk.txt"
    };
    QString backup = "backup-"+QUuid::createUuid().toString(QUuid::Id128);
    if(!QDir().mkdir(backup)){ui->hint->setText("不能创建备份，请检查写入权限");return;}
    for(auto f:files)if(QFile::exists(f)&&!QFile::copy(f,backup+"/"+f)){
        ui->hint->setText("备份失败，未写入");return;
    }
    for(int i=0;i<3;i++)
    {
        QSaveFile out(QFileInfo(files[i]).absoluteFilePath());
        auto bytes=data[i].toUtf8();
        if(!out.open(QIODevice::WriteOnly)||out.write(bytes)!=bytes.size()||!out.commit())
        {
            for(int j=0;j<i;j++)
            {
                QFile src(backup+"/"+files[j]);
                QSaveFile dst(files[j]);
                if(src.open(QIODevice::ReadOnly)&&dst.open(QIODevice::WriteOnly))
                {
                    if(dst.write(src.readAll())==src.size())dst.commit();
                }
            }
            ui->hint->setText("保存失败，请检查原始备份 "+backup+out.errorString()+files[i]);return;
        }
    }
    accept();
}


