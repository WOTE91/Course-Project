#pragma once
#include "City.h"
#include <QtCore>
// 每轮沿一个方向分区，区内沿垂直方向排列车站，相邻区共用一个换乘站。
inline bool generateFiles(const City& city, QString dir, quint32 seed)
{
    QRandomGenerator rng(seed);
    QFile places(dir+"/places.txt"),bus(dir+"/bus.txt"),walk(dir+"/walk.txt");
    for(auto f:{&places,&bus,&walk})
        if(!f->open(QIODevice::WriteOnly|QIODevice::NewOnly))return false;
    QTextStream p(&places),b(&bus),w(&walk);
    QStringList names;
    QVector<QPoint> points;
    for(const Place& a:city.all())if(a.stationID==-1)
    {
        names<<QString::fromStdString(a.name);
        points<<QPoint(a.x,a.y);
        p<<names.last()<<" "<<a.x<<" "<<a.y<<" 0\n";
    }
    int n=points.size();
    if(n<2)return false;
    QSet<QString> used(names.begin(),names.end());
    QVector<int> ids;
    for(int i=0;i<n;i++)
    {
        QString stop=names[i]+"站";
        while(used.contains(stop))stop+="东";
        used.insert(stop);
        int dx=rng.bounded(16,53)*(points[i].x()>2700?-1:1);
        int dy=rng.bounded(-25,26);
        points[i]+=QPoint(dx,dy);
        p<<stop<<" "<<points[i].x()<<" "<<points[i].y()<<" 1\n";
        w<<names[i]<<" "<<stop<<" "<<int(ceil(std::hypot(dx,dy)/15.0))<<"\n";
        names[i]=stop;
        ids<<i;
    }
    int number=1001;
    for(int round=0;round<6;round++)
    {
        double angle=(round+rng.generateDouble()*0.5)*3.14159265/6;
        auto sortBy=[&](QVector<int>& list,double x,double y){
            auto project=[&](int i){return points[i].x()*x+points[i].y()*y;};
            std::sort(list.begin(),list.end(),[&](int i,int j){return project(i)<project(j);});
        };
        sortBy(ids,cos(angle),sin(angle));
        int last=-1;
        for(int i=0;i<n;i+=15)
        {
            auto line=ids.mid(i,15);
            sortBy(line,-sin(angle),cos(angle));
            if((i/15)%2)std::reverse(line.begin(),line.end());
            if(last!=-1)line.prepend(last);
            last=line.last();
            b<<number++<<" "<<line.size();
            for(int u:line)b<<" "<<names[u];
            for(int j=1;j<line.size();j++)
            {
                auto delta=points[line[j]]-points[line[j-1]];
                b<<" "<<int(ceil(std::hypot(delta.x(),delta.y())/60))+rng.bounded(1,4);
            }
            b<<" "<<rng.bounded(1,4)<<"\n";
        }
    }
    p.flush();b.flush();w.flush();
    return places.flush()&&bus.flush()&&walk.flush();
}
