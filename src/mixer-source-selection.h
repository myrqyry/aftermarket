#pragma once
#include <QAbstractButton>
#include <QApplication>
#include <QListWidget>
#include <QSignalBlocker>
#include <QStringList>
namespace augment {
inline QString mixerSource(const QWidget *widget) {
    for(auto *w=widget;w;w=w->parentWidget()) {
        if(!w->inherits("VolumeControl"))continue;
        for(auto *b:w->findChildren<QAbstractButton*>())
            if(b->inherits("VolumeName"))return b->text();
        break;
    }
    return {};
}
inline QStringList mixerSources(QWidget *host) {
    QStringList result;
    const auto widgets=host?host->findChildren<QWidget*>():QApplication::allWidgets();
    for(auto *w:widgets)if(w->inherits("VolumeControl")) {
        const auto name=mixerSource(w);
        if(!name.isEmpty()&&!result.contains(name))result.append(name);
    }
    result.sort();return result;
}

inline QStringList checkedMixerNames(const QListWidget *list){
    QStringList result;
    for(int i=0;i<list->count();++i)
        if(list->item(i)->checkState()==Qt::Checked)result.append(list->item(i)->data(Qt::UserRole).toString());
    result.sort();return result;
}
inline void filterMixerNames(QListWidget *list,const QString &query){
    for(int i=0;i<list->count();++i){
        auto *item=list->item(i);
        item->setHidden(!item->data(Qt::UserRole).toString().contains(query,Qt::CaseInsensitive));
    }
}
inline void populateMixerNames(QListWidget *list,const QStringList &live,const QStringList &chosen,const QString &query, const QStringList &extra={}){
    const QSignalBlocker block(list);
    auto names=live;
    for(const auto &n:chosen+extra)if(!names.contains(n))names.append(n);
    names.sort();list->clear();
    for(const auto &n:names){
        auto *item=new QListWidgetItem(n+(live.contains(n)?"":"  ·  Not in current mixer"),list);
        item->setData(Qt::UserRole,n);
        item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
        item->setCheckState(chosen.contains(n)?Qt::Checked:Qt::Unchecked);
    }
    filterMixerNames(list,query);
}
}
