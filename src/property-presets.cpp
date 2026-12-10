#include "property-presets.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <QSaveFile>
#include <QJsonArray>
#include <QSet>
#include <algorithm>
namespace augment {
namespace {
constexpr qint64 limit=16*1024*1024;
constexpr qsizetype presetLimit=1024*1024;
bool fail(QString *error,const QString &message){if(error)*error=message;return false;}
QString nameError(const QString &name){
    if(name.trimmed().isEmpty())return "Preset name cannot be empty.";
    if(name.size()>100)return "Preset name cannot exceed 100 characters.";
    return "Preset name must not contain NUL or leading/trailing whitespace.";
}
const QString storeError="Preset library is unreadable, too large or invalid. Existing data was not replaced.";
const QString writeError="Could not write the preset library. Check free space and file permissions.";

bool validName(const QString &name){return !name.isEmpty()&&name==name.trimmed()&&name.size()<=100&&!name.contains(QChar(0));}
bool validType(const QString &type){return !type.isEmpty()&&type.size()<=256&&!type.contains(QChar(0));}
bool validPayload(const QByteArray &bytes){return bytes.size()<=presetLimit&&QJsonDocument::fromJson(bytes).isObject();}
bool validForType(const QString &type,const QByteArray &bytes){
    return validPayload(bytes)&&(type!="chain"||PropertyPresets::validChain(bytes));
}
}
bool PropertyPresets::readAll(QJsonObject &root)const{
    root={};QFile file(path_);
    if(!file.exists())return true;
    if(!file.open(QIODevice::ReadOnly)||file.size()>limit)return false;
    const auto bytes=file.read(limit+1);
    if(bytes.size()>limit)return false;
    const auto doc=QJsonDocument::fromJson(bytes);
    if(!doc.isObject())return false;
    const auto obj=doc.object();
    if(obj.value("version").toInt()!=1||!obj.value("types").isObject())return false;
    root=obj.value("types").toObject();
    for(auto type=root.begin();type!=root.end();++type){
        if(!validType(type.key())||!type.value().isObject())return false;
        const auto rows=type.value().toObject();
        for(auto row=rows.begin();row!=rows.end();++row)
            if(!validName(row.key())||!row.value().isString()||!validForType(type.key(),row.value().toString().toUtf8()))return false;
    }
    return true;
}
bool PropertyPresets::writeAll(const QJsonObject &root)const{
    const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"types",root}}).toJson(QJsonDocument::Compact);
    if(bytes.size()>limit||!QDir().mkpath(QFileInfo(path_).absolutePath()))return false;
    QSaveFile file(path_);file.setDirectWriteFallback(false);
    if(!file.open(QIODevice::WriteOnly)||!file.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner))return false;
    return file.write(bytes)==bytes.size()&&file.commit();
}
QStringList PropertyPresets::names(const QString &type)const{
    QJsonObject root;if(!readAll(root))return {};
    auto names=root.value(type).toObject().keys();names.sort(Qt::CaseInsensitive);return names;
}
QByteArray PropertyPresets::read(const QString &type,const QString &name)const{
    QJsonObject root;if(!readAll(root))return {};
    return root.value(type).toObject().value(name).toString().toUtf8();
}
bool PropertyPresets::save(const QString &type,const QString &name,const QByteArray &settings,bool overwrite,QString *error){
    if(error)error->clear();
    if(!validType(type))return fail(error,"Preset target type is invalid.");
    if(!validName(name))return fail(error,nameError(name));
    if(!validForType(type,settings))return fail(error,type=="chain"?"Filter chain is empty, invalid or exceeds supported limits.":"Preset settings are invalid or exceed 1 MiB.");
    QJsonObject root;if(!readAll(root))return fail(error,storeError);
    auto rows=root.value(type).toObject();
    if(rows.contains(name)!=overwrite)return fail(error,overwrite?"The selected preset no longer exists.":QString("A preset named \"%1\" already exists. Choose a new name or use Update selected preset.").arg(name));
    rows.insert(name,QString::fromUtf8(settings));root.insert(type,rows);
    return writeAll(root)||fail(error,writeError);
}
bool PropertyPresets::rename(const QString &type,const QString &oldName,const QString &newName,QString *error){
    if(error)error->clear();
    if(!validName(newName))return fail(error,nameError(newName));
    QJsonObject root;if(!readAll(root))return fail(error,storeError);
    auto rows=root.value(type).toObject();
    if(!rows.contains(oldName))return fail(error,"The selected preset no longer exists.");
    if(rows.contains(newName))return fail(error,QString("A preset named \"%1\" already exists. Choose a new name.").arg(newName));
    rows.insert(newName,rows.take(oldName));root.insert(type,rows);
    return writeAll(root)||fail(error,writeError);
}
bool PropertyPresets::remove(const QString &type,const QString &name,QString *error){
    if(error)error->clear();
    QJsonObject root;if(!readAll(root))return fail(error,storeError);
    auto rows=root.value(type).toObject();
    if(!rows.contains(name))return fail(error,"The selected preset no longer exists.");
    rows.remove(name);if(rows.isEmpty())root.remove(type);else root.insert(type,rows);
    return writeAll(root)||fail(error,writeError);
}
bool PropertyPresets::validChain(const QByteArray &settings,bool allowEmpty){
    if(!validPayload(settings))return false;
    const auto root=QJsonDocument::fromJson(settings).object();
    if(!root.value("filters").isArray()||root.size()!=1)return false;
    const auto filters=root.value("filters").toArray();
    if(filters.size()>64||(!allowEmpty&&filters.isEmpty()))return false;
    QSet<QString> names;
    for(const auto &value:filters){
        if(!value.isObject())return false;
        const auto row=value.toObject();
        if(row.size()!=4||!row.value("id").isString()||!row.value("name").isString()||
           !row.value("enabled").isBool()||!row.value("settings").isString())return false;
        const auto name=row.value("name").toString();
        if(!validType(row.value("id").toString())||name.isEmpty()||name.size()>256||
           name.contains(QChar(0))||names.contains(name)||!validPayload(row.value("settings").toString().toUtf8()))return false;
        names.insert(name);
    }
    return true;
}
bool PropertyPresets::exportPreset(const QString &type,const QString &name,const QString &path,QString *error)const{
    if(error)error->clear();
    QJsonObject root;if(!readAll(root))return fail(error,storeError);
    const auto payload=root.value(type).toObject().value(name).toString().toUtf8();
    if(payload.isEmpty())return fail(error,"The selected preset no longer exists.");
    if(QFileInfo(path).exists()||QFileInfo(path).isSymLink())return fail(error,"Export file already exists. Choose a new filename.");
    const auto bytes=QJsonDocument(QJsonObject{{"format","aftermarket-preset"},{"version",1},
        {"type",type},{"name",name},{"settings",QString::fromUtf8(payload)}}).toJson(QJsonDocument::Indented);
    // NewOnly avoids clobbering even if another file appears after the picker.
    QFile file(path);
    if(!file.open(QIODevice::WriteOnly|QIODevice::NewOnly))return fail(error,QFileInfo(path).exists()||QFileInfo(path).isSymLink()?"Export file already exists. Choose a new filename.":"Cannot create the export file. Check the destination and permissions.");
    if(!file.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner)){file.close();file.remove();return fail(error,"Cannot restrict export file permissions.");}
    const bool ok=file.write(bytes)==bytes.size()&&file.flush();
    file.close();if(!ok)file.remove();return ok||fail(error,"Could not write the complete export file. Check free space.");
}
bool PropertyPresets::readPortable(const QString &type,const QString &path,QString &name,QByteArray &settings,QString *error){
    if(error)error->clear();
    name.clear();settings.clear();
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))return fail(error,"Cannot read the preset file.");
    if(file.size()>limit)return fail(error,"Preset file exceeds 16 MiB.");
    const auto bytes=file.read(limit+1);
    if(bytes.size()>limit)return fail(error,"Preset file exceeds 16 MiB.");
    const auto doc=QJsonDocument::fromJson(bytes);
    if(!doc.isObject())return fail(error,"Preset file is not a valid JSON object.");
    const auto obj=doc.object();
    if(obj.value("format").toString()!="aftermarket-preset"||obj.value("version").toDouble()!=1||
       !obj.value("name").isString()||!obj.value("settings").isString())return fail(error,"Unsupported or invalid preset file format.");
    if(obj.value("type").toString()!=type||!validType(type))return fail(error,"Preset type does not match the selected source, filter or chain.");
    const auto original=obj.value("name").toString();
    const auto payload=obj.value("settings").toString().toUtf8();
    if(!validName(original))return fail(error,nameError(original));
    if(!validForType(type,payload))return fail(error,"Preset settings or filter chain are invalid or exceed supported limits.");
    name=original;settings=payload;return true;
}
bool PropertyPresets::importPreset(const QString &type,const QString &path,const QString &newName,QString *error){
    QString name;QByteArray settings;
    if(!readPortable(type,path,name,settings,error))return false;
    return save(type,newName.isEmpty()?name:newName,settings,false,error);
}

}
