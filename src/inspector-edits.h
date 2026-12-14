#pragma once
#include <obs.h>
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QList>
namespace augment {
// GUI-thread only; bounded latest replay receipt, never a second undo stack.
struct InspectorHistoryNotice {quint64 serial=0;QString collection,source,message;};
InspectorHistoryNotice inspectorHistoryNotice();

struct InspectorItem {QString source,scene;qint64 item=-1;};
QByteArray encodeTransform(const obs_transform_info &,const obs_sceneitem_crop &);
bool decodeTransform(const QByteArray &,obs_transform_info &,obs_sceneitem_crop &);
QByteArray readItemTransform(const InspectorItem &);
bool applyItemTransform(const InspectorItem &,const QByteArray &);
bool applyItemTransformDraft(const InspectorItem &,const QByteArray &expected,const QByteArray &desired);
bool setInspectorFilterEnabled(const QString &source,const QString &filter,bool enabled);
struct InspectorFilterType {QString id,name;};
QList<InspectorFilterType> inspectorFilterTypes(const QString &source);
bool addInspectorFilter(const QString &source,const QString &type);
bool removeInspectorFilter(const QString &source,const QString &filter);
bool equalInspectorSettingsSnapshots(const QByteArray &,const QByteArray &);
bool recordInspectorFilterSettings(const QString &source,const QString &filter,const QByteArray &before,const QByteArray &after);
bool applyInspectorGraphRouting(obs_source_t *filter,const QByteArray &expected,const QByteArray &desired);
bool recordInspectorGraphRouting(const QString &source,const QString &filter,const QByteArray &before,const QByteArray &after);
bool dragInspectorFilter(const QString &source,const QString &filter,const QStringList &expected,int destination);
bool moveInspectorFilter(const QString &source,const QString &filter,bool up);
}
