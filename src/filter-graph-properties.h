#pragma once
#include <QList>
#include <QString>
#include <QVariant>
#include <QByteArray>
#include <obs.h>
namespace augment {
struct FilterGraphProperty {
 QString key,label,group,tooltip,suffix;
 int kind=0;
 int pathType=0;
 QString pathFilter,pathDefault;
 bool multiline=false;
 bool enabled=true;
 double min=0,max=0,step=1;
 QVariant value;
 struct Choice{QString label;QVariant value;bool enabled;};
 QList<Choice> choices;
};
struct FilterGraphAuxSource {
 QString id,name;
 bool operator==(const FilterGraphAuxSource&o)const{return id==o.id&&name==o.name;}
};
struct FilterGraphAuxSlot {
 int index=0;
 QString label,bound;
 int mode=0;
 QList<FilterGraphAuxSource> sources;
 bool operator==(const FilterGraphAuxSlot&o)const{return index==o.index&&label==o.label&&bound==o.bound&&mode==o.mode&&sources==o.sources;}
};
struct FilterGraphSettings {
 QByteArray revision;
 QList<FilterGraphProperty> properties;
 bool more=false;
};
QList<FilterGraphAuxSlot> readFilterGraphAux(const QString&owner,const QString&filter);
bool bindFilterGraphAux(const QString&owner,const QString&filter,int slot,const QString&source,const QByteArray&expected);
QByteArray filterGraphRevision(const QString &source,const QString &filter);
FilterGraphSettings readFilterGraphSettings(const QString &source,const QString &filter);
bool applyFilterGraphProperty(const QString &source,const QString &filter,const QString &key,
                              const QVariant &value,const QByteArray &expected);
}
