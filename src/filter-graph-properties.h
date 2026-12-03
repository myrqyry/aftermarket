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
struct FilterGraphSettings {
 QByteArray revision;
 QList<FilterGraphProperty> properties;
 bool more=false;
};
QByteArray filterGraphRevision(const QString &source,const QString &filter);
FilterGraphSettings readFilterGraphSettings(const QString &source,const QString &filter);
bool applyFilterGraphProperty(const QString &source,const QString &filter,const QString &key,
                              const QVariant &value,const QByteArray &expected);
}
