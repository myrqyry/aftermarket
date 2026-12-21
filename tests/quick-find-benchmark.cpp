#include "quick-find.h"
#include "plugin-theme-icons.h"
#include "plugin-theme-fixture.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QTemporaryDir>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace {
double elapsedMs(const QElapsedTimer &timer){return timer.nsecsElapsed()/1e6;}
double percentile(std::vector<double> values,double percentile){
    if(values.empty())return 0;
    std::sort(values.begin(),values.end());
    const size_t index=size_t(std::ceil(percentile*values.size()))-1;
    return values[std::min(index,values.size()-1)];
}
QList<augment::QuickFindEntry> catalog(int sources,int filters){
    QList<augment::QuickFindEntry> all;
    for(int i=0;i<sources;++i){
        augment::QuickFindEntry e;
        e.kind=augment::QuickFindEntry::Source;
        e.id=QString("source-%1").arg(i);
        e.name=QString("Studio Source %1").arg(i);
        e.type=(i%4==0)?"browser_source":(i%4==1)?"source-clone":(i%4==2)?"game_capture":"audio-monitor";
        e.typeName=(i%4==0)?"Browser":(i%4==1)?"Color Correction":(i%4==2)?"Game Capture":"Audio Monitor";
        e.detail=QString("/home/user/videos/clip-%1.mp4").arg(i);
        e.location=QString("Scene %1").arg(i%40);
        e.sceneId=QString("scene-%1").arg(i%40);
        e.canvasIds=QStringList{"main"};
        e.canvasNames=QStringList{"Main"};
        e.mainCanvas=true;
        for(int p=0;p<2+(i%3);++p){
            augment::QuickFindPlacement placement;
            placement.rootId=QString("scene-%1").arg((i+p)%40);
            placement.parentId=placement.rootId;
            placement.itemId=1000+i*7+p;
            placement.key=placement.rootId+"/"+QString::number(placement.itemId)+":"+e.id;
            placement.path=QString("Scene %1 / Group %2 / Studio Source %3").arg((i+p)%40).arg(p).arg(i);
            placement.canvasId="main";placement.canvasName="Main";placement.mainCanvas=true;
            e.placements.append(placement);
        }
        all.append(e);
    }
    for(int i=0;i<filters;++i){
        augment::QuickFindEntry e;
        e.kind=augment::QuickFindEntry::Filter;
        e.id=QString("filter-%1").arg(i);
        e.ownerId=QString("source-%1").arg(i%sources);
        e.name=QString("Filter Pass %1").arg(i);
        e.type=(i%2==0)?"source_record_filter":"source-clone";
        e.typeName=(i%2==0)?"Color Correction":"Audio Monitor";
        e.location=QString("Studio Source %1").arg(i%sources);
        e.mainCanvas=true;
        augment::QuickFindPlacement placement;
        placement.rootId="scene-0";placement.parentId=e.ownerId;placement.itemId=5000+i;
        placement.key="scene-0/"+QString::number(placement.itemId)+":"+e.ownerId;
        placement.path="Scene 0 / Studio Source "+QString::number(i%sources);
        placement.canvasId="main";placement.canvasName="Main";placement.mainCanvas=true;
        e.placements.append(placement);
        all.append(e);
    }
    return all;
}
}

int main(int argc,char **argv){
    QApplication app(argc,argv);
    QTemporaryDir theme;
    if(!theme.isValid()||!writePluginThemeFixture(theme.path())){
        std::cerr<<"theme fixture failed\n";return 2;
    }
    const auto entries=catalog(1200,600);
    const QStringList queries{"s","so","sou","sour","sourc","source","source 1","studio","game","browser",
                              "clip-10","scene 0","scene 1","filter","pass 4","audio","monitor","st","fi","pa"};

    std::vector<double> searchTimes;
    for(int warm=0;warm<20;++warm)augment::QuickFind::search(entries,queries[warm%queries.size()]);
    for(int i=0;i<1000;++i){
        QElapsedTimer timer;timer.start();
        const auto result=augment::QuickFind::search(entries,queries[i%queries.size()],80);
        searchTimes.push_back(elapsedMs(timer));
        if(result.isEmpty()&&queries[i%queries.size()]=="source"){std::cerr<<"search returned no rows\n";return 3;}
    }

    QMainWindow main;
    augment::QuickFind palette(&main,[&]{return entries;},
        [](const augment::QuickFindEntry&,augment::QuickFind::Action){return false;});
    palette.open();
    auto *input=palette.findChild<QLineEdit*>("aftermarket-quick-find-input");
    auto *list=palette.findChild<QListWidget*>("aftermarket-quick-find-results");
    if(!input||!list){std::cerr<<"quick find widgets unavailable\n";return 4;}
    for(int i=0;i<5;++i)input->setText(queries[i]);
    std::vector<double> uiTimes;
    for(int i=0;i<100;++i){
        QElapsedTimer timer;timer.start();
        input->setText(queries[i%queries.size()]);
        uiTimes.push_back(elapsedMs(timer));
        if(list->count()==0){std::cerr<<"quick find produced no rows i="<<i<<" q="<<queries[i%queries.size()].toStdString()<<"\n";return 5;}
    }

    const augment::PluginThemeIcons icons;
    const auto glyph=icons.source("source-clone");
    QListWidget rows;
    auto bindRows=[&]{
        rows.clear();
        for(int i=0;i<80;++i)new QListWidgetItem(QString("row %1").arg(i),&rows);
        QElapsedTimer timer;timer.start();
        for(int i=0;i<80;++i)
            augment::PalettePluginIcons::bind(&rows,rows.model()->index(i,0),glyph);
        return elapsedMs(timer);
    };
    bindRows();
    std::vector<double> bindTimes;
    for(int i=0;i<20;++i)bindTimes.push_back(bindRows());

    auto report=[&](const char *name,const std::vector<double> &samples,double budget){
        const double p50=percentile(samples,.5),p95=percentile(samples,.95),p99=percentile(samples,.99);
        std::cout<<name<<": p50="<<p50<<"ms p95="<<p95<<"ms p99="<<p99<<"ms budget(p95)="<<budget<<"ms\n";
        return p95<=budget;
    };
    const bool ok=report("search(1800 entries)",searchTimes,12.)
        &&report("QuickFind keystroke",uiTimes,25.)
        &&report("80-row icon bind",bindTimes,15.);
    if(!ok){std::cerr<<"performance budget exceeded\n";return 1;}
    return 0;
}
