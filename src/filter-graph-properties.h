#pragma once
#include <QList>
#include <QHash>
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
 bool slider=false;
 bool enabled=true;
 double min=0,max=0,step=1;
 QVariant value;
 struct Choice{QString label;QVariant value;bool enabled;};
 QList<Choice> choices;
};
// Graph-only lane ID, never passed to OBS as media flags.
inline constexpr uint32_t FilterGraphControlSignal=0x80000000u;
struct FilterGraphAuxSource {
 QString id,name;
 uint32_t media=OBS_SOURCE_VIDEO;
 bool operator==(const FilterGraphAuxSource&o)const{return id==o.id&&name==o.name&&media==o.media;}
};
struct FilterGraphAuxSlot {
 int index=0;
 QString label,bound;
 int mode=0;
 bool removesRoute=false;
 uint32_t media=OBS_SOURCE_VIDEO;
 QList<FilterGraphAuxSource> sources;
 bool operator==(const FilterGraphAuxSlot&o)const{return index==o.index&&label==o.label&&bound==o.bound&&mode==o.mode&&removesRoute==o.removesRoute&&media==o.media&&sources==o.sources;}
};
struct FilterGraphSettings {
 QByteArray revision;
 QList<FilterGraphProperty> properties;
 bool more=false;
};
struct FilterGraphSnapshot {
 FilterGraphSettings settings;
 QList<FilterGraphAuxSlot> auxiliary;
};
// One live property callback per request, on the GUI thread. No persistent
// property cache; actual edits still re-resolve and validate the revision.
FilterGraphSnapshot readFilterGraphSnapshot(const QString&owner,const QString&filter,bool includeSettings,bool includeAux);
bool filterGraphAuxSupported(const QString&type);
QList<FilterGraphAuxSlot> readFilterGraphAux(const QString&owner,const QString&filter);
bool bindFilterGraphAux(const QString&owner,const QString&filter,int slot,const QString&source,const QByteArray&expected);
QByteArray filterGraphRevision(const QString &source,const QString &filter);
// Compare every tracked revision using a single owner-filter enumeration.
bool filterGraphRevisionsMatch(const QString&owner,const QHash<QString,QByteArray>&expected);
FilterGraphSettings readFilterGraphSettings(const QString &source,const QString &filter);
bool invokeFilterGraphButton(const QString &source,const QString &filter,const QString &key,const QByteArray &expected);
bool applyFilterGraphProperty(const QString &source,const QString &filter,const QString &key,
                              const QVariant &value,const QByteArray &expected);
}
