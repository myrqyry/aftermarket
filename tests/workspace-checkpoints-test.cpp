#include "workspace-checkpoints.h"
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <iostream>
#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(false)
static bool write(const QString &path,const QByteArray &bytes){
    QFile f(path);return f.open(QIODevice::WriteOnly)&&f.write(bytes)==bytes.size();
}
int main(int argc,char **argv){
    QApplication app(argc,argv);
    QTemporaryDir temp;REQUIRE(temp.isValid());
    QMainWindow main;main.setCentralWidget(new QLabel("preview"));
    auto *dock=new QDockWidget("Mixer",&main);dock->setObjectName("mixerDock");
    dock->setWidget(new QLabel("audio",dock));main.addDockWidget(Qt::LeftDockWidgetArea,dock);
    main.show();app.processEvents();
    const auto dir=temp.path();
    REQUIRE(write(dir+"/front-audio-controls.json",R"({"version":1,"knobs":false,"channelOrder":["source-uuid"]})"));
    REQUIRE(write(dir+"/action-strip.json",R"({"version":1,"enabled":true,"items":[]})"));
    REQUIRE(write(dir+"/unrelated-secret.json","not for backup"));
    const QStringList added={"property-presets.json","filter-graph-layouts.json","context-notes.json",
        "mixer-groups.json","mixer-loudness.ini","health-stats.ini"};
    auto midiName=[](const QString &collection){return "midi-"+QString::fromLatin1(
        QCryptographicHash::hash(collection.toUtf8(),QCryptographicHash::Sha256).toHex())+".json";};
    const auto midi=midiName("Test collection"),otherMidi=midiName("Other collection");
    for(const auto &name:added)REQUIRE(write(dir+"/"+name,name.toUtf8()));
    REQUIRE(write(dir+"/"+midi,"active MIDI mappings"));
    REQUIRE(write(dir+"/"+otherMidi,"other collection mappings"));
    const QByteArray scene=R"({"name":"Test collection","sources":[{"name":"Microphone"}],"scene_order":[]})";
    bool available=true;
    augment::WorkspaceCheckpoints store(dir,&main,[&]{
        return available?augment::CheckpointScene{"Test collection",scene}:augment::CheckpointScene{};
    });
    QString error;
    REQUIRE(store.capture(" ",&error).isEmpty());
    auto id=store.capture("Before edits",&error);
    REQUIRE(!id.isEmpty());
    REQUIRE(store.entries().size()==1);
    auto saved=store.read(id,&error);
    REQUIRE(saved.collection=="Test collection"&&saved.scene==scene&&saved.name=="Before edits");
    REQUIRE(saved.settings.value("front-audio-controls.json").contains("source-uuid"));
    REQUIRE(saved.settings.contains("action-strip.json")&&!saved.settings.contains("unrelated-secret.json"));
    REQUIRE(saved.missing.contains("cue-deck.json"));
    for(const auto &name:added)REQUIRE(saved.settings.value(name)==name.toUtf8());
    REQUIRE(saved.settings.value(midi)=="active MIDI mappings"&&!saved.settings.contains(otherMidi));
    REQUIRE(saved.settings.size()+saved.missing.size()==15);

    REQUIRE(!saved.layout.state.isEmpty()&&saved.layout.requiredDocks.contains("mixerDock"));
    REQUIRE(store.capture("before edits",&error).isEmpty());
    available=false;REQUIRE(store.capture("Unavailable",&error).isEmpty());
    REQUIRE(store.entries().size()==1);
    REQUIRE(write(dir+"/front-audio-controls.json",R"({"version":1,"knobs":true})"));
    main.addDockWidget(Qt::RightDockWidgetArea,dock);
    augment::WorkspaceCheckpoints reopened(dir,&main,{});
    REQUIRE(reopened.entries().size()==1&&reopened.read(id,&error).scene==scene);
    REQUIRE(reopened.restoreLayout(id,&error));
    REQUIRE(main.dockWidgetArea(dock)==Qt::LeftDockWidgetArea);
    QFile config(dir+"/front-audio-controls.json");REQUIRE(config.open(QIODevice::ReadOnly));
    REQUIRE(config.readAll().contains("true")); // restore layout only
    const auto out=dir+"/export.json";
    REQUIRE(reopened.exportScene(id,out,&error));
    QFile f(out);REQUIRE(f.open(QIODevice::ReadOnly)&&f.readAll()==scene);
    REQUIRE(!reopened.exportScene(id,out,&error)); // never overwrite export
    const auto recovery=reopened.exportRecovery(id,dir,&error);
    REQUIRE(!recovery.isEmpty());
    QFile exportedScene(recovery+"/scene.json");
    REQUIRE(exportedScene.open(QIODevice::ReadOnly)&&exportedScene.readAll()==scene);
    QFile exportedSetting(recovery+"/aftermarket/front-audio-controls.json");
    REQUIRE(exportedSetting.open(QIODevice::ReadOnly)&&exportedSetting.readAll().contains("source-uuid"));
    REQUIRE(!QFile::exists(recovery+"/aftermarket/unrelated-secret.json"));
    for(const auto &name:added){QFile file(recovery+"/aftermarket/"+name);REQUIRE(file.open(QIODevice::ReadOnly)&&file.readAll()==name.toUtf8());}
    QFile midiFile(recovery+"/aftermarket/"+midi);
    REQUIRE(midiFile.open(QIODevice::ReadOnly)&&midiFile.readAll()=="active MIDI mappings");
    REQUIRE(!QFile::exists(recovery+"/aftermarket/"+otherMidi));

    REQUIRE(QFile::exists(recovery+"/dock-layout.json")&&QFile::exists(recovery+"/RECOVERY.txt"));
    REQUIRE(reopened.exportRecovery(id,dir,&error).isEmpty());

    // A companion backup must be newly created and match the checkpoint scene
    // apart from the upstream timestamp name. A dispatched hotkey is not proof.
    REQUIRE(QDir(dir).mkdir("native-backups"));
    const auto backupDir=dir+"/native-backups";
    int dispatched=0;
    auto backup=augment::WorkspaceCheckpoints::verifyCompanionBackup(backupDir,scene,[&]{
        ++dispatched;
        return write(backupDir+"/20261124_221501.json",R"({"name":"2026-11-24 22:15:01","sources":[{"name":"Microphone"}],"scene_order":[]})");
    });
    REQUIRE(backup.verified&&dispatched==1&&backup.filename=="20261124_221501.json");
    auto unchanged=augment::WorkspaceCheckpoints::verifyCompanionBackup(backupDir,scene,[&]{++dispatched;return true;});
    REQUIRE(!unchanged.verified&&dispatched==2);
    auto mismatch=augment::WorkspaceCheckpoints::verifyCompanionBackup(backupDir,scene,[&]{
        return write(backupDir+"/20261124_221502.json",R"({"name":"wrong","sources":[],"scene_order":[]})");
    });
    REQUIRE(!mismatch.verified);
    REQUIRE(reopened.read("../outside",&error).id.isEmpty());
    const auto checkpoint=dir+"/workspace-checkpoints/"+id+".json";
    QFile raw(checkpoint);REQUIRE(raw.open(QIODevice::ReadOnly));auto bytes=raw.readAll();raw.close();
    // Valid checksums must not authorize arbitrary paths, other collection
    // mappings or incomplete new-format inventories. Legacy v1 still opens.
    const auto original=QJsonDocument::fromJson(bytes).object();
    auto rewrite=[&](int version,const QJsonObject &payload){
        QJsonObject root=original;root["version"]=version;root["payload"]=payload;
        root["sha256"]=QString::fromLatin1(QCryptographicHash::hash(
            QJsonDocument(payload).toJson(QJsonDocument::Compact),QCryptographicHash::Sha256).toHex());
        return write(checkpoint,QJsonDocument(root).toJson());
    };
    const auto payload=original.value("payload").toObject();
    auto forged=payload;auto settings=forged.value("settings").toObject();
    settings[otherMidi]=QString::fromLatin1(QByteArray("unrelated").toBase64());
    forged["settings"]=settings;
    REQUIRE(rewrite(2,forged)&&reopened.read(id,&error).id.isEmpty());
    settings.remove(otherMidi);settings["../outside"]=QString::fromLatin1(QByteArray("outside").toBase64());
    forged["settings"]=settings;
    REQUIRE(rewrite(2,forged)&&reopened.read(id,&error).id.isEmpty());
    settings=payload.value("settings").toObject();settings.remove(midi);forged["settings"]=settings;
    REQUIRE(rewrite(2,forged)&&reopened.read(id,&error).id.isEmpty());
    auto legacy=payload;for(const auto &name:added)settings.remove(name);
    legacy["settings"]=settings;
    REQUIRE(rewrite(1,legacy)&&reopened.read(id,&error).settings.size()==2);
    REQUIRE(write(checkpoint,bytes));
    REQUIRE(bytes.contains("Before edits"));bytes.replace("Before edits","Corrupted");
    REQUIRE(write(checkpoint,bytes));
    REQUIRE(reopened.read(id,&error).id.isEmpty());
    REQUIRE(reopened.entries().isEmpty());
    std::cout<<"WORKSPACE_CHECKPOINT_PASS\n";
}
