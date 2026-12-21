#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <obs-module.h>
#include "shared-synapse/obs_video_diagnostics_v1.hpp"
#include "shared-synapse/cue_recipe_v1.hpp"
#include <obs-frontend-api.h>
#include <obs-hotkey.h>
#include <QAction>
#include <QPointer>
#include "inspector.h"
#include "panels.h"
#include "property-sections.h"
#include "property-columns.h"
#include "property-preset-footer.h"
#include "native-filter-graph.h"
#include "tools-menu.h"
#include "row-stripes.h"
#include "menu-bar-compact.h"
#include "action-strip.h"
#include "menu-settings-corner.h"
#include "quick-find.h"
#include "command-center.h"
#include "source-actions.h"
#include "source-inspector-dock.h"
#include "obs-note-targets.h"
#include "native-notes.h"
#include "source-dock-pin.h"
#include "source-performance.h"
#include "dock-layouts.h"
#include "workspace-checkpoints.h"
#include "cue-deck.h"
#include "rhythm-triggers.h"
#include "native-action-bridge.h"
#include "midi-manager.h"
#include "dock-attach-retry.h"
#include "emergency-recovery.h"
#include "dock-faces.h"
#include "audio-patchbay.h"
#include "obs-routing.h"
#include "obs-mixer-loudness.h"
#include "front-audio-controls.h"
#include "dock-header-button.h"
#include "dock-title-icons.h"
#include "obs-settings-page.h"
#include "source-picker.h"
#include "health-stats.h"
#include "health-microphone-obs.h"
#include "output-monitor-obs.h"
#include "media-health.h"
#include "diagnostics-dashboard.h"
#include "restart-request.h"
#include <QProcess>
#include <QScopedValueRollback>
#include "health-resources.h"
#include "native-plugin-icons.h"
#include <obs.hpp>
#include <QVariant>
#include "native-audio-settings.h"
#include "native-surround-controls.h"
#include "mixer-groups.h"
#include "obs-signal-levels.h"
#include <QToolButton>
#include <QToolBar>
#include <QStyle>
#include <QMenu>
#include <QAction>
#include <QDockWidget>
#include <QMainWindow>
#include <QMenuBar>
#include <QTimer>
#include <util/bmem.h>
#include <QApplication>
#include <QThread>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QEventLoop>
#include <QPushButton>
#include <QMessageBox>
#include <QInputDialog>
#include <QRegularExpression>
#include <util/config-file.h>
#include <util/platform.h>
#include "augment.h"
#include "config-identity.h"
#include "obs-audio.h"
#include "obs-transform.h"
#include "spatial-tools.h"
#include "spatial-output.h"
#include <QComboBox>
#include <QLabel>
#include <QGuiApplication>
Q_DECLARE_METATYPE(OBSSource);
OBS_DECLARE_MODULE()
static augment::Controller *controller = nullptr;
static std::unique_ptr<augment::ObsAudio> audio;
static std::unique_ptr<augment::ObsTransformStyle> transforms;
static QPointer<augment::Inspector> inspector;
static QPointer<augment::QuickFind> quickFind;
static std::unique_ptr<augment::CommandCenter> commandCenter;
static augment::SourceActionCatalog sourceActions;
static QPointer<QAction> sourceDockAction;
static QString actionCollection(){
    auto *name=obs_frontend_get_current_scene_collection();
    const auto result=QString::fromUtf8(name);
    if(name)bfree(name);
    return result;
}
static QPointer<augment::SourceInspectorDock> sourceInspector;
static std::shared_ptr<augment::ContextNotes> contextNotes;
static std::unique_ptr<augment::NativeNotes> nativeNotes;
static std::unique_ptr<augment::ToolsMenu> toolsMenu;
static std::unique_ptr<augment::Panels> panels;
static std::unique_ptr<augment::SpatialTools> spatialTools;
static std::unique_ptr<augment::SpatialOutput> spatialOutput;
static std::unique_ptr<augment::PropertySections> propertySections;
static std::unique_ptr<augment::PropertyColumns> propertyColumns;
static std::unique_ptr<augment::PropertyPresetFooter> propertyPresetFooter;
static std::unique_ptr<augment::NativeFilterGraph> nativeFilterGraph;
static std::unique_ptr<augment::RowStripes> rowStripes;
static std::unique_ptr<augment::MenuBarCompact> compactBar;
static std::unique_ptr<augment::ActionStrip> actionStrip;
static std::unique_ptr<augment::MenuSettingsCorner> menuSettings;
static std::unique_ptr<augment::DockLayouts> dockLayouts;
static std::unique_ptr<augment::CueDeck> cueDeck;
static QPointer<QAction> cueImportEndpoint;
static std::unique_ptr<mqr::RhythmTriggers> rhythmTriggers;
static std::unique_ptr<augment::NativeActionBridge> nativeActions;
static std::unique_ptr<augment::MidiManager> midiManager;
static std::unique_ptr<augment::DockAttachRetry> mixerRetry;
static QString stripConfigPath;
static std::unique_ptr<augment::DockFaces> dockFaces;
static std::unique_ptr<augment::DockTitleIcons> dockTitleIcons;
static std::unique_ptr<augment::ObsSettingsPage> nativeSettings;
static std::unique_ptr<augment::SourcePicker> sourcePicker;
static std::unique_ptr<augment::HealthStats> healthStats;
static QPointer<augment::DiagnosticsDashboard> diagnosticsDashboard;
static QPointer<QAction> historicalDiagnosticsEndpoint;
static QPointer<augment::HistoricalDiagnostics> historicalReview;
static std::unique_ptr<augment::HealthResources> healthResources;
static std::unique_ptr<os_cpu_usage_info_t,decltype(&os_cpu_usage_info_destroy)> healthCpu(nullptr,os_cpu_usage_info_destroy);
static std::unique_ptr<augment::NativePluginIcons> nativePluginIcons;
static std::unique_ptr<augment::FrontAudioControls> frontAudio;
static QString mixerOrderScene(){
    OBSSourceAutoRelease scene=obs_frontend_get_current_scene();
    const char *id=scene?obs_source_get_uuid(scene):nullptr;
    return id?QString::fromUtf8(id):QString{};
}

static std::unique_ptr<augment::EmergencyRecovery> emergency;
static bool uiActive=false,frontendReady=false;
static QJsonObject historicalRecordingHealth(){
    const bool active=obs_frontend_recording_active();
    char *directory=obs_frontend_get_current_record_output_path();
    char *last=active?nullptr:obs_frontend_get_last_recording();
    auto report=synapse::recording_health(QString::fromUtf8(directory?directory:""),
        QString::fromUtf8(last?last:""),active);
    bfree(directory);bfree(last);
    return report;
}
static void openHistoricalReview(){
    if(!uiActive||!frontendReady)return;
    auto *main=static_cast<QWidget*>(obs_frontend_get_main_window());
    if(!main)return;
    if(historicalReview){
        historicalReview->raise();historicalReview->activateWindow();return;
    }
    // Native Settings is modal. Parent to that exact dialog when invoked
    // from its Installed page, not to a blocked sibling window.
    auto *parent=main;
    if(auto *modal=QApplication::activeModalWidget()){
        // QWidget::isAncestorOf stops at a top-level dialog boundary.
        // Follow QObject ownership instead, still require native Settings.
        QObject *owner=modal;
        while(owner&&owner!=main)owner=owner->parent();
        if(modal->objectName()!="OBSBasicSettings"||owner!=main)return;
        parent=modal;
    }
    historicalReview=new augment::HistoricalDiagnostics(parent,historicalRecordingHealth,
        []{return obs_frontend_recording_active();});
    historicalReview->setAttribute(Qt::WA_DeleteOnClose);
    historicalReview->open();
}

static void setHealthResources(bool enabled){
    if(enabled){
        if(!healthResources){healthResources=std::make_unique<augment::HealthResources>();healthResources->start();}
        if(!healthCpu)healthCpu.reset(os_cpu_usage_info_start());
    }else{
        healthResources.reset();healthCpu.reset();
    }
}
static QString healthCollection(){
    auto *cfg=obs_frontend_get_user_config();
    const auto *token=cfg?config_get_string(cfg,"Basic","SceneCollectionFile"):nullptr;
    return token?QString::fromUtf8(token):QString{};
}
static bool unmuteHealthMicrophone(const augment::HealthMicrophone &target){
    if(!frontendReady||!uiActive||!healthStats||!healthStats->enabled()||!healthStats->micWarnings()||
       target.slot<3||target.slot>6||target.uuid.isEmpty()||target.collection.isEmpty()||
       target.collection!=healthCollection())return false;
    bool live=obs_frontend_recording_active()&&!obs_frontend_recording_paused();
    if(auto *output=obs_frontend_get_streaming_output()){
        live=live||obs_output_active(output)||obs_output_reconnecting(output);
        obs_output_release(output);
    }
    if(!augment::unmuteGlobalMic(target,healthCollection(),live))return false;
    obs_frontend_save();return true;
}
static augment::HealthSample sampleHealth(){
    augment::HealthSample s;
    if(!frontendReady||!uiActive){s.valid=false;return s;}
    const auto video=synapse::read_obs_video_diagnostics_v1();
    if(!video||!video->video_counters){s.valid=false;return s;}
    s.rendered=video->render_total;s.renderMissed=video->render_lagged;
    s.encoded=video->video_counters->total;s.encodeSkipped=video->video_counters->skipped;
    if(healthCpu)s.obsCpu=os_cpu_usage_info_query(healthCpu.get());
    if(const auto pressure=video->render_pressure())
        s.renderBudget=pressure->budget_percent();
    if(auto *output=obs_frontend_get_streaming_output()){
        s.stream=obs_output_active(output)||obs_output_reconnecting(output);
        s.reconnecting=obs_output_reconnecting(output);
        s.streamId=reinterpret_cast<uintptr_t>(output);
        if(s.stream){
            s.networkDropped=uint64_t(qMax(0,obs_output_get_frames_dropped(output)));
            s.congestion=double(obs_output_get_congestion(output));
        }
        obs_output_release(output);
    }
    s.mediaIssues=augment::activeMediaIssues();
    s.recording=obs_frontend_recording_active()&&!obs_frontend_recording_paused();
    if(healthStats&&healthStats->micWarnings()&&(s.stream||s.recording)){
        // Native global Mic/Aux output slots are 3–6. Desktop audio
        // slots 1–2 and arbitrary scene sources are deliberately excluded.
        for(uint32_t slot=3;slot<=6;++slot){
            OBSSourceAutoRelease source=obs_get_output_source(slot);
            if(augment::mutedGlobalMic(source)){
                const auto name=QString::fromUtf8(obs_source_get_name(source));
                const auto uuid=QString::fromUtf8(obs_source_get_uuid(source));
                const auto scope=healthCollection();
                if(!name.isEmpty()&&!s.mutedMicrophones.contains(name))s.mutedMicrophones.append(name);
                if(!name.isEmpty()&&!uuid.isEmpty()&&!scope.isEmpty())s.microphoneTargets.append({slot,uuid,name,scope});
            }
        }
    }
    if(healthResources){
        // The native frontend API follows the active OBS profile/output mode.
        auto *path=obs_frontend_get_current_record_output_path();
        const QString directory=path?QString::fromUtf8(path):QString{};
        if(path)bfree(path);
        const auto resources=healthResources->latest(directory);
        s.systemCpu=resources.cpu;s.gpu=resources.gpu;s.gpuLabel=resources.gpuLabel;
        s.gpuMemory=resources.gpuMemory;
        s.recordingFreeBytes=resources.recordingFreeBytes;
    }
    return s;
}
static obs_hotkey_id quickFindHotkey=OBS_INVALID_HOTKEY_ID;
static obs_hotkey_id restartHotkey=OBS_INVALID_HOTKEY_ID;
static augment::RestartRequest restartRequest;
static QString restartHelper,restartExecutable,restartCwd;
static QStringList restartArgs;
static unsigned restartingOutputs=0;
static bool restartPrompt=false;
// OBS frontend_save posts SaveProjectDeferred. Its callback receives module
// data, not the whole scene JSON, so wait for that save to finish before
// reading the native scene file. Never derive a filename from the UI label.
static augment::CheckpointScene captureCheckpointScene(const QString &folder){
    if(!frontendReady||!uiActive)return {};
    auto identity=[](){
        auto *name=obs_frontend_get_current_scene_collection();
        const QString collection=name?QString::fromUtf8(name):QString{};
        if(name)bfree(name);
        auto *config=obs_frontend_get_user_config();
        const char *file=config?config_get_string(config,"Basic","SceneCollectionFile"):nullptr;
        return qMakePair(collection,file?QString::fromUtf8(file):QString{});
    };
    const auto before=identity();
    if(before.first.isEmpty()||before.second.isEmpty()||before.second=="."||before.second==".."||
       before.second.contains('/')||before.second.contains('\\'))return {};
    const auto filename=before.second.endsWith(".json",Qt::CaseInsensitive)?before.second:before.second+".json";
    const auto path=QDir(folder).absoluteFilePath("../../basic/scenes/"+filename);
    const QFileInfo oldFile(path);
    const auto oldModified=oldFile.lastModified();
    struct SaveWait {QEventLoop loop;bool observed=false;};
    SaveWait wait;
    auto callback=[](obs_data_t *,bool saving,void *opaque){
        auto *state=static_cast<SaveWait*>(opaque);
        if(saving){
            state->observed=true;
            QTimer::singleShot(0,&state->loop,&QEventLoop::quit);
        }
    };
    obs_frontend_add_save_callback(callback,&wait);
    QTimer::singleShot(2000,&wait.loop,&QEventLoop::quit);
    obs_frontend_save();
    wait.loop.exec(QEventLoop::ExcludeUserInputEvents);
    obs_frontend_remove_save_callback(callback,&wait);
    if(!wait.observed||!frontendReady||!uiActive||identity()!=before)return {};
    const QFileInfo saved(path);
    // Fail closed if the callback happened but OBS did not publish a new
    // file. Native save writes a temporary file then atomically replaces it.
    if(!saved.isFile()||saved.isSymLink()||saved.size()>32*1024*1024||
       !saved.lastModified().isValid()||saved.lastModified()==oldModified)return {};
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))return {};
    const auto bytes=file.read(32*1024*1024+1);
    if(file.error()!=QFile::NoError)return {};
    return {before.first,bytes};
}

static bool collectionManagerActionAvailable(const QString &name){
    if(!frontendReady||!uiActive||!nativeActions||!obs_get_module("scene-collection-manager"))return false;
    const auto binding=augment::NativeActionBridge::binding("frontend","",name);
    const auto choices=nativeActions->enumerateHotkeys();
    return std::any_of(choices.begin(),choices.end(),[&](const auto &item){return item.binding==binding;});
}
static augment::CompanionBackupResult backupCheckpointCompanion(const QString &folder,
                                                               const augment::WorkspaceCheckpoint &saved){
    using Result=augment::CompanionBackupResult;
    if(!collectionManagerActionAvailable("backup_scene_collection"))
        return Result{false,{},"Scene Collection Manager backup action is unavailable."};
    auto *name=obs_frontend_get_current_scene_collection();
    const QString current=name?QString::fromUtf8(name):QString{};
    if(name)bfree(name);
    if(current!=saved.collection)return Result{false,{},"Active scene collection changed; companion backup skipped."};
    // The installed manager derives its source filename from the collection
    // name, rather than OBS's actual file identifier. Fail closed on collisions
    // and names whose platform-dependent sanitization we cannot verify.
    if(!QRegularExpression("^[ -~]+$").match(current).hasMatch())
        return Result{false,{},"Collection filename cannot be safely resolved by this manager integration."};
    QString safe=current;
    safe.replace(QRegularExpression("\\s"),"_");
    safe.remove(QRegularExpression("[^A-Za-z0-9_]"));
    auto *config=obs_frontend_get_user_config();
    const auto *rawFile=config?config_get_string(config,"Basic","SceneCollectionFile"):nullptr;
    QString filename=rawFile?QString::fromUtf8(rawFile):QString{};
    if(filename.endsWith(".json",Qt::CaseInsensitive))filename.chop(5);
    if(safe.isEmpty()||safe!=filename)return Result{false,{},"Manager filename differs from OBS; companion backup skipped."};
    const auto *custom=config_get_string(config,"SceneCollectionManager","BackupDir");
    const QString root=custom&&*custom?QString::fromUtf8(custom):QDir(folder).absoluteFilePath("../../basic/scenes");
    if(!QDir::isAbsolutePath(root))return Result{false,{},"Manager backup folder is not an absolute path."};
    const auto directory=QDir(root).filePath(safe);
    const QDir dir(directory);
    // Manager writes timestamp filenames with one-second resolution. Avoid
    // dispatch near an existing timestamp, including a possible second tick.
    const auto now=QDateTime::currentDateTime();
    for(int seconds=-1;seconds<=2;++seconds){
        const auto candidate=now.addSecs(seconds).toString("yyyyMMdd_HHmmss")+".json";
        const QFileInfo info(dir.filePath(candidate));
        if(info.exists()||info.isSymLink())return Result{false,{},"A recent manager backup already exists; companion skipped to avoid overwriting it."};
    }
    return augment::WorkspaceCheckpoints::verifyCompanionBackup(directory,saved.scene,[]{
        return nativeActions&&nativeActions->triggerHotkey(
            augment::NativeActionBridge::binding("frontend","","backup_scene_collection"));
    });
}

static QAction *pluginExplorerAction(){
    if(!frontendReady||!uiActive||!obs_get_module("pluginarium"))return nullptr;
    auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));
    return augment::findPluginExplorer(main?main->findChild<QMenu*>("menuTools"):nullptr);
}
static QAction *sourceDockManagerAction(){
    if(!frontendReady||!uiActive)return nullptr;
    auto *module=obs_get_module("source-dock");
    auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));
    auto *tools=main?main->findChild<QMenu*>("menuTools"):nullptr;
    const char *label=nullptr;
    if(!module||!tools||!obs_module_get_locale_string(module,"SourceDock",&label)||!label||!*label)return nullptr;
    QAction *match=nullptr;
    for(auto *action:tools->actions())if(action->text()==QString::fromUtf8(label)){
        if(match)return nullptr;
        match=action;
    }
    return match&&match->isEnabled()?match:nullptr;
}
using NativeSourceDockPin=bool (*)(const char *,const char *);
static NativeSourceDockPin nativeSourceDockPin(){
    if(!frontendReady||!uiActive)return nullptr;
    auto *module=obs_get_module("source-dock");
    auto *library=module?obs_get_module_lib(module):nullptr;
    return library?reinterpret_cast<NativeSourceDockPin>(os_dlsym(library,"source_dock_pin_v1")):nullptr;
}
static bool pinSourceDock(const augment::QuickFindEntry &hit){
    if(hit.kind==augment::QuickFindEntry::Filter||hit.id.isEmpty())return false;
    const auto nativePin=nativeSourceDockPin();
    auto *action=sourceDockManagerAction();
    auto *module=obs_get_module("source-dock");
    auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));
    const char *addLabel=nullptr;
    if(!module||!main||(!nativePin&&(!action||!obs_module_get_locale_string(module,"Add",&addLabel)||!addLabel)))return false;
    auto *source=obs_get_source_by_uuid(hit.id.toUtf8().constData());
    if(!source)return false;
    if(obs_source_removed(source)||obs_source_get_type(source)==OBS_SOURCE_TYPE_FILTER){
        obs_source_release(source);return false;
    }
    const QString name=QString::fromUtf8(obs_source_get_name(source));
    const auto flags=obs_source_get_output_flags(source);
    const bool scene=obs_source_get_type(source)==OBS_SOURCE_TYPE_SCENE;
    augment::SourceDockPinOptions opts{bool(flags&OBS_SOURCE_VIDEO),bool(flags&OBS_SOURCE_AUDIO),
        bool(flags&OBS_SOURCE_CONTROLLABLE_MEDIA),scene};
    // Source Dock uses the chosen title as its native dock ID. Never replace
    // another dock, even when its label resembles the requested source.
    QSet<QString> used;
    for(auto *w:QApplication::allWidgets())if(auto *dock=qobject_cast<QDockWidget*>(w))used.insert(dock->objectName());
    QString title=name+" · pinned";
    for(int suffix=2;used.contains(title)&&suffix<=100;++suffix)title=name+" · pinned "+QString::number(suffix);
    if(name.isEmpty()||used.contains(title)){obs_source_release(source);return false;}
    if(nativePin){
        const bool created=nativePin(hit.id.toUtf8().constData(),title.toUtf8().constData());
        obs_source_release(source);
        auto *dock=created?main->findChild<QDockWidget*>(title):nullptr;
        if(dock&&dock->widget()&&dock->widget()->inherits("SourceDock")){
            if(dockTitleIcons)dockTitleIcons->refresh();
            dock->show();dock->raise();
            return true;
        }
        QMessageBox::information(main,"Pin to workspace","Source Dock declined the creation request.");
        return false;
    }
    QSet<QDialog*> prior;
    for(auto *dialog:main->findChildren<QDialog*>())prior.insert(dialog);
    action->trigger();
    QList<QDialog*> fresh;
    for(auto *dialog:main->findChildren<QDialog*>())
        if(!prior.contains(dialog)&&dialog->inherits("SourceDockSettingsDialog"))fresh.append(dialog);
    QPointer<QDialog> form=fresh.size()==1?fresh.first():nullptr;
    auto *add=form?augment::prepareSourceDockPin(form,name,title,QString::fromUtf8(addLabel),opts):nullptr;
    bool ok=false;
    if(add&&!obs_source_removed(source)&&QString::fromUtf8(obs_source_get_name(source))==name){
        add->click();
        auto *dock=main->findChild<QDockWidget*>(title);
        ok=dock&&dock->widget()&&dock->widget()->inherits("SourceDock");
        if(ok){
            if(form)form->close();
            obs_frontend_save();
            if(dockTitleIcons)dockTitleIcons->refresh();
            dock->show();dock->raise();
        }
    }
    obs_source_release(source);
    if(!ok)QMessageBox::information(main,"Pin to workspace",
        "The native Source Dock creation form could not be verified or the dock was not created. Use the Source Dock manager directly.");
    return ok;
}
// Resolve the selected native scene item from libobs, not row text or an
// inferred Qt model index. Multi-selection is intentionally ambiguous.
struct SelectedDockSource {obs_source_t *source=nullptr;unsigned count=0;};
static bool collectDockSelection(obs_scene_t*,obs_sceneitem_t *item,void *opaque){
    auto &result=*static_cast<SelectedDockSource*>(opaque);
    if(obs_sceneitem_selected(item)){
        ++result.count;
        if(result.count==1)result.source=obs_source_get_ref(obs_sceneitem_get_source(item));
    }
    if(obs_sceneitem_is_group(item)&&result.count<2)
        obs_scene_enum_items(obs_sceneitem_group_get_scene(item),collectDockSelection,opaque);
    return result.count<2;
}
static void installSourceDockAction(QMainWindow *main){
    auto *dock=main?main->findChild<QDockWidget*>("sourcesDock"):nullptr;
    auto *toolbar=dock?dock->findChild<QToolBar*>("sourcesToolbar"):nullptr;
    if(!toolbar||sourceDockAction)return;
    auto *action=new QAction(main->style()->standardIcon(QStyle::SP_TitleBarNormalButton),"Dock",toolbar);
    action->setObjectName("aftermarket-source-dock-action");
    action->setToolTip("Dock selected source controls");
    toolbar->addAction(action);sourceDockAction=action;
    if(auto *button=qobject_cast<QToolButton*>(toolbar->widgetForAction(action)))button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    QObject::connect(action,&QAction::triggered,action,[]{
        if(!frontendReady||!uiActive)return;
        auto *root=obs_frontend_preview_program_mode_active()?obs_frontend_get_current_preview_scene():obs_frontend_get_current_scene();
        SelectedDockSource selected;
        if(root){if(auto *scene=obs_scene_from_source(root))obs_scene_enum_items(scene,collectDockSelection,&selected);obs_source_release(root);}
        std::unique_ptr<obs_source_t,decltype(&obs_source_release)> source(selected.source,obs_source_release);
        auto *parent=static_cast<QWidget*>(obs_frontend_get_main_window());
        if(selected.count!=1||!source||obs_source_removed(source.get())){
            QMessageBox::information(parent,"Dock source","Select exactly one source first.");return;
        }
        if(augment::sourcePanelAvailable(source.get())){
            if(!augment::openSourcePanel(source.get()))QMessageBox::information(parent,"Dock source","The source did not open its control panel.");
            return;
        }
        augment::QuickFindEntry hit;hit.id=QString::fromUtf8(obs_source_get_uuid(source.get()));
        if(!nativeSourceDockPin()&&!sourceDockManagerAction()){
            QMessageBox::information(parent,"Dock source","This source has no custom panel. Install Source Dock to pin standard source controls.");return;
        }
        pinSourceDock(hit);
    });
}
static bool configureSourcePerformance(const augment::QuickFindEntry &hit){
    if(!frontendReady||!uiActive||hit.kind!=augment::QuickFindEntry::Source)return false;
    auto state=augment::SourcePerformance::inspect(hit.id);
    auto *parent=static_cast<QWidget*>(obs_frontend_get_main_window());
    if(!state.eligible)return false;
    if(state.blocked){
        QMessageBox::information(parent,"Off-air frame limit",
            "This source already has an external or duplicate Frame Interleave filter. Manage it in native Filters.");
        return false;
    }
    bool accepted=false;
    const int ms=QInputDialog::getInt(parent,"Off-air frame limit",
        "Minimum interval in milliseconds while OBS considers this source inactive.\n"
        "0 removes Aftermarket's filter. 100 ≈ 10 fps; 500 ≈ 2 fps.\n"
        "All previews of this source share the limit. Active sources bypass it.",
        state.managed&&state.enabled?state.intervalMs:0,0,1000,1,&accepted);
    if(!accepted)return false;
    if(!augment::SourcePerformance::setInterval(hit.id,ms)){
        QMessageBox::warning(parent,"Off-air frame limit","The source or its filter changed. No new limit was confirmed.");
        return false;
    }
    obs_frontend_save();
    return true;
}
static QList<augment::QuickFindEntry> notesCatalog(){
    augment::refreshQuickFindWatch();
    auto result=augment::collectObsQuickFind();
    if(contextNotes){
        contextNotes->reload();
        for(auto &entry:result)entry.note=contextNotes->get(augment::entryNoteKey(entry));
    }
    return result;
}
static bool openEntryNote(const augment::QuickFindEntry &entry){
    if(!uiActive||!frontendReady||!contextNotes||!augment::noteEntryExists(entry))return false;
    auto *main=static_cast<QWidget*>(obs_frontend_get_main_window());
    const auto collection=augment::noteCollection();
    augment::editContextNote(main,contextNotes,augment::entryNoteKey(entry),entry.name,
        [collection,entry]{return uiActive&&frontendReady&&collection==augment::noteCollection()&&augment::noteEntryExists(entry);},
        []{if(sourceInspector)sourceInspector->refresh();if(nativeNotes)nativeNotes->schedule();});
    return true;
}
using UnsceneReveal=bool (*)(const char *,const char *);
static UnsceneReveal unsceneReveal(){
    auto *module=obs_get_module("unscene");auto *library=module?obs_get_module_lib(module):nullptr;
    return library?reinterpret_cast<UnsceneReveal>(os_dlsym(library,"unscene_reveal_placement_v1")):nullptr;
}
// Optional, versioned Unscene service; same Qt GUI thread and runtime.
static QHash<QString,QPixmap> sharedPickerThumbnails(QWidget*consumer,const QStringList&names){
    using Request=bool (*)(QWidget*,const QStringList*,QHash<QString,QPixmap>*);
    QHash<QString,QPixmap> result;
    auto*module=obs_get_module("unscene");auto*library=module?obs_get_module_lib(module):nullptr;
    auto request=library?reinterpret_cast<Request>(os_dlsym(library,"unscene_picker_thumbnails_v1")):nullptr;
    if(!request)return result;
    QStringList ids;QHash<QString,QString> byName;
    for(const auto&name:names.mid(0,32)){
        auto*s=obs_get_source_by_name(name.toUtf8().constData());
        if(!s)continue;
        if(!obs_source_removed(s)&&(obs_source_get_output_flags(s)&OBS_SOURCE_VIDEO)){
            const auto id=QString::fromUtf8(obs_source_get_uuid(s));if(!id.isEmpty()){ids.append(id);byName.insert(name,id);}
        }
        obs_source_release(s);
    }
    QHash<QString,QPixmap> cached;
    if(request(consumer,&ids,&cached))for(auto it=byName.cbegin();it!=byName.cend();++it){auto pix=cached.value(it.value());if(!pix.isNull())result.insert(it.key(),pix);}
    return result;
}
static bool revealQuickFindPlacement(const augment::QuickFindEntry &entry){
    const auto reveal=unsceneReveal();if(!reveal)return false;
    for(const auto &placement:entry.placements)
        if(placement.key==entry.revealKey&&placement.mainCanvas&&placement.revealable&&augment::validateQuickFindPlacement(entry,placement))
            return reveal(placement.rootId.toUtf8().constData(),placement.key.toUtf8().constData());
    return false;
}
static void showQuickFind(){
    if(!uiActive||!frontendReady)return;
    auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));
    if(!main)return;
    if(!quickFind){
        quickFind=new augment::QuickFind(main,
            []{return notesCatalog();},
            [](const augment::QuickFindEntry &hit,augment::QuickFind::Action action){
                if(action==augment::QuickFind::PinSource)return pinSourceDock(hit);
                if(action==augment::QuickFind::Performance)return configureSourcePerformance(hit);
                if(action==augment::QuickFind::Note)return openEntryNote(hit);
                if(action==augment::QuickFind::RevealPlacement)return revealQuickFindPlacement(hit);
                return augment::performObsQuickFind(hit,action);
            },nativeSourceDockPin()!=nullptr||sourceDockManagerAction()!=nullptr,contextNotes!=nullptr);
        quickFind->setChangeProvider(augment::quickFindGeneration,[](bool active){if(active)augment::startQuickFindWatch();else augment::stopQuickFindWatch();});
    }
    quickFind->setRevealAvailable(unsceneReveal()!=nullptr);
    quickFind->open();
}
// OBS owns the keybinding and user-defined shortcut. No default global
// shortcut is imposed; this callback never touches Qt widgets from OBS's
// hotkey thread.
static void quickFindHotkeyCallback(void *,obs_hotkey_id,obs_hotkey_t *,bool pressed){
    if(!pressed)return;
    if(auto *app=QCoreApplication::instance())
        QMetaObject::invokeMethod(app,[]{showQuickFind();},Qt::QueuedConnection);
}
static void quickFindHotkeyState(obs_data_t *data,bool saving,void *){
    if(quickFindHotkey==OBS_INVALID_HOTKEY_ID||!data)return;
    constexpr auto key="aftermarket.quick_find.hotkey";
    if(saving){
        auto *bindings=obs_hotkey_save(quickFindHotkey);
        if(bindings){obs_data_set_array(data,key,bindings);obs_data_array_release(bindings);}
    }else{
        auto *bindings=obs_data_get_array(data,key);
        if(bindings){obs_hotkey_load(quickFindHotkey,bindings);obs_data_array_release(bindings);}
    }
}
static void restartHotkeyState(obs_data_t *data,bool saving,void *){
    if(restartHotkey==OBS_INVALID_HOTKEY_ID||!data)return;
    constexpr auto key="aftermarket.restart_obs.hotkey";
    if(saving){
        auto *bindings=obs_hotkey_save(restartHotkey);
        if(bindings){obs_data_set_array(data,key,bindings);obs_data_array_release(bindings);}
    }else{
        auto *bindings=obs_data_get_array(data,key);
        if(bindings){obs_hotkey_load(restartHotkey,bindings);obs_data_array_release(bindings);}
    }
}
static bool outputsBusy(){
    return restartingOutputs||obs_frontend_streaming_active()||obs_frontend_recording_active()||
        obs_frontend_replay_buffer_active()||obs_frontend_virtualcam_active();
}
static void requestRestart(){
    if(!frontendReady||!uiActive||restartPrompt||QApplication::activeModalWidget())return;
    auto *main=static_cast<QWidget*>(obs_frontend_get_main_window());
    if(!main)return;
    QScopedValueRollback<bool> guard(restartPrompt,true);
    if(outputsBusy()){
        QMessageBox::information(main,"Restart OBS","Stop streaming, recording, replay buffer and virtual camera before restarting OBS.");
        return;
    }
    // Sandboxed/temporary-mount launches require the original package
    // launcher and a host-side handoff, not the inner OBS executable.
    if(QFileInfo::exists("/.flatpak-info")||qEnvironmentVariableIsSet("APPIMAGE")||qEnvironmentVariableIsSet("SNAP")){
        QMessageBox::information(main,"Restart OBS","Automatic restart is not available for this packaged OBS launch. Close OBS and reopen it using its launcher.");
        return;
    }
    auto helper=QFileInfo(QString::fromUtf8(obs_get_module_binary_path(obs_current_module()))).absoluteDir().filePath("aftermarket-restart-helper"
#ifdef Q_OS_WIN
        ".exe"
#endif
    );
    const auto executable=QCoreApplication::applicationFilePath();
    if(!QFileInfo(helper).isExecutable()||!QFileInfo(executable).isExecutable()){
        QMessageBox::warning(main,"Restart OBS","The restart helper or OBS executable is unavailable. Reinstall the complete Aftermarket package.");
        return;
    }
    if(QMessageBox::question(main,"Restart OBS","Close and reopen OBS? Your current workspace will be saved by OBS. Outputs will not start automatically.",
        QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
    if(outputsBusy()||!frontendReady||!uiActive)return;
    restartHelper=helper;restartExecutable=executable;restartCwd=QDir::currentPath();
    restartArgs=augment::restartArguments(QCoreApplication::arguments().mid(1));
    restartRequest.request([main]{return main->close();});
}
static void restartHotkeyCallback(void *,obs_hotkey_id,obs_hotkey_t *,bool pressed){
    if(pressed)if(auto *app=QCoreApplication::instance())
        QMetaObject::invokeMethod(app,[]{requestRestart();},Qt::QueuedConnection);
}
static bool setHamburgerMenuBar(bool enabled) {
    if(!compactBar)return false;
    auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));
    if(!main)return !enabled;
    if(compactBar->enabled()==enabled)return true;
    return compactBar->setEnabled(main->menuBar(),enabled);
}
static bool setAudioMixerBackside(bool enabled) {
    if(!enabled&&mixerRetry)mixerRetry->cancel();
    if(!dockFaces)return false;
    auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    if(!main)return !enabled;
    auto *dock=main->findChild<QDockWidget*>("mixerDock");
    if(!dock)return !enabled;
    if(!enabled) {
        augment::ObsRouting::setWatchEnabled(false);
        frontAudio.reset(); // remove only our controls before restoring OBS front
        if(dockFaces->front(dock))dockFaces->detach(dock);
        if(dockTitleIcons)dockTitleIcons->refresh();
        return true;
    }
    if(dockFaces->front(dock))return true;
    auto levels=std::make_shared<augment::ObsSignalLevels>();
    auto *patchbay=new augment::AudioPatchbay(
        []{return augment::ObsRouting::list();},
        [](const QString &id,int track){return augment::ObsRouting::toggleTrack(id,track);},
        [](const QString &id,int mode){return augment::ObsRouting::setMonitoring(id,mode);},
        nullptr,
        [](const QString &id,int track,bool connected){
            return augment::ObsRouting::setTrack(id,track,connected);
        },
        [levels](const QVector<augment::RouteSource> &routes){
            return levels->sample(routes);
        },
        augment::ObsRouting::monitorOnlyAvailable()
    );
    patchbay->setMotionProvider([]{return controller&&controller->cachedMotionEnabled();});
    patchbay->setDeviceVisibilityFile(QDir(QFileInfo(stripConfigPath).absolutePath()).filePath("audio-device-visibility.json"));
    patchbay->setDeviceBackend(
        []{return augment::ObsRouting::deviceDestinations();},
        [](const QString &source,const QString &device,bool connected){
            const bool ok=augment::ObsRouting::setDeviceSend(source,device,connected);
            if(ok&&frontendReady)obs_frontend_save();
            return ok;
        });
    patchbay->setDeviceParameterWriter(
        [](const QString &source,const QString &device,augment::DeviceParameter parameter,double value){
            const bool ok=augment::ObsRouting::setDeviceParameter(source,device,parameter,value);
            if(ok&&frontendReady)obs_frontend_save();
            return ok;
        });
    if(!dockFaces->attach(dock,patchbay)){delete patchbay;return false;}
    augment::ObsRouting::setWatchEnabled(true);
    patchbay->setChangeProvider(augment::ObsRouting::generation);
    const QString settingsFile=QDir(QFileInfo(stripConfigPath).absolutePath())
        .filePath("front-audio-controls.json");
    frontAudio=std::make_unique<augment::FrontAudioControls>(
        settingsFile,
        []{return augment::NativeAudioSettings::list();},
        [](const QString &id,double pan){return augment::NativeAudioSettings::setPan(id,pan);},
        [](const QString &id,int ms){return augment::NativeAudioSettings::setOffsetMs(id,ms);},
        []{if(frontendReady)obs_frontend_save();}
    );
    auto* spatial=new augment::NativeSurroundControls(frontAudio.get());
    frontAudio->setChannelMenuExtension([spatial,main](QMenu* sub,const QString& uuid){
        spatial->populate(sub,uuid,main,[]{if(frontendReady)obs_frontend_save();});
    });
    frontAudio->setAdjustmentHistory(augment::makeMixerAdjustmentHistory());
    frontAudio->setOrderScene(mixerOrderScene());
    frontAudio->setChangeProvider(augment::ObsRouting::generation);
    frontAudio->attach(dockFaces->front(dock));
    auto *loudness=new augment::ObsMixerLoudness(QDir(QFileInfo(stripConfigPath).absolutePath()).filePath("mixer-loudness.ini"));
    if(!dockFaces->addFooterAccessory(dock,loudness))delete loudness;

    // One order store owned by the native front; the routing view consumes
    // UUID order without owning or rewriting any channel configuration.
    patchbay->setSourceOrderProvider([]{
        return frontAudio?frontAudio->channelOrder():QStringList{};
    });
    // A single native-title overflow holds the presentation toggle and all
    // advanced per-channel pan/sync editors. No second content header.
    auto *more=new augment::DockHeaderButton(augment::DockHeaderGlyph::More);
    more->setMotionProvider([]{return controller&&controller->cachedMotionEnabled();});
    more->setObjectName("aftermarket-mixer-more");
    more->setToolTip("Audio Mixer options and channel settings");
    more->setAccessibleName("Audio Mixer more options");
    auto *menu=new QMenu(more);
    menu->setObjectName("aftermarket-mixer-more-menu");
    more->setMenu(menu);
    more->setPopupMode(QToolButton::InstantPopup);
    QPointer<QDockWidget> safeDock=dock;
    QObject::connect(menu,&QMenu::aboutToShow,more,[menu,safeDock]{
        menu->clear();
        if(!safeDock||!dockFaces||!frontAudio)return;
        if(panels){
            panels->addCollapseAction(menu,safeDock);
            menu->addSeparator();
        }
        if(dockTitleIcons){
            dockTitleIcons->appendDockWindowActions(menu,safeDock);
            menu->addSeparator();
        }
        // Routing-specific controls belong in the same native dock overflow,
        // but only while the AudioBus face is visible. No duplicate header
        // row, no separate floating toolbar and no source/track mutations.
        if(dockFaces&&dockFaces->backVisible(safeDock)){
            auto *routing=dockFaces->back(safeDock);
            if(routing&&routing->objectName()=="aftermarket-audio-patchbay"){
                static_cast<augment::AudioPatchbay*>(routing)->populateRoutingMenu(menu);
                menu->addSeparator();
            }
        }
        if(auto *widget=safeDock->findChild<QWidget*>("aftermarket-mixer-loudness")){
            auto *sub=menu->addMenu("Output loudness");
            static_cast<augment::ObsMixerLoudness*>(widget)->populateMenu(sub);
        }
        auto *knobs=menu->addAction("Pan and sync as knobs");
        knobs->setCheckable(true);
        knobs->setChecked(frontAudio->knobs());
        QObject::connect(knobs,&QAction::triggered,menu,[](bool enabled){
            if(frontAudio)frontAudio->setKnobs(enabled);
        });
        menu->addSeparator();
        frontAudio->populateSettingsMenu(menu);
        augment::populateMixerGroups(menu,static_cast<QWidget*>(obs_frontend_get_main_window()),QDir(QFileInfo(stripConfigPath).absolutePath()).filePath("mixer-groups.json"));
    });
    if(dockFaces->addFrontAccessory(dock,more)){
        // In floating/narrow docks the native footer returns when the title
        // overflow hides, so no OBS button becomes unreachable.
        frontAudio->setMenuButton(more);
        frontAudio->setFooterHost(dock->findChild<QWidget*>("aftermarket-audiobus-controls"));
        if(dockTitleIcons)dockTitleIcons->refresh();
    }else delete more;
    // The small AudioBus button at the bottom switches between the two pages.
    // Do not stack the entire routing canvas under OBS's native mixer.
    return true;
}
static bool showSourceInspector(const augment::QuickFindEntry *entry=nullptr){
    if(!frontendReady||!uiActive||!sourceInspector)return false;
    auto *dock=qobject_cast<QDockWidget*>(sourceInspector->parentWidget());
    if(!dock)return false;
    if(entry&&!sourceInspector->inspect(*entry))return false;
    dock->show();dock->raise();sourceInspector->refresh();return true;
}
static void stopCustomUi(){
    if(dockLayouts)dockLayouts->setAdapters(nullptr,nullptr);
    if(historicalDiagnosticsEndpoint)historicalDiagnosticsEndpoint->setEnabled(false);
    delete historicalReview.data();
    if(cueImportEndpoint)cueImportEndpoint->setEnabled(false);
    if(midiManager)midiManager->suspend();
    // The recovery marker is written before this runs. Do not touch the OBS
    // scene collection, audio state, saved dock layout, or rules.json.
    if(controller)controller->setRuntimeSafeMode(true);
    delete inspector.data();
    if(healthStats)healthStats->setCommandField(nullptr);
    commandCenter.reset();
    sourceActions.clear();
    delete sourceDockAction.data();
    if(auto *main=static_cast<QWidget*>(obs_frontend_get_main_window())){
        for(auto *editor:main->findChildren<QDialog*>("aftermarket-note-editor"))delete editor;
        for(auto *editor:main->findChildren<QDialog*>("aftermarket-property-schema"))delete editor;
        for(auto *editor:main->findChildren<QDialog*>("aftermarket-output-monitor"))delete editor;
    }
    nativeNotes.reset();
    contextNotes.reset();
    if(sourceInspector){obs_frontend_remove_dock("aftermarket-source-inspector-dock");sourceInspector.clear();}
    augment::stopQuickFindWatch();
    delete quickFind.data();
    if(cueDeck){cueDeck->cancel();cueDeck->closeManager();}
    nativeSettings.reset(); // remove only plugin page from any open native Settings
    delete diagnosticsDashboard.data();
    healthStats.reset();setHealthResources(false);
    sourcePicker.reset(); // existing native picker dialogs finish normally
    if(panels)panels->restoreAll();
    mixerRetry.reset();
    actionStrip.reset(); // preserve desired state, restore Settings corner
    menuSettings.reset(); // restore OBS-owned menu corner
    augment::ObsRouting::setWatchEnabled(false);
    frontAudio.reset(); // remove pan/offset controls before original mixer is restored
    dockFaces.reset(); // unwrap original mixer widget before panel teardown
    dockTitleIcons.reset(); // remove only plugin-painted native title icons
    compactBar.reset(); // return original OBS QAction identities
    nativePluginIcons.reset(); // restore native source pixmaps and remove filter glyphs
    rowStripes.reset();
    nativeFilterGraph.reset();
    propertyPresetFooter.reset();
    propertyColumns.reset();
    propertySections.reset();
    transforms.reset();
    spatialTools.reset();
    spatialOutput.reset();
    panels.reset(); // return original center preview (if docked)
    uiActive=false;
    if(toolsMenu)toolsMenu->setState(false,frontendReady);
}
// Workspace editors/checkpoints may be stack-owned modal dialogs. Unwind
// their nested event loops before destroying the workspace in recovery.
static void restoreEmergencyUi(){
    if(!emergency||!emergency->active())return;
    if(inspector){
        auto *modal=qobject_cast<QDialog*>(QApplication::activeModalWidget());
        // QWidget::isAncestorOf stops at window boundaries. Modal dialogs
        // are windows but are still QObject-owned by the workspace.
        bool owned=false;
        for(QObject *p=modal;p;p=p->parent())if(p==inspector.data()){owned=true;break;}
        if(modal&&owned){
            modal->reject();
            QTimer::singleShot(0,[]{restoreEmergencyUi();});
            return;
        }
    }
    stopCustomUi();
    blog(LOG_WARNING,"[aftermarket] emergency safe mode enabled; native UI restored");
}
static bool startCustomUi(){
    if(uiActive)return true;
    if(!controller)return false;
    propertySections=std::make_unique<augment::PropertySections>(
        QFileInfo(stripConfigPath).dir().filePath("property-sections.ini"),[](QWidget *view){
            if(!frontendReady)return QString{};
            const auto collection=healthCollection(),target=augment::nativePropertyTargetScope(view);
            if(collection.isEmpty()||target.isEmpty())return QString{};
            return QString::number(collection.size())+":"+collection+":"+target;
        });
    propertySections->setEnabled(controller->collapsiblePropertyGroups());
    propertyColumns=std::make_unique<augment::PropertyColumns>();
    propertyColumns->setMode(controller->propertyColumns());
    propertyColumns->setColumnWidth(controller->propertyColumnWidth());
    propertyPresetFooter=std::make_unique<augment::PropertyPresetFooter>(QFileInfo(stripConfigPath).dir().filePath("property-presets.json"));
    nativeFilterGraph=std::make_unique<augment::NativeFilterGraph>(QFileInfo(stripConfigPath).dir().filePath("filter-graph-layouts.json"));
    nativeFilterGraph->setUnifiedTabs(controller->unifiedSourceEditor());
    nativePluginIcons=std::make_unique<augment::NativePluginIcons>(
        [](const QString &name)->QString{
            const auto bytes=name.toUtf8();
            OBSSourceAutoRelease source=obs_get_source_by_name(bytes.constData());
            if(!source||obs_source_removed(source)||obs_source_get_type(source)!=OBS_SOURCE_TYPE_INPUT)return {};
            return QString::fromUtf8(obs_source_get_unversioned_id(source));
        },
        [](const QVariant &value)->QString{
            if(value.metaType()!=QMetaType::fromType<OBSSource>())return {};
            OBSSource filter=value.value<OBSSource>();
            if(!filter||obs_source_removed(filter)||obs_source_get_type(filter)!=OBS_SOURCE_TYPE_FILTER)return {};
            return QString::fromUtf8(obs_source_get_unversioned_id(filter));
        });
    rowStripes=std::make_unique<augment::RowStripes>();
    rowStripes->configure(controller->listRowSettings());
    compactBar=std::make_unique<augment::MenuBarCompact>();
    actionStrip=std::make_unique<augment::ActionStrip>(stripConfigPath,
        []{return frontendReady&&nativeActions?nativeActions->snapshot():augment::StatusSnapshot{};},
        []{return frontendReady&&nativeActions?nativeActions->enumerateHotkeys():QList<augment::HotkeyChoice>{};},
        [](const QString &binding){return frontendReady&&nativeActions&&nativeActions->triggerHotkey(binding);},
        nullptr,
        []{
            QList<augment::LayoutChoice> result;
            if(frontendReady&&dockLayouts)
                for(const auto &layout:dockLayouts->snapshots())
                    result.append({layout.id,layout.name});
            return result;
        },
        [](const QString &id){
            return frontendReady&&dockLayouts&&dockLayouts->restore(id);
        },
        []{showQuickFind();},
        []{
            QList<augment::CueChoiceStrip> choices;
            if(frontendReady&&cueDeck)
                for(const auto &cue:cueDeck->cues())
                    choices.append({cue.id,cue.name});
            return choices;
        },
        [](const QString &id){return frontendReady&&uiActive&&cueDeck&&cueDeck->run(id,true);});
    // Global Motion already controls decorative animation. Use the same
    // current setting for native dock height and AudioBus page transitions.
    // Motion off preserves all original immediate UI behavior.
    auto uiMotion=[]{return controller&&controller->cachedMotionEnabled();};
    actionStrip->setMotionProvider(uiMotion);
    if(auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window())))
        if(auto *settings=main->findChild<QAction*>("action_Settings"))
            menuSettings=std::make_unique<augment::MenuSettingsCorner>(main->menuBar(),settings,uiMotion);

    panels=std::make_unique<augment::Panels>(nullptr,uiMotion,
        QFileInfo(stripConfigPath).absoluteDir().filePath("studio-view.ini"));
    // Repeated native layout changes resize OBS displays and acquire their
    // draw-info mutex. Keep decorative motion but use one final layout change
    // when an output is active or starting/stopping.
    panels->setLayoutMotionGuard([]{return !outputsBusy();});
    if(auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()))) {
        panels->enableFixedStudio(main);
        if(panels->setSourceToolbarAbove(main,true)) {
            auto *bar=main->findChild<QWidget*>("contextContainer");
            auto *preview=main->findChild<QWidget*>("preview");
            QPointer<QMainWindow> safe(main);
            QPointer<QWidget> target(preview);
            spatialOutput=std::make_unique<augment::SpatialOutput>();
            spatialTools=std::make_unique<augment::SpatialTools>(bar,preview,[safe,target]()->QSize{
                if(!safe||!target||!target->isVisible())return {};
                auto *zoom=safe->findChild<QComboBox*>("previewScalingMode");
                auto *lock=safe->findChild<QAction*>("actionLockPreview");
                auto *scale=safe->findChild<QLabel*>("previewScalePercent");
                if(!zoom||zoom->currentIndex()!=0||!lock||lock->isChecked()||!scale)return {};
                obs_video_info info{};
                if(!obs_get_video_info(&info))return {};
                const QSize canvas(int(info.base_width),int(info.base_height));
                const auto rect=augment::spatialCanvas(canvas,target->size(),target->devicePixelRatioF());
                bool valid=false;const auto caption=scale->text().trimmed();
                const int percent=caption.endsWith('%')?caption.chopped(1).toInt(&valid):-1;
                if(!valid||!rect.isValid()||qAbs(percent-int(std::floor(100*rect.width()*target->devicePixelRatioF()/canvas.width())))>1)return {};
                return canvas;
            },QGuiApplication::platformName()=="xcb",
            [](const QVector<augment::SpatialMark>& marks,QSize canvas,bool enabled){
                if(!spatialOutput)return false;
                if(enabled&&obs_frontend_preview_program_mode_active()){
                    spatialOutput->publish({},canvas,false);return false;
                }
                return spatialOutput->publish(marks,canvas,enabled);
            },[](QPointF point,std::function<void(QColor)> callback){
                if(!spatialOutput||obs_frontend_preview_program_mode_active()){if(callback)callback({});return;}
                spatialOutput->sample(point,std::move(callback));
            });
        }
    }
    if(auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window())))
        dockTitleIcons=std::make_unique<augment::DockTitleIcons>(
            main,panels.get(),QDir(QFileInfo(stripConfigPath).absolutePath())
                               .filePath("dock-title-settings.ini"));
    if(dockTitleIcons){
        if(dockLayouts)dockLayouts->setAdapters(panels.get(),dockTitleIcons->dimensions());
        dockTitleIcons->setSourceDockSettingsAction([]{return sourceDockManagerAction();});
        dockTitleIcons->setSourceDockPreviewSave([]{if(frontendReady&&uiActive)obs_frontend_save();});
    }
    dockFaces=std::make_unique<augment::DockFaces>(nullptr,uiMotion);
    if(auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window())))
        sourcePicker=std::make_unique<augment::SourcePicker>(
            main,QDir(QFileInfo(stripConfigPath).absolutePath())
                .filePath("source-picker.ini"));
    if(sourcePicker)sourcePicker->setThumbnailProvider(sharedPickerThumbnails);
    installSourceDockAction(qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window())));
    if(auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()))){
        healthStats=std::make_unique<augment::HealthStats>(main,QDir(QFileInfo(stripConfigPath).absolutePath()).filePath("health-stats.ini"),sampleHealth);
        healthStats->setTriageCallbacks({
            []{if(frontendReady&&uiActive&&toolsMenu)
                if(auto *a=toolsMenu->action(augment::ToolsMenu::Command::Diagnostics);a&&a->isEnabled())a->trigger();},
            []{if(frontendReady&&uiActive)augment::showOutputMonitor(static_cast<QWidget*>(obs_frontend_get_main_window()));},
            []{openHistoricalReview();},
            unmuteHealthMicrophone
        });
        setHealthResources(healthStats->enabled());
    }
    mixerRetry=std::make_unique<augment::DockAttachRetry>([]{return setAudioMixerBackside(true);});
    transforms=std::make_unique<augment::ObsTransformStyle>(
        static_cast<QWidget*>(obs_frontend_get_main_window()),
        []{return controller&&controller->modernTransformFrame();});
    controller->setRuntimeSafeMode(false);
    if(controller->hamburgerMenuBarEnabled()&&!setHamburgerMenuBar(true))
        blog(LOG_WARNING,"[aftermarket] hamburger menu bar unavailable in this layout");
    if(actionStrip->desiredEnabled()){
        auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));
        if(main&&!actionStrip->setEnabled(main->menuBar(),true))
            blog(LOG_WARNING,"[aftermarket] action strip unavailable in this layout");
    }
    if(frontendReady&&controller->mixerBacksideEnabled())mixerRetry->start();
    if(dockTitleIcons){
        augment::ObsSettingsPage::Services services;
        services.setMixer=[](bool enabled){return setAudioMixerBackside(enabled);};
        services.setHamburger=[](bool enabled){return setHamburgerMenuBar(enabled);};
        services.setActionStrip=[](bool enabled){
            auto *main=qobject_cast<QMainWindow*>(
                static_cast<QWidget*>(obs_frontend_get_main_window()));
            if(!main||!actionStrip)return false;
            return actionStrip->setEnabled(main->menuBar(),enabled);
        };
        services.actionStripEnabled=[]{
            return actionStrip&&actionStrip->desiredEnabled();
        };
        services.editActionStrip=[](QWidget *owner){
            if(!actionStrip)return;
            auto *main=qobject_cast<QMainWindow*>(
                static_cast<QWidget*>(obs_frontend_get_main_window()));
            if(main)actionStrip->showEditor(owner,main->menuBar());
        };
        services.setPropertyColumns=[](int mode){if(propertyColumns)propertyColumns->setMode(mode);};
        services.setPropertyColumnWidth=[](int width){if(propertyColumns)propertyColumns->setColumnWidth(width);};
        services.setUnifiedSourceEditor=[](bool enabled){if(nativeFilterGraph)nativeFilterGraph->setUnifiedTabs(enabled);};
        services.setPropertySections=[](bool enabled){
            if(propertySections)propertySections->setEnabled(enabled);
        };
        services.setRowStripes=[](const QJsonObject &settings){
            if(rowStripes)rowStripes->configure(settings);
        };
        services.compactSourcePickerEnabled=[]{
            return sourcePicker&&sourcePicker->enabled();
        };
        services.setCompactSourcePicker=[](bool enabled){
            return sourcePicker&&sourcePicker->setEnabled(enabled);
        };
        services.healthPlacement=[]{return healthStats?int(healthStats->placement()):0;};
        services.setHealthPlacement=[](int value){return healthStats&&healthStats->setPlacement(static_cast<augment::HealthPlacement>(value));};
        services.diskWarningGiB=[]{return healthStats?healthStats->diskWarningGiB():5;};
        services.setDiskWarningGiB=[](int value){return healthStats&&healthStats->setDiskWarningGiB(value);};
        services.micWarnings=[]{return healthStats&&healthStats->micWarnings();};
        services.setMicWarnings=[](bool value){return healthStats&&healthStats->setMicWarnings(value);};
        services.healthStatsEnabled=[]{return healthStats&&healthStats->enabled();};
        services.setHealthStats=[](bool enabled){
            if(!healthStats||!healthStats->setEnabled(enabled))return false;
            setHealthResources(enabled);return true;
        };
        services.openWorkspace=[]{
            if(!frontendReady||!uiActive||!toolsMenu)return;
            if(auto *workspace=toolsMenu->action(augment::ToolsMenu::Command::Workspace))
                if(workspace->isEnabled())workspace->trigger();
        };
        nativeSettings=std::make_unique<augment::ObsSettingsPage>(
            *controller,*dockTitleIcons,std::move(services));
    }
    uiActive=true;
    contextNotes=std::make_shared<augment::ContextNotes>(QFileInfo(stripConfigPath).dir().filePath("context-notes.json"));
    if(auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()))){
        nativeNotes=std::make_unique<augment::NativeNotes>(main,contextNotes,openEntryNote);
        auto *dock=new augment::SourceInspectorDock(main,QFileInfo(stripConfigPath).dir().filePath("property-presets.json"),contextNotes);
        if(obs_frontend_add_dock_by_id("aftermarket-source-inspector-dock","Source Inspector",dock))sourceInspector=dock;
        else delete dock;
    }
    if(auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window())))
        commandCenter=std::make_unique<augment::CommandCenter>(main,
            []{return frontendReady&&uiActive?notesCatalog():QList<augment::QuickFindEntry>{};},
            [](const auto &hit){
                if(!frontendReady||!uiActive)return false;
                if(hit.kind==augment::QuickFindEntry::Source&&sourceInspector)return showSourceInspector(&hit);
                return augment::performObsQuickFind(hit,augment::QuickFind::Default);
            },
            []{
                QList<augment::CommandChoice> result;
                if(!frontendReady||!uiActive)return result;
                result.append({"workspace","Open Workspace","Aftermarket",false});
                result.append({"output-monitor","Production output monitor","Aftermarket",false});
                if(rhythmTriggers&&(obs_get_module("jkps")||rhythmTriggers->hasConfiguration()))
                    result.append({"rhythm-triggers","Rhythm cue triggers","Aftermarket",false});
                if(dockLayouts){
                    for(const auto &layout:dockLayouts->snapshots())
                        result.append({"workspace-layout:"+layout.id,"Switch workspace: "+layout.name,"Workspace layouts",false});
                    if(dockLayouts->canUndo())result.append({"workspace-undo","Undo workspace switch","Workspace layouts",false});
                }
                result.append({"find","Find Sources","Aftermarket",false});
                if(pluginExplorerAction())result.append({"plugins","Open Plugin Manager","Pluginarium",false});
                if(sourceInspector)result.append({"inspect","Source Inspector","Aftermarket",false});
                if(frontAudio)result.append(augment::mixerGroupCommands(QDir(QFileInfo(stripConfigPath).absolutePath()).filePath("mixer-groups.json")));
                result.append(sourceActions.discover(actionCollection()));
                if(nativeActions)for(const auto &key:nativeActions->enumerateHotkeys())
                    result.append({key.binding,key.label,key.group,true});
                return result;
            },
            [](const QString &id){
                if(!frontendReady||!uiActive)return false;
                using Command=augment::ToolsMenu::Command;
                if(id=="inspect")return showSourceInspector();
                if(id=="plugins")return toolsMenu&&toolsMenu->openPluginExplorer();
                if(id=="rhythm-triggers"){
                    auto *action=toolsMenu?toolsMenu->action(Command::RhythmTriggers):nullptr;
                    if(!action||!action->isEnabled()||!rhythmTriggers)return false;
                    action->trigger();return true;
                }
                if(id=="output-monitor"){
                    augment::showOutputMonitor(static_cast<QWidget*>(obs_frontend_get_main_window()));return true;
                }
                if(id=="workspace-undo")return dockLayouts&&dockLayouts->undo();
                if(id.startsWith("workspace-layout:"))return dockLayouts&&dockLayouts->restore(id.mid(17));
                if(id=="workspace"||id=="find"){
                    auto *action=toolsMenu?toolsMenu->action(id=="workspace"?Command::Workspace:Command::Find):nullptr;
                    if(!action||!action->isEnabled())return false;
                    action->trigger();return true;
                }
                if(id.startsWith("source-action:")){
                    const bool ok=sourceActions.run(id,actionCollection());
                    if(!ok)QMessageBox::warning(static_cast<QWidget*>(obs_frontend_get_main_window()),
                        "Source action","The source or action changed, or the request was refused. Reopen the command field.");
                    return ok;
                }
                if(id.startsWith("mixer-group:")){
                    const bool ok=frontAudio&&augment::runMixerGroupCommand(QDir(QFileInfo(stripConfigPath).absolutePath()).filePath("mixer-groups.json"),id);
                    if(!ok)QMessageBox::warning(static_cast<QWidget*>(obs_frontend_get_main_window()),"Mixer group","The group changed or could not be applied. Open the command field again.");
                    return ok;
                }
                return nativeActions&&nativeActions->triggerHotkey(id);
            },openEntryNote,[](const augment::QuickFindEntry &hit){
                if(!frontendReady||!uiActive)return false;
                auto *parent=static_cast<QWidget*>(obs_frontend_get_main_window());
                const auto schema=augment::inspectObsProperties(hit);
                if(!schema){
                    QMessageBox::warning(parent,"Inspect properties","This source or filter is no longer available.");
                    return false;
                }
                auto *dialog=new QDialog(parent);
                dialog->setObjectName("aftermarket-property-schema");
                dialog->setAttribute(Qt::WA_DeleteOnClose);
                dialog->setWindowTitle("OBS property keys");
                auto *layout=new QVBoxLayout(dialog);
                auto *body=new QPlainTextEdit(dialog);body->setReadOnly(true);body->setPlainText(*schema);
                layout->addWidget(body);
                auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,dialog);
                QObject::connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::close);
                layout->addWidget(buttons);
                dialog->resize(640,420);dialog->show();
                return true;
            });
    if(healthStats&&commandCenter)healthStats->setCommandField(commandCenter->launcher());
    if(toolsMenu)toolsMenu->setState(true,frontendReady);
    if(cueImportEndpoint)cueImportEndpoint->setEnabled(frontendReady);
    if(historicalDiagnosticsEndpoint)historicalDiagnosticsEndpoint->setEnabled(frontendReady);
    if(midiManager&&frontendReady)midiManager->setContext(actionCollection(),true);
    return true;
}
static void cleanupUi(){
    stopCustomUi();
    emergency.reset(); // remove key filter before deleting the tool actions
    delete cueImportEndpoint.data();
    delete historicalDiagnosticsEndpoint.data();
    toolsMenu.reset();
    cueDeck.reset();
    dockLayouts.reset();
}
static void frontendEvent(enum obs_frontend_event event, void *) {
    if(frontAudio){
        if(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP)
            frontAudio->setOrderScene({});
        else if(event==OBS_FRONTEND_EVENT_SCENE_CHANGED||event==OBS_FRONTEND_EVENT_TRANSITION_STOPPED||event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED||event==OBS_FRONTEND_EVENT_FINISHED_LOADING)
            frontAudio->setOrderScene(mixerOrderScene());
    }

    if(spatialTools&&(event==OBS_FRONTEND_EVENT_SCENE_CHANGED||
       event==OBS_FRONTEND_EVENT_PREVIEW_SCENE_CHANGED||event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||
       event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP||event==OBS_FRONTEND_EVENT_STUDIO_MODE_ENABLED||
       event==OBS_FRONTEND_EVENT_STUDIO_MODE_DISABLED||event==OBS_FRONTEND_EVENT_EXIT))
        spatialTools->reset();
    if(midiManager){
        if(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP||event==OBS_FRONTEND_EVENT_EXIT)midiManager->suspend();
        if(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED&&frontendReady&&uiActive)midiManager->setContext(actionCollection(),true);
    }
    if(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||
       event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP){
        if(cueDeck)cueDeck->cancel();
        delete diagnosticsDashboard.data();
        delete historicalReview.data();
    }
    if(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||
       event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP)
        sourceActions.clear();
    if(commandCenter&&(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP)){
        commandCenter->invalidateCollection();
        if(auto *main=static_cast<QWidget*>(obs_frontend_get_main_window()))
            for(auto *editor:main->findChildren<QDialog*>("aftermarket-property-schema"))editor->close();
    }
    if(quickFind&&(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP))
        quickFind->invalidateCollection();
    if(cueDeck&&event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED)cueDeck->refreshPage();
    switch(event){
      case OBS_FRONTEND_EVENT_STREAMING_STARTING:case OBS_FRONTEND_EVENT_STREAMING_STOPPING:restartingOutputs|=1;break;
      case OBS_FRONTEND_EVENT_STREAMING_STARTED:case OBS_FRONTEND_EVENT_STREAMING_STOPPED:restartingOutputs&=~1u;break;
      case OBS_FRONTEND_EVENT_RECORDING_STARTING:case OBS_FRONTEND_EVENT_RECORDING_STOPPING:restartingOutputs|=2;break;
      case OBS_FRONTEND_EVENT_RECORDING_STARTED:case OBS_FRONTEND_EVENT_RECORDING_STOPPED:restartingOutputs&=~2u;break;
      case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STARTING:case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STOPPING:restartingOutputs|=4;break;
      case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STARTED:case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STOPPED:restartingOutputs&=~4u;break;
      default:break;
    }
    if(nativeActions&&event!=OBS_FRONTEND_EVENT_EXIT)nativeActions->onFrontendEvent(event);
    if(nativeNotes&&event!=OBS_FRONTEND_EVENT_EXIT)nativeNotes->schedule();
    if(sourceInspector){
        if(event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING||event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP)
            sourceInspector->clearSelection();
        else if(event==OBS_FRONTEND_EVENT_SCENE_CHANGED||event==OBS_FRONTEND_EVENT_PREVIEW_SCENE_CHANGED||
                event==OBS_FRONTEND_EVENT_STUDIO_MODE_ENABLED||event==OBS_FRONTEND_EVENT_STUDIO_MODE_DISABLED||
                event==OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED)
            sourceInspector->refresh();
    }
    if(event==OBS_FRONTEND_EVENT_THEME_CHANGED&&controller)controller->refreshTextures();
    if(event==OBS_FRONTEND_EVENT_FINISHED_LOADING){
        frontendReady=true;
        augment::ObsRouting::setHistoryEnabled(true);
        if(midiManager&&uiActive)midiManager->setContext(actionCollection(),true);
        if(toolsMenu)toolsMenu->setState(uiActive,frontendReady);
        if(cueImportEndpoint)cueImportEndpoint->setEnabled(uiActive&&frontendReady);
        if(historicalDiagnosticsEndpoint)historicalDiagnosticsEndpoint->setEnabled(uiActive&&frontendReady);
        if(actionStrip)actionStrip->refresh();
        if(uiActive&&controller&&controller->mixerBacksideEnabled()&&mixerRetry)
            mixerRetry->start();
    }
    if (event==OBS_FRONTEND_EVENT_EXIT) {
        restartRequest.exitAccepted([]{
            const QStringList args=QStringList{QString::number(QCoreApplication::applicationPid()),restartExecutable,restartCwd}+restartArgs;
            const bool launched=QProcess::startDetached(restartHelper,args,restartCwd);
            blog(launched?LOG_INFO:LOG_ERROR,"[aftermarket] Restart helper %s",launched?"launched":"could not launch");
            return launched;
        });
        frontendReady=false;
        augment::ObsRouting::setHistoryEnabled(false);
        rhythmTriggers.reset();
        cleanupUi();
        if(controller){controller->setMeterProvider({});controller->setAudioProvider({});}
        audio.reset();
        midiManager.reset();
        nativeActions.reset();
    }
}
MODULE_EXPORT const char *obs_module_name(void) { return "Aftermarket"; }
MODULE_EXPORT const char *obs_module_description(void) { return "Native OBS interface customization, workspace controls and audio routing"; }
// Use the same native collection filename identity as mixer groups. A
// display-name change is not a new collection; copies have separate tokens.
static QString cueCollection(){
    auto *cfg=obs_frontend_get_user_config();
    const auto *token=cfg?config_get_string(cfg,"Basic","SceneCollectionFile"):nullptr;
    return token?QString::fromUtf8(token):QString{};
}
static bool cueAudio(obs_source_t *source){
    return source&&!obs_source_removed(source)&&!obs_obj_is_private(source)&&
        obs_source_get_type(source)==OBS_SOURCE_TYPE_INPUT&&
        (obs_source_get_output_flags(source)&OBS_SOURCE_AUDIO);
}
static bool cueScene(obs_source_t *source){
    if(!source||obs_source_removed(source)||obs_source_get_type(source)!=OBS_SOURCE_TYPE_SCENE)return false;
    auto *canvas=obs_source_get_canvas(source);
    if(!canvas)return false;
    const bool main=bool(obs_canvas_get_flags(canvas)&MAIN);
    obs_canvas_release(canvas);
    return main;
}
static QList<augment::NativeCueChoice> nativeCueChoices(const QString &groupFile){
    QList<augment::NativeCueChoice> out;
    const auto scope=cueCollection();if(scope.isEmpty())return out;
    obs_frontend_source_list scenes{};obs_frontend_get_scenes(&scenes);
    for(size_t i=0;i<scenes.sources.num;++i){
        auto *source=scenes.sources.array[i];if(!cueScene(source))continue;
        const auto id=QString::fromUtf8(obs_source_get_uuid(source)),name=QString::fromUtf8(obs_source_get_name(source));
        if(!id.isEmpty())out.append({{"scene",id,0,scope},"Switch to "+name,"Scenes (preview in Studio Mode)"});
    }
    obs_frontend_source_list_free(&scenes);
    struct AudioChoices{QList<augment::NativeCueChoice> &out;QString scope;};
    AudioChoices data{out,scope};
    obs_enum_sources([](void *opaque,obs_source_t *source){
        if(!cueAudio(source))return true;
        auto &data=*static_cast<AudioChoices*>(opaque);
        const auto id=QString::fromUtf8(obs_source_get_uuid(source)),name=QString::fromUtf8(obs_source_get_name(source));
        if(id.isEmpty())return true;
        for(const auto &action:QList<QPair<QString,QString>>{{"mute","Mute "},{"unmute","Unmute "},{"toggle","Toggle mute: "}})
            data.out.append({{"source_mute",id+":"+action.first,0,data.scope},action.second+name,"Audio sources"});
        return true;
    },&data);
    for(const auto &command:augment::mixerGroupCommands(groupFile))
        out.append({{"mixer_group",command.id,0,scope},command.label,command.group});
    return out;
}
static QString nativeCueDispatch(const QString &groupFile,const augment::CueStep &step,bool apply){
    if(!frontendReady||!uiActive)return "Aftermarket unavailable";
    if(step.collection.isEmpty()||cueCollection()!=step.collection)return "Action unavailable in current scene collection";
    if(step.type=="mixer_group"){
        if(!augment::validateMixerGroupCommand(groupFile,step.target))return "Mixer group unavailable, member missing or gain limit exceeded";
        if(apply&&!augment::runMixerGroupCommand(groupFile,step.target))return "Mixer group dispatch failed";
        return {};
    }
    if(step.type=="scene"){
        OBSSourceAutoRelease source=obs_get_source_by_uuid(step.target.toUtf8().constData());
        if(!cueScene(source))return "Scene unavailable in current collection";
        obs_frontend_source_list scenes{};obs_frontend_get_scenes(&scenes);
        bool present=false;for(size_t i=0;i<scenes.sources.num;++i)if(scenes.sources.array[i]==source)present=true;
        obs_frontend_source_list_free(&scenes);
        if(!present)return "Scene unavailable in current collection";
        if(apply){
            if(obs_frontend_preview_program_mode_active())obs_frontend_set_current_preview_scene(source);
            else obs_frontend_set_current_scene(source);
        }
        return {};
    }
    if(step.type=="source_mute"){
        const auto parts=step.target.split(':');
        if(parts.size()!=2)return "Invalid source mute action";
        OBSSourceAutoRelease source=obs_get_source_by_uuid(parts[0].toUtf8().constData());
        if(!cueAudio(source))return "Missing audio source";
        if(parts[1]!="mute"&&parts[1]!="unmute"&&parts[1]!="toggle")return "Invalid source mute action";
        if(apply){
            const bool desired=parts[1]=="toggle"?!obs_source_muted(source):parts[1]=="mute";
            obs_source_set_muted(source,desired);
            if(obs_source_muted(source)!=desired)return "Source mute readback failed";
            obs_frontend_save();
        }
        return {};
    }
    return "Unsupported native action";
}
MODULE_EXPORT bool obs_module_load(void) {
    auto *app = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (!app) {
        blog(LOG_ERROR, "[aftermarket] requires the OBS Qt application instance");
        return false;
    }
    if (app->thread() != QThread::currentThread()) {
        blog(LOG_ERROR, "[aftermarket] module load must run on the GUI thread");
        return false;
    }
    char *raw = obs_module_config_path("rules.json");
    if (!raw) {
        blog(LOG_ERROR, "[aftermarket] could not resolve the module configuration directory");
        return false;
    }
    const QString file = QString::fromUtf8(raw);
    bfree(raw);
    const QString folder=QFileInfo(file).absolutePath();
    // Refuse a side-by-side upgrade rather than load duplicate UI adapters.
    const auto profile=QFileInfo(folder).dir().absoluteFilePath("..");
    if(obs_get_module("obs-ui-augment")||
       QFileInfo::exists(QDir(profile).filePath("plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so"))){
        blog(LOG_ERROR,"[aftermarket] remove the old obs-ui-augment installation before upgrading");
        return false;
    }
    QString migrationError;
    if(!augment::prepareConfigIdentity(folder,&migrationError)){
        blog(LOG_ERROR,"[aftermarket] %s",qPrintable(migrationError));
        return false;
    }
    augment::registerSpatialOutput();
    stripConfigPath=QDir(folder).filePath("action-strip.json");
    auto *mainWindow=qobject_cast<QMainWindow*>(
        static_cast<QWidget*>(obs_frontend_get_main_window()));
    dockLayouts=std::make_unique<augment::DockLayouts>(
        QDir(folder).filePath("dock-layouts.json"),mainWindow);
    nativeActions=std::make_unique<augment::NativeActionBridge>();
    midiManager=std::make_unique<augment::MidiManager>(folder,*nativeActions);
    cueDeck=std::make_unique<augment::CueDeck>(
        QDir(folder).filePath("cue-deck.json"),
        []{
            QList<augment::CueChoice> list;
            if(frontendReady&&dockLayouts)
                for(const auto &layout:dockLayouts->snapshots())
                    list.append({layout.id,layout.name,"Dock layouts"});
            return list;
        },
        [](const QString &id){return frontendReady&&dockLayouts&&dockLayouts->restore(id);},
        []{
            QList<augment::CueChoice> list;
            if(frontendReady&&nativeActions)
                for(const auto &key:nativeActions->enumerateHotkeys())
                    list.append({key.binding,key.label,key.group});
            return list;
        },
        [](const QString &id){return frontendReady&&nativeActions&&nativeActions->triggerHotkey(id);});
    const auto cueGroupFile=QDir(folder).filePath("mixer-groups.json");
    cueDeck->setNativeActions([cueGroupFile]{
        return frontendReady&&uiActive?nativeCueChoices(cueGroupFile):QList<augment::NativeCueChoice>{};
    },[cueGroupFile](const augment::CueStep &step,bool apply){return nativeCueDispatch(cueGroupFile,step,apply);});
    cueDeck->setRecipeDispatch([](const QString &payload,bool apply)->QString{
        if(!frontendReady||!uiActive)return "Aftermarket unavailable";
        auto *main=static_cast<QWidget*>(obs_frontend_get_main_window());
        auto result=synapse::cue_v1::call(main,synapse::cue_v1::action_endpoint,apply?"apply":"validate",payload);
        return result.ok?QString{}:result.message.isEmpty()?QString("Soma recipe refused"):result.message;
    });
    rhythmTriggers=std::make_unique<mqr::RhythmTriggers>("aftermarket_rhythm_triggers_v1","Aftermarket Rhythm Cue Triggers",
        []{QList<QPair<QString,QString>> out;if(cueDeck)for(const auto& cue:cueDeck->cues())out.append({cue.id,cue.name});return out;},
        [](const QString& id){return frontendReady&&uiActive&&cueDeck&&!cueDeck->running()&&cueDeck->run(id);});
    quickFindHotkey=obs_hotkey_register_frontend("aftermarket.quick_find",
        "Aftermarket: Quick Find sources and filters",quickFindHotkeyCallback,nullptr);
    obs_frontend_add_save_callback(quickFindHotkeyState,nullptr);
    restartHotkey=obs_hotkey_register_frontend("aftermarket.restart_obs","Aftermarket: Restart OBS",restartHotkeyCallback,nullptr);
    obs_frontend_add_save_callback(restartHotkeyState,nullptr);
    auto *main=static_cast<QWidget*>(obs_frontend_get_main_window());
    emergency=std::make_unique<augment::EmergencyRecovery>(
        QDir(folder).filePath("safe-mode.flag"),main,
        []{
            // Do not delete dock/menu widgets inside an active QMenu signal
            // or a keyboard event filter; the marker is already on disk.
            QTimer::singleShot(0,[] {
                restoreEmergencyUi();
            });
        },
        []{return startCustomUi();});
    controller = new augment::Controller(file, nullptr, [](const QString &message) {
        blog(LOG_INFO, "[aftermarket] %s", qPrintable(message));
    },emergency->active());
    audio=std::make_unique<augment::ObsAudio>();
    controller->setAudioProvider([](const QWidget *w){return audio?audio->level(w):std::optional<float>{};},
        []{if(audio)audio->clear();});
    controller->setMeterProvider([](const QWidget *w){return audio?audio->sample(w):std::optional<augment::MeterReading>{};});
    toolsMenu=std::make_unique<augment::ToolsMenu>(
        static_cast<QAction*>(obs_frontend_add_tools_menu_qaction("Aftermarket")));
    using Command=augment::ToolsMenu::Command;
    toolsMenu->setPluginExplorer(pluginExplorerAction);
    toolsMenu->setRhythmAvailability([]{
        return obs_get_module("jkps")!=nullptr||(rhythmTriggers&&rhythmTriggers->hasConfiguration());
    });
    auto *workspaceAction=toolsMenu->action(Command::Workspace);
    if(workspaceAction)QObject::connect(workspaceAction,&QAction::triggered,controller,[]{
        if(!uiActive||!frontendReady)return;
        auto *main=qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));
        if(!main)return;
        QPointer<QMainWindow> safeMain=main;
        if(!inspector)inspector=new augment::Inspector(*controller,main,
            panels.get(),propertySections.get(),setAudioMixerBackside,rowStripes.get(),compactBar.get(),actionStrip.get(),
            dockLayouts.get(),cueDeck.get(),
            [safeMain](QWidget *owner){
                if(!safeMain||!frontendReady||!uiActive)return;
                const auto folder=QFileInfo(stripConfigPath).absolutePath();
                augment::WorkspaceCheckpoints checkpoints(folder,safeMain,[folder]{return captureCheckpointScene(folder);});
                augment::WorkspaceCheckpoints::CompanionBackup companion;
                if(collectionManagerActionAvailable("backup_scene_collection"))
                    companion=[folder](const auto &saved){return backupCheckpointCompanion(folder,saved);};
                checkpoints.showManager(owner,companion);
            },collectionManagerActionAvailable("scene_collection_manager")?std::function<void()>([]{
                if(collectionManagerActionAvailable("scene_collection_manager"))
                    nativeActions->triggerHotkey(augment::NativeActionBridge::binding("frontend","","scene_collection_manager"));
            }):std::function<void()>{},
            [safeMain](const QString &category){
                if(!safeMain||!frontendReady||!uiActive||!nativeSettings)return;
                auto *settings=safeMain->findChild<QAction*>("action_Settings");
                if(!settings||!settings->isEnabled())return;
                if(!nativeSettings->openCategory(category,[settings]{settings->trigger();}))
                    blog(LOG_WARNING,"[aftermarket] Unable to open native Settings category");
            });
        inspector->show();inspector->raise();inspector->activateWindow();
    });
    if(auto *rhythmAction=toolsMenu->action(Command::RhythmTriggers))
        QObject::connect(rhythmAction,&QAction::triggered,controller,[]{
            // Open after the native menu or Command Center has closed.
            QTimer::singleShot(0,[]{if(frontendReady&&uiActive&&rhythmTriggers)rhythmTriggers->open();});
        });
    if(auto *cueAction=toolsMenu->action(Command::CueDeck))
        QObject::connect(cueAction,&QAction::triggered,controller,[]{
            if(!uiActive||!frontendReady||!toolsMenu)return;
            auto *workspace=toolsMenu->action(augment::ToolsMenu::Command::Workspace);
            if(!workspace||!workspace->isEnabled())return;
            workspace->trigger();
            if(inspector)inspector->selectCueDeck();
        });
    if(mainWindow){
        historicalDiagnosticsEndpoint=new QAction(mainWindow);
        historicalDiagnosticsEndpoint->setObjectName("aftermarket-historical-diagnostics-v1");
        historicalDiagnosticsEndpoint->setEnabled(uiActive&&frontendReady);
        QObject::connect(historicalDiagnosticsEndpoint,&QAction::triggered,controller,[]{openHistoricalReview();});
    }
    if(mainWindow)cueImportEndpoint=synapse::cue_v1::register_endpoint(mainWindow,synapse::cue_v1::import_endpoint,
        [](const QString &operation,const QString &payload,const QString &name)->synapse::cue_v1::Result{
            if(operation!="save"||!frontendReady||!uiActive||!cueDeck||cueDeck->running()||!toolsMenu)
                return {false,"Cue Deck unavailable or busy."};
            auto *main=static_cast<QWidget*>(obs_frontend_get_main_window());
            const auto checked=synapse::cue_v1::call(main,synapse::cue_v1::action_endpoint,"validate",payload);
            if(!checked.ok)return checked;
            const auto id=cueDeck->addCue(name,{{"soma_recipe_v1",payload,0}});
            if(id.isEmpty())return {false,"Cannot save cue. Check name, duplicates and storage limits."};
            if(actionStrip)actionStrip->refresh();
            if(auto *open=toolsMenu->action(augment::ToolsMenu::Command::CueDeck);open&&open->isEnabled())
                open->trigger();
            cueDeck->selectCue(id);
            return {true,"Saved to Aftermarket Cue Deck. Nothing executed."};
        });
    if(auto *commandAction=toolsMenu->action(Command::CommandCenter))
        QObject::connect(commandAction,&QAction::triggered,controller,[]{
            QTimer::singleShot(0,[]{if(frontendReady&&uiActive&&commandCenter)commandCenter->open();});
        });
    if(auto *midi=toolsMenu->action(Command::Midi))
        QObject::connect(midi,&QAction::triggered,controller,[]{
            if(frontendReady&&uiActive&&midiManager)midiManager->show(static_cast<QWidget*>(obs_frontend_get_main_window()));
        });
    auto *findAction=toolsMenu->action(Command::Find);
    blog(LOG_INFO,"[aftermarket] AFTERMARKET_QUICK_FIND_20261123 registered=%d",findAction?1:0);
    if(findAction)QObject::connect(findAction,&QAction::triggered,controller,[]{
        // The tools menu can still be closing when this signal arrives.
        QTimer::singleShot(0,[]{showQuickFind();});
    });
    if(auto *restartAction=toolsMenu->action(Command::Restart))
        QObject::connect(restartAction,&QAction::triggered,controller,[]{QTimer::singleShot(0,[]{requestRestart();});});
    if(auto *diagnostics=toolsMenu->action(Command::Diagnostics))
        QObject::connect(diagnostics,&QAction::triggered,controller,[]{
            QTimer::singleShot(0,[]{
                if(!frontendReady||!uiActive)return;
                auto *main=static_cast<QWidget*>(obs_frontend_get_main_window());
                if(!main)return;
                if(!diagnosticsDashboard){
                    diagnosticsDashboard=new augment::DiagnosticsDashboard(main,
                        []{return augment::pluginDiagnosticsSnapshot();},[]{
                            if(!healthResources)return std::optional<augment::GpuMemorySample>{};
                            auto *path=obs_frontend_get_current_record_output_path();
                            const QString directory=path?QString::fromUtf8(path):QString{};
                            if(path)bfree(path);
                            return healthResources->latest(directory).gpuMemory;
                        },historicalRecordingHealth,[]{return obs_frontend_recording_active();});
                    diagnosticsDashboard->setAttribute(Qt::WA_DeleteOnClose);
                }
                diagnosticsDashboard->show();diagnosticsDashboard->raise();diagnosticsDashboard->activateWindow();
            });
        });
    auto *emergencyAction=toolsMenu->action(Command::Emergency);
    if(emergencyAction)QObject::connect(emergencyAction,&QAction::triggered,controller,[]{
        if(emergency&&!emergency->engage()&&!emergency->active())
            blog(LOG_ERROR,"[aftermarket] emergency marker could not be saved; no UI state changed");
    });
    auto *resumeAction=toolsMenu->action(Command::Resume);
    if(resumeAction)QObject::connect(resumeAction,&QAction::triggered,controller,[]{
        // A native Tools menu may still be closing; avoid reparenting it mid-signal.
        QTimer::singleShot(0,[]{
            if(emergency&&!emergency->resume())
                blog(LOG_ERROR,"[aftermarket] safe mode remains enabled; resume failed");
        });
    });
    if(emergency->active()){
        // Already suspended before any UI adapters were constructed.
        toolsMenu->setState(false,frontendReady);
        blog(LOG_WARNING,"[aftermarket] safe-mode.flag detected; Aftermarket UI disabled");
    }else startCustomUi();
    obs_frontend_add_event_callback(frontendEvent,nullptr);
    blog(LOG_INFO, "[aftermarket] recovery shortcut registered; rules: %s", qPrintable(file));
    return true;
}
MODULE_EXPORT void obs_module_unload(void) {
    rhythmTriggers.reset();
    obs_frontend_remove_event_callback(frontendEvent,nullptr);
    obs_frontend_remove_save_callback(quickFindHotkeyState,nullptr);
    obs_frontend_remove_save_callback(restartHotkeyState,nullptr);
    if(restartHotkey!=OBS_INVALID_HOTKEY_ID){obs_hotkey_unregister(restartHotkey);restartHotkey=OBS_INVALID_HOTKEY_ID;}
    if(quickFindHotkey!=OBS_INVALID_HOTKEY_ID){
        obs_hotkey_unregister(quickFindHotkey);
        quickFindHotkey=OBS_INVALID_HOTKEY_ID;
    }
    cleanupUi();
    delete controller; controller = nullptr;
    audio.reset();
    midiManager.reset();
    nativeActions.reset();
}
