#include "dock-layouts.h"
#include "dock-dimensions.h"
#include "panels.h"
#include <QSettings>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolButton>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QMainWindow>
#include <QTemporaryDir>
#include <iostream>

#define REQUIRE(expr) do { if(!(expr)) { std::cerr << "FAIL " << __LINE__ << ": " << #expr << "\n"; return 1; } } while(false)

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    QMainWindow main;
    main.resize(960, 640);
    main.setCentralWidget(new QLabel("Native OBS preview", &main));
    auto *scenes=new QDockWidget("Scenes", &main);
    scenes->setObjectName("scenesDock");
    scenes->setWidget(new QLabel("Scene list", scenes));
    main.addDockWidget(Qt::LeftDockWidgetArea, scenes);
    auto *audio=new QDockWidget("Audio Mixer", &main);
    audio->setObjectName("mixerDock");
    audio->setWidget(new QLabel("Mixer", audio));
    main.addDockWidget(Qt::BottomDockWidgetArea, audio);
    main.show(); app.processEvents();

    augment::DockLayouts layouts(dir.filePath("dock-layouts.json"), &main);
    REQUIRE(layouts.snapshots().isEmpty());
    REQUIRE(!layouts.capture("   ").size());
    const QString edit=layouts.capture("Editing");
    REQUIRE(!edit.isEmpty());
    REQUIRE(!layouts.capture("Editing").size());
    REQUIRE(layouts.snapshots().size()==1);
    REQUIRE(layouts.snapshots().front().id==edit);
    main.addDockWidget(Qt::RightDockWidgetArea, scenes);
    main.addDockWidget(Qt::RightDockWidgetArea, audio);
    app.processEvents();
    const QString streaming=layouts.capture("Streaming");
    REQUIRE(!streaming.isEmpty());
    REQUIRE(layouts.restore(edit));
    app.processEvents();
    REQUIRE(main.dockWidgetArea(scenes)==Qt::LeftDockWidgetArea);
    REQUIRE(main.dockWidgetArea(audio)==Qt::BottomDockWidgetArea);
    REQUIRE(layouts.canUndo());
    REQUIRE(layouts.undo());
    REQUIRE(!layouts.canUndo());
    REQUIRE(!layouts.undo());
    app.processEvents();
    REQUIRE(main.dockWidgetArea(scenes)==Qt::RightDockWidgetArea);
    REQUIRE(main.dockWidgetArea(audio)==Qt::RightDockWidgetArea);

    REQUIRE(layouts.rename(edit,"Desk Work"));
    REQUIRE(!layouts.rename(streaming,"Desk Work"));
    REQUIRE(layouts.snapshots().front().name=="Desk Work");
    REQUIRE(layouts.replace(edit)); // replace only explicit snapshot
    REQUIRE(layouts.restore(edit));
    REQUIRE(main.dockWidgetArea(scenes)==Qt::RightDockWidgetArea);

    // Snapshot ID, name, and opaque Qt state survive a fresh manager instance.
    augment::DockLayouts loaded(dir.filePath("dock-layouts.json"), &main);
    REQUIRE(loaded.snapshots().size()==2);
    REQUIRE(loaded.snapshots().front().id==edit);
    REQUIRE(loaded.snapshots().front().name=="Desk Work");
    REQUIRE(!loaded.restore("unknown-layout"));
    // A layout requiring an absent dock must leave the entire live layout alone.
    main.removeDockWidget(audio);
    main.addDockWidget(Qt::LeftDockWidgetArea, scenes);
    const QByteArray before=main.saveState();
    REQUIRE(!loaded.restore(edit));
    REQUIRE(main.saveState()==before);
    main.addDockWidget(Qt::BottomDockWidgetArea,audio);
    REQUIRE(loaded.restore(streaming));
    REQUIRE(main.dockWidgetArea(audio)==Qt::RightDockWidgetArea);

    // A corrupt save file must not discard the currently loaded in-memory presets.
    QFile invalid(dir.filePath("dock-layouts.json"));
    REQUIRE(invalid.open(QIODevice::WriteOnly));
    invalid.write("{this isn't json");invalid.close();
    REQUIRE(!loaded.reload());
    REQUIRE(loaded.snapshots().size()==2);
    REQUIRE(loaded.remove(streaming));
    REQUIRE(loaded.snapshots().size()==1);
    augment::DockLayouts reopened(dir.filePath("dock-layouts.json"), &main);
    REQUIRE(reopened.snapshots().size()==1);
    REQUIRE(reopened.snapshots().first().id==edit);
    // Actual Qt locks and collapse state participate in save, restore and undo.
    augment::Panels panels(nullptr,[]{return false;});
    augment::DockDimensions dimensions(&main,&panels,dir.filePath("dimensions.ini"));
    augment::DockLayouts extended(dir.filePath("extended.json"),&main);
    extended.setAdapters(&panels,&dimensions);
    main.addDockWidget(Qt::LeftDockWidgetArea,scenes);
    main.addDockWidget(Qt::BottomDockWidgetArea,audio);
    main.resize(1000,700);scenes->show();audio->show();app.processEvents();
    dimensions.observe(scenes);dimensions.observe(audio);
    REQUIRE(dimensions.define(scenes,QSize(280,240),true,false));
    REQUIRE(panels.toggle(audio));app.processEvents();
    const auto locked=extended.capture("Locked and collapsed");
    REQUIRE(!locked.isEmpty());
    REQUIRE(extended.snapshots().first().extras.has_value());
    REQUIRE(extended.snapshots().first().extras->locks.value("scenesDock")==QSize(280,0));
    REQUIRE(extended.snapshots().first().extras->collapsed==QStringList{"mixerDock"});
    panels.restoreAll();REQUIRE(dimensions.unlock(scenes));
    main.addDockWidget(Qt::RightDockWidgetArea,scenes);
    main.addDockWidget(Qt::LeftDockWidgetArea,audio);app.processEvents();
    REQUIRE(dimensions.define(audio,QSize(230,200),true,false));
    const auto current=extended.capture("Other layout");
    REQUIRE(!current.isEmpty());
    augment::DockLayouts reopenedExtended(dir.filePath("extended.json"),&main);
    reopenedExtended.setAdapters(&panels,&dimensions);
    REQUIRE(reopenedExtended.snapshots().first().extras==extended.snapshots().first().extras);
    REQUIRE(reopenedExtended.restore(locked));app.processEvents();
    REQUIRE(main.dockWidgetArea(scenes)==Qt::LeftDockWidgetArea);
    REQUIRE(main.dockWidgetArea(audio)==Qt::BottomDockWidgetArea);
    REQUIRE(scenes->minimumWidth()==280&&scenes->maximumWidth()==280);
    REQUIRE(panels.collapsed(audio)&&!audio->property("aftermarket-dimensions-locked").toBool());
    REQUIRE(reopenedExtended.undo());app.processEvents();
    REQUIRE(main.dockWidgetArea(scenes)==Qt::RightDockWidgetArea);
    REQUIRE(!panels.collapsed(audio)&&audio->minimumWidth()==230&&audio->maximumWidth()==230);
    REQUIRE(!scenes->property("aftermarket-dimensions-locked").toBool());
    // Missing docks must not release current constraints.
    main.removeDockWidget(scenes);
    REQUIRE(!reopenedExtended.restore(locked));
    REQUIRE(audio->minimumWidth()==230&&audio->maximumWidth()==230);
    main.addDockWidget(Qt::RightDockWidgetArea,scenes);
    // Invalid opaque Qt state with valid checksum fails after temporary
    // release, and rollback restores both geometry and persisted locks.
    QFile extendedFile(dir.filePath("extended.json"));
    REQUIRE(extendedFile.open(QIODevice::ReadOnly));
    auto root=QJsonDocument::fromJson(extendedFile.readAll()).object();extendedFile.close();
    auto rows=root.value("layouts").toArray();auto row=rows[0].toObject();
    const auto validRow=row;
    const QByteArray broken="not a Qt state";
    row["state"]=QString::fromLatin1(broken.toBase64());
    row["sha256"]=QString::fromLatin1(QCryptographicHash::hash(broken+QByteArray(1,'\0')+
        QJsonDocument(row.value("extras").toObject()).toJson(QJsonDocument::Compact),QCryptographicHash::Sha256).toHex());
    rows[0]=row;root["layouts"]=rows;
    auto writeFile=[&]{
        if(!extendedFile.open(QIODevice::WriteOnly|QIODevice::Truncate))return false;
        auto bytes=QJsonDocument(root).toJson();const bool ok=extendedFile.write(bytes)==bytes.size();extendedFile.close();return ok;
    };
    REQUIRE(writeFile()&&reopenedExtended.reload());
    REQUIRE(!reopenedExtended.restore(locked));app.processEvents();
    REQUIRE(audio->minimumWidth()==230&&audio->maximumWidth()==230&&!panels.collapsed(audio));
    REQUIRE(main.dockWidgetArea(scenes)==Qt::RightDockWidgetArea);
    QSettings persisted(dir.filePath("dimensions.ini"),QSettings::IniFormat);
    REQUIRE(persisted.value("dimensions/"+QString::fromLatin1(QByteArray("mixerDock").toHex())).toSize()==QSize(230,0));
    REQUIRE(!reopenedExtended.canUndo());
    // A checksum mismatch on metadata is rejected without discarding presets.
    row=validRow;auto extra=row.value("extras").toObject();
    extra["collapsed"]=QJsonArray{};row["extras"]=extra;rows[0]=row;root["layouts"]=rows;
    REQUIRE(writeFile()&&!reopenedExtended.reload()&&reopenedExtended.snapshots().size()==2);
    // Legacy snapshots remain readable and carry no invented lock state.
    REQUIRE(!reopened.snapshots().first().extras.has_value());
    // Save the original OBS-shaped central widget, then a docked preview.
    auto *central=new QWidget;auto *rootLayout=new QVBoxLayout(central);
    auto *canvas=new QWidget(central);canvas->setObjectName("canvasEditor");
    auto *canvasLayout=new QHBoxLayout(canvas);
    auto *pane=new QWidget(canvas);pane->setObjectName("previewContainer");
    auto *preview=new QWidget(pane);preview->setObjectName("preview");
    canvasLayout->addWidget(pane);rootLayout->addWidget(canvas);
    auto *context=new QLabel("Source tools",central);context->setObjectName("contextContainer");
    rootLayout->addWidget(context);main.setCentralWidget(central);app.processEvents();
    augment::DockLayouts previewLayouts(dir.filePath("preview.json"),&main);
    previewLayouts.setAdapters(&panels,&dimensions);
    const auto fixed=previewLayouts.capture("Fixed preview");REQUIRE(!fixed.isEmpty());
    REQUIRE(panels.setPreviewDocked(&main,true));app.processEvents();
    REQUIRE(panels.setStudioViewMode(&main,augment::Panels::StudioViewMode::Program));
    auto *previewDock=panels.previewDock(&main);
    main.addDockWidget(Qt::TopDockWidgetArea,previewDock);app.processEvents();
    const auto docked=previewLayouts.capture("Docked program");REQUIRE(!docked.isEmpty());
    REQUIRE(previewLayouts.restore(fixed));app.processEvents();
    REQUIRE(!panels.previewDocked(&main)&&main.centralWidget()==central);
    REQUIRE(previewLayouts.undo());app.processEvents();
    REQUIRE(panels.previewDocked(&main)&&panels.previewDock(&main)->widget()==central);
    REQUIRE(main.dockWidgetArea(panels.previewDock(&main))==Qt::TopDockWidgetArea);
    REQUIRE(panels.studioViewMode(&main)==augment::Panels::StudioViewMode::Program);
    REQUIRE(previewLayouts.restore(fixed));
    augment::DockLayouts previewReload(dir.filePath("preview.json"),&main);
    previewReload.setAdapters(&panels,&dimensions);
    REQUIRE(previewReload.restore(docked));app.processEvents();
    REQUIRE(panels.previewDocked(&main)&&panels.previewDock(&main)->widget()==central);
    REQUIRE(panels.studioViewMode(&main)==augment::Panels::StudioViewMode::Program);
    REQUIRE(previewReload.undo()&&!panels.previewDocked(&main)&&main.centralWidget()==central);
    REQUIRE(panels.setPreviewDocked(&main,true));
    REQUIRE(panels.setStudioViewMode(&main,augment::Panels::StudioViewMode::PictureInPicture));
    const auto pip=previewReload.capture("Docked PiP");REQUIRE(!pip.isEmpty());
    REQUIRE(previewReload.restore(fixed));
    augment::DockLayouts pipReload(dir.filePath("preview.json"),&main);
    pipReload.setAdapters(&panels,&dimensions);
    REQUIRE(pipReload.restore(pip)&&panels.studioViewMode(&main)==augment::Panels::StudioViewMode::PictureInPicture);
    REQUIRE(pipReload.undo()&&!panels.previewDocked(&main));

    // Missing unrelated docks are refused before creating the preview.
    main.removeDockWidget(audio);
    REQUIRE(!previewReload.restore(docked)&&!panels.previewDocked(&main)&&main.centralWidget()==central);
    main.addDockWidget(Qt::LeftDockWidgetArea,audio);
    // The fixed center can persist a Studio preference without a dock ID.
    panels.enableFixedStudio(&main);
    REQUIRE(panels.setStudioViewMode(&main,augment::Panels::StudioViewMode::PictureInPicture));
    const auto fixedPip=pipReload.capture("Fixed PiP");REQUIRE(!fixedPip.isEmpty());
    augment::DockLayouts fixedReload(dir.filePath("preview.json"),&main);
    fixedReload.setAdapters(&panels,&dimensions);
    REQUIRE(fixedReload.restore(fixed)&&panels.studioViewMode(&main)==augment::Panels::StudioViewMode::Auto);
    REQUIRE(fixedReload.restore(fixedPip)&&panels.studioViewMode(&main)==augment::Panels::StudioViewMode::PictureInPicture);
    REQUIRE(!panels.previewDocked(&main)&&main.centralWidget()==central);
    std::cout << "DOCK_LAYOUTS_PERSISTENCE_RESTORE_ROLLBACK_PASS=1\n";
}
