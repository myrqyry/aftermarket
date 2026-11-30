#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QAction>
#include <QListWidget>
#include <QTabWidget>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QScrollArea>
#include <QScrollBar>
#include <QPointer>
OBS_DECLARE_MODULE()
static QMainWindow *mainWindow;
static QPointer<QDialog> dialog;
static QString native;
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"TEXTURECHECK %s=%d",name,ok);}
static void finish(){if(dialog)dialog->reject();QTimer::singleShot(100,qApp,[]{mainWindow->close();});}
static void edit(){
    for(auto *w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicSettings")&&w->isVisible())dialog=qobject_cast<QDialog*>(w);
    auto *nav=dialog?dialog->findChild<QListWidget*>("listWidget"):nullptr;
    auto *tabs=dialog?dialog->findChild<QTabWidget*>("aftermarket-settings-tabs"):nullptr;
    auto items=nav?nav->findItems("Aftermarket",Qt::MatchExactly):QList<QListWidgetItem*>{};
    if(!tabs||items.size()!=1){check("settings_page",false);finish();return;}
    nav->setCurrentItem(items.first());tabs->setCurrentIndex(0);
    auto *role=dialog->findChild<QComboBox*>("aftermarket-texture-surface");
    auto *mode=dialog->findChild<QComboBox*>("aftermarket-texture-mode");
    auto *pattern=dialog->findChild<QComboBox*>("aftermarket-texture-pattern");
    auto *strength=dialog->findChild<QSpinBox*>("aftermarket-texture-strength");
    auto *ink=dialog->findChild<QLineEdit*>("aftermarket-texture-ink");
    auto *add=dialog->findChild<QPushButton*>("aftermarket-texture-add");
    auto *preview=dialog->findChild<QLabel*>("aftermarket-texture-preview");
    auto *apply=dialog->findChild<QDialogButtonBox*>("buttonBox")->button(QDialogButtonBox::Apply);
    check("native_discovery",role&&role->count()==9&&mode&&pattern&&strength&&ink&&add&&preview);
    if(!role||!mode||!pattern||!strength||!ink||!add||!preview||role->count()!=9){blog(LOG_INFO,"TEXTUREDETAIL roots %s",qPrintable(QDir::searchPaths("theme").join(";")));finish();return;}
    role->setCurrentIndex(role->findData("settings"));mode->setCurrentIndex(mode->findData("custom"));
    check("pattern_catalog",pattern->findData("carbon-weave.svg")>=0&&pattern->findData("silk-wave.svg")>=0&&pattern->count()>=24);
    pattern->setCurrentIndex(pattern->findData("carbon-weave.svg"));strength->setValue(90);ink->setText("#d0a0f0");
    add->click();pattern->setCurrentIndex(pattern->findData("pinstripe.svg"));strength->setValue(55);ink->setText("#80b0da");
    QApplication::processEvents();
    check("draft_preview",!preview->pixmap().isNull()&&apply->isEnabled()&&qApp->styleSheet()==native);
    auto *area=qobject_cast<QScrollArea*>(tabs->currentWidget());dialog->resize(780,620);QApplication::processEvents();
    check("compact_layout",area&&area->horizontalScrollBar()->maximum()==0);
    if(area)area->ensureWidgetVisible(preview);
    dialog->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/editor.png");
    role->setCurrentIndex(role->findData("workspace"));mode->setCurrentIndex(mode->findData("none"));
    apply->click();
    QTimer::singleShot(250,qApp,[]{
        QFile f(QDir::homePath()+"/.config/obs-studio/plugin_config/aftermarket/rules.json");f.open(QIODevice::ReadOnly);
        const auto stored=QJsonDocument::fromJson(f.readAll()).object().value("textures").toObject();
        check("persisted_layers",stored.value("settings").toObject().value("layers").toArray().size()==2&&stored.value("workspace").toObject().value("mode").toString()=="none");
        const auto sheet=qApp->styleSheet();
        check("applied_only_slots",sheet!=native&&sheet.contains("aftermarket-surface:settings */ background-image: url(")&&sheet.contains("aftermarket-surface:workspace */ background-image: none;"));
        dialog->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/applied.png");
        finish();
    });
}
static void start(){
    mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());native=qApp->styleSheet();
    check("theme_slots",native.contains("aftermarket-surface:settings")&&native.contains("aftermarket-surface:buttons"));
    auto *action=mainWindow->findChild<QAction*>("action_Settings");
    if(!action){check("native_action",false);finish();return;}
    QTimer::singleShot(700,qApp,edit);action->trigger();
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(900,qApp,start);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
