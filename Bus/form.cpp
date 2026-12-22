#include "form.h"
#include "manager.h"
void Form::on_manage_clicked()
{
    Manager dialog(city,this);
    if(dialog.exec()==QDialog::Accepted) load();
}
#include "generator.h"
#include "ui_form.h"
#include <QtWidgets>

class MapView : public QGraphicsView
{
public:
    using QGraphicsView::QGraphicsView;
    bool route=false;

protected:
    void wheelEvent(QWheelEvent* e) override
    {
        int delta=e->angleDelta().y();
        if(!delta) delta=e->pixelDelta().y();
        if(!delta || sceneRect().isEmpty()) return;
        double current=transform().m11();
        double minimum=qMin((viewport()->width()-4)/sceneRect().width(),
                            (viewport()->height()-4)/sceneRect().height());
        double target=qBound(qMax(0.001,minimum),current*qPow(1.25,delta/120.0),qMax(4.0,minimum));
        scale(target/current,target/current);
        e->accept();
    }

    void mouseDoubleClickEvent(QMouseEvent* e) override
    {
        if(e->button()==Qt::LeftButton) fitInView(sceneRect(),Qt::KeepAspectRatio);
        else QGraphicsView::mouseDoubleClickEvent(e);
    }

    // 在屏幕坐标系内画标签，给已经显示的地名留出空间。
    void drawForeground(QPainter* painter,const QRectF&) override
    {
        if(!route && transform().m11()<0.6) return;
        painter->save();
        painter->resetTransform();
        QRegion used;
        for(auto item:items()){
            QString name=item->toolTip();
            if(name.isEmpty()) continue;
            QPoint pos=mapFromScene(item->scenePos());
            QRect box= painter->fontMetrics().boundingRect(name).adjusted(-6,-3,6,3);
            box.moveTopLeft(pos+QPoint(7,-box.height()/2));
            if(!viewport()->rect().contains(box) || used.intersects(box)) continue;
            used+=box.adjusted(-3,-2,3,2);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(255,255,255,235));
            painter->drawRoundedRect(box,5,5);
            painter->setPen(QColor("#15365b"));
            painter->drawText(box,Qt::AlignCenter,name);
        }
        painter->restore();
    }
};

static QString defaultFolder()
{
    QDir app(QCoreApplication::applicationDirPath());
    if(app.exists("places.txt")) return app.absolutePath();
    QDir source=QFileInfo(QString::fromUtf8(__FILE__)).absoluteDir();
    if(source.exists("places.txt")) return source.absolutePath();
    return QDir::currentPath();
}

Form::Form():ui(new Ui::Form)
{
    QDir::setCurrent(defaultFolder());
    ui->setupUi(this);
    view=new MapView(&scene);
    view->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    view->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    view->setToolTip("滚轮缩放 · 按住左键拖动 · 双击恢复全图");
    ui->mapLayout->addWidget(view);
    QString image=QDir::current().absoluteFilePath("Shenyang.png");
    QPixmap pix(image);
    if(pix.isNull()) QMessageBox::warning(this,"地图加载失败",image);
    base=scene.addPixmap(pix);
    base->setTransformationMode(Qt::SmoothTransformation);
    view->setSceneRect(base->boundingRect());
    QTimer::singleShot(0,this,[this]{view->fitInView(base,Qt::KeepAspectRatio);});
    view->setDragMode(QGraphicsView::ScrollHandDrag);
    view->setRenderHint(QPainter::Antialiasing);
    ui->viaLayout->setAlignment(Qt::AlignTop);
    // Designer 自动连接 on_控件名_信号名。其余按钮在这里手动连接。
    for(int i=0;i<5;i++)
        connect(findChild<QPushButton*>("nav"+QString::number(i)),&QPushButton::clicked,this,[this,i]{
            ui->pages->setCurrentIndex(i);
            if(i==1) view->fitInView(base,Qt::KeepAspectRatio);
        });
    connect(ui->back,&QPushButton::clicked,this,[this]{ui->pages->setCurrentIndex(0);});
    connect(ui->openDir,&QPushButton::clicked,this,[]{QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::currentPath()));});
    auto pick=[this](int k){
        auto item=ui->hits->currentItem();
        if(!item)return;
        int id=city.getID(item->text().toStdString());
        if(k==1)addPoint(id);
        else (k==0?ui->startBox:ui->endBox)->setCurrentIndex(id);
    };
    connect(ui->setStart,&QPushButton::clicked,this,[pick]{pick(0);});
    connect(ui->setVia,&QPushButton::clicked,this,[pick]{pick(1);});
    connect(ui->setEnd,&QPushButton::clicked,this,[pick]{pick(2);});
    connect(ui->hits,&QListWidget::itemDoubleClicked,this,[pick]{pick(1);});
    connect(ui->star,&QPushButton::clicked,this,[this]{
        auto s=ui->endBox->currentText();
        if(!s.isEmpty() && ui->favorites->findItems(s,Qt::MatchExactly).isEmpty())ui->favorites->addItem(s);
    });
    connect(ui->favorites,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem* item){
        ui->endBox->setCurrentText(item->text());ui->pages->setCurrentIndex(0);
    });
    ui->history->addItems(QSettings().value("history").toStringList());
    ui->history->setWordWrap(true);
    ui->lines->setWordWrap(true);
    ui->fileInfo->setText("修改程序旁的 UTF-8 文本并保存，再点重新读取。\nplaces.txt  地点名 X Y 类型（0 地点，1 站）\nbus.txt  线路号 站数 站名序列 区间时间 票价\nwalk.txt  地点名 站名 分钟（可选）");
    ui->startBox->clear();ui->endBox->clear();ui->hits->clear();
    load();

}
Form::~Form(){delete ui;}

bool Form::load()
{
    City tmp;
    int bad=-1;
    if(!tmp.readPlace("places.txt")) bad=0;
    else if(!tmp.readLines("bus.txt")) bad=1;
    else if(QFile::exists("walk.txt")&&!tmp.readWalk("walk.txt")) bad=2;
    if(bad>=0){
        QFile file(files[bad]);
        QString reason=file.open(QIODevice::ReadOnly) ? QStringLiteral("格式或站名有误") : file.errorString();
        QMessageBox::warning(this,"读取失败",QFileInfo(file).absoluteFilePath()+"\n"+reason+"，未替换数据");
        return false;
    }
    city=std::move(tmp);
    int count=0,low=0;
    for(auto& p:city.all())if(p.stationID==-1){
        ++count;
        if(city.coverage(p.id)<6)++low;
    }
    ui->fileInfo->setText(QString("公交模拟数据 · %1 个地点 · %2 条公交线 · 不足六路 %3 处\n当前目录 %4\n随机生成会保留普通地点，重新生成车站、站序、时间及票价。").arg(count).arg(city.buses().size()).arg(low).arg(QDir::currentPath()));
    for(auto b:via) delete b->parentWidget();
    via.clear();names.clear();ui->lines->clear();ui->favorites->clear();
    for(auto& p:city.all())names<<QString::fromStdString(p.name);
    for(auto b:{ui->startBox,ui->endBox}){b->clear();b->addItems(names);}
    ui->endBox->setCurrentIndex(names.indexOf("沈阳故宫")>=0?names.indexOf("沈阳故宫"):names.size()-1);
    ui->startBox->setCurrentIndex(qMax(0,names.indexOf("太原街")));
    for(auto& line:city.buses()){
        QStringList stops;
        for(int u:line.station)stops<<names[u];
        ui->lines->addItem(QString("%1路   %2元\n").arg(line.busID).arg(line.price)+stops.join(" → "));
    }
    ui->query->clear();on_query_textChanged("");draw({});
    return true;
}
void Form::on_reload_clicked()
{
    if(load())ui->pages->setCurrentIndex(0);
}
void Form::on_query_textChanged(const QString& text)
{
    ui->hits->clear();
    if(text.trimmed().isEmpty())ui->hits->addItems(names);
    else for(auto& s:city.search(text.trimmed().toStdString()))
        ui->hits->addItem(QString::fromStdString(s));
    ui->hits->setCurrentRow(0);
}
void Form::on_addVia_clicked(){addPoint(-1);}
void Form::addPoint(int id)
{
    if(via.size()>=13 || names.isEmpty())return;
    auto row=new QWidget;
    auto layout=new QHBoxLayout(row);
    auto box=new QComboBox;
    box->addItems(names);
    box->setPlaceholderText("请选择途经点");
    box->setCurrentIndex(id);
    auto del=new QPushButton("删除");
    layout->setContentsMargins(0,0,0,0);
    layout->addWidget(box,1);
    auto stay=new QSpinBox;
    stay->setRange(0,1440);
    stay->setSuffix(" 分钟");
    stay->setToolTip("在此途经点游览的时间");
    layout->addWidget(stay);
    layout->addWidget(del);
    ui->viaLayout->addWidget(row);
    via<<box;
    connect(del,&QPushButton::clicked,this,[this,box,row]{
        via.removeOne(box);row->deleteLater();
    });
}
void Form::on_planButton_clicked()
{
    std::vector<int> ids{ui->startBox->currentIndex()};
    for(auto box:via) ids.push_back(box->currentIndex());
    ids.push_back(ui->endBox->currentIndex());
    QSet<int> seen;
    for(int id:ids){
        if(id<0 || seen.contains(id)){
            QMessageBox::information(this,"提示","请选择完整且不重复的地点");return;
        }
        seen.insert(id);
    }
    // 下拉框顺序与 Type 枚举顺序不同。
    int modes[]={TIME,PRICE,TRANSFER};
    QMap<int,int> stay;
    int visit=0;
    for(auto box:via){
        int t=box->parentWidget()->findChild<QSpinBox*>()->value();
        stay[box->currentIndex()]=t;
        visit+=t;
    }
    int budget=ui->budget->value(),limit=ui->minutes->value();
    int mode=modes[ui->modeBox->currentIndex()];
    auto fits=[&](const Plan& a){
        return a.success && (!budget || a.price<=budget) && (!limit || a.time+visit<=limit);
    };
    Plan p=city.solve(ids,mode,ui->optimize->isChecked());
    bool fallback=p.success && !fits(p);
    if(fallback){
        Plan best;
        for(int k:modes)if(k!=mode){
            Plan candidate=city.solve(ids,k,ui->optimize->isChecked());
            if(!fits(candidate)) continue;
            if(!best.success || cmp(mode)({0,best.price,best.time,best.transfer,-1},
                {0,candidate.price,candidate.time,candidate.transfer,-1}))best=candidate;
        }
        if(!best.success){
            QMessageBox::information(this,"方案超限",QString("首选方案车费 %1 元，交通 %2 分钟，游览 %3 分钟。三种候选方案均超限，请调整条件。").arg(p.price).arg(p.time).arg(visit));
            return;
        }
        p=best;
    }
    if(!p.success){QMessageBox::warning(this,"规划失败","存在不可达地点");return;}
    QString summary;
    summary=QString("全程 %1 分钟（交通 %2，游览 %3）\n车费 %4 元，换乘 %5 次").arg(p.time+visit).arg(p.time).arg(visit).arg(p.price).arg(p.transfer);
    if(fallback)summary.prepend("首选超限，已切换到符合限制的候选路线\n");
    QStringList order{names[ids.front()]},details;
    for(auto& path:p.path){
        QStringList steps{names[path.front()]};
        for(size_t i=1;i<path.size();i++){
            auto a=city.node(path[i-1]),b=city.node(path[i]);
            if(a.busID<=0 && b.busID>0)steps<<QString("乘 %1 路").arg(b.busID);
            else if(b.busID<=0)steps<<(a.busID>0?"下车至":"步行至")+names[b.id];
        }
        if(stay.value(path.back()))steps<<QString("游览 %1 分钟").arg(stay[path.back()]);
        order<<names[path.back()];details<<steps.join(" → ");
    }
    auto line=order.join(" → ");
    ui->detail->setPlainText(summary+"\n\n"+line+"\n\n"+details.join("\n\n"));
    ui->history->insertItem(0,line+"\n"+summary);saveHistory();
    draw(p.path);ui->pages->setCurrentWidget(ui->resultPage);
}
void Form::draw(const std::vector<std::vector<int>>& paths)
{
    // 保留底图，删除上一次的折线、圆点和文字。
    QSet<int> visible;
    for(auto item:scene.items())if(item!=base)delete item;
    QRectF area;
    for(auto& path:paths)for(size_t i=1;i<path.size();i++){
        auto a=city.node(path[i-1]),b=city.node(path[i]);
        // 图节点通过 Station.id 映射回图片中的实际坐标。上下车不移动。
        visible<<a.id<<b.id;
        if(a.id==b.id)continue;
        auto p=city.all()[a.id],q=city.all()[b.id];
        QPen pen(Qt::darkGray,5,Qt::DashLine);
        if(a.busID>0)pen=QPen(QColor::fromHsv((a.busID%360)*137%360,200,210),8);
        auto item=scene.addLine(p.x,p.y,q.x,q.y,pen);
        area|=item->boundingRect();
    }
    for(auto& p:city.all()){
        if(!paths.empty() && !visible.contains(p.id))continue;
        if(paths.empty() && p.stationID!=-1)continue;
        auto dot=scene.addEllipse(-4,-4,8,8,QPen(Qt::white,1.5),QBrush(QColor("#2165ec")));
        dot->setPos(p.x,p.y);
        dot->setFlag(QGraphicsItem::ItemIgnoresTransformations);
        dot->setToolTip(names[p.id]);
    }
    static_cast<MapView*>(view)->route=!paths.empty();
    if(!paths.empty())view->fitInView(area.adjusted(-110,-100,110,100),Qt::KeepAspectRatio);
}
void Form::saveHistory()
{
    if(qApp->arguments().contains("--test"))return;
    QStringList rows;
    for(int i=0;i<ui->history->count();i++)rows<<ui->history->item(i)->text();
    QSettings().setValue("history",rows);
}
void Form::on_deleteOne_clicked()
{
    delete ui->history->takeItem(ui->history->currentRow());saveHistory();
}
void Form::on_clearAll_clicked()
{
    ui->history->clear();saveHistory();
}

void Form::useFolder(QString dir)
{
    if(dir.isEmpty()) return;
    QString old=QDir::currentPath();
    if(!QDir::setCurrent(dir)) return;
    if(!load())
    {
        QDir::setCurrent(old);
        return;
    }
    ui->pages->setCurrentIndex(0);
}
void Form::on_randomData_clicked()
{
    QString parent=QFileDialog::getExistingDirectory(this,"选择随机数据的保存位置");
    if(parent.isEmpty()) return;

    QTemporaryDir folder(parent+"/Bus-XXXXXX");
    if(!folder.isValid() || !generateFiles(city,folder.path(),QRandomGenerator::global()->generate())){
        QMessageBox::warning(this,
                             "生成失败",
                             "请检查目录权限及普通地点数量");
        return;
    }
    folder.setAutoRemove(false);
    useFolder(folder.path());
}
void Form::on_importData_clicked()
{
    useFolder(QFileDialog::getExistingDirectory(this,
                                                "选择放有三个 txt 文件的文件夹"
                                                ));
}
void Form::on_restore_clicked()
{
    useFolder(defaultFolder());
}