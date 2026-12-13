#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QToolBar>
#include <QToolButton>
#include <QPushButton>
#include <QTimer>
#include <QFile>
#include <QFileInfo>
#include <QDialog>
#include <QMessageBox>
#include <QMenu>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QFileDialog>
#include <QImage>
#include <QBuffer>
#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <atomic>
#include <cmath>
#include <memory>
OBS_DECLARE_MODULE()
namespace {
obs_source_t* pad=nullptr;
std::atomic<unsigned> audible{0};
int failures=0;
QString evidence;
void check(const char* name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"SOURCE_PANEL %s=%d",name,int(ok));if(!ok)++failures;}
void receive(void*,obs_source_t*,const audio_data* a,bool){
    if(auto* x=reinterpret_cast<const float*>(a->data[0]))for(unsigned i=0;i<a->frames;++i)if(std::abs(x[i])>.05f)++audible;
}
QMainWindow* mainWindow(){return qobject_cast<QMainWindow*>(static_cast<QWidget*>(obs_frontend_get_main_window()));}
QDockWidget* panel(){
    return pad&&mainWindow()?mainWindow()->findChild<QDockWidget*>(QString("hyperdsp.sound_pad.")+QString::fromUtf8(obs_source_get_uuid(pad))):nullptr;
}
void finish(){
    if(pad){obs_source_remove_audio_capture_callback(pad,receive,nullptr);obs_source_remove(pad);obs_source_release(pad);pad=nullptr;}
    QFile receipt(evidence+"/receipt");if(receipt.open(QIODevice::WriteOnly))receipt.write(failures?"FAIL\n":"PASS\n");
    if(auto* main=mainWindow())main->close();
}
void checkDownload(){
    if(qgetenv("SOURCE_PANEL_LIVE")!="1"){finish();return;}
    auto* banks=panel()->findChild<QComboBox*>("hyperdspPadBank");
    if(!banks){finish();return;}
    banks->setCurrentIndex(1);
    auto* target=panel()->findChild<QPushButton*>("hyperdspPad1");
    if(!target){check("download_pad_exists",false);finish();return;}
    QTimer::singleShot(150,qApp,[]{
        auto* menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
        if(!menu)return;
        for(auto* action:menu->actions())if(action->text().contains("Browse Soundcn")){
            menu->setActiveAction(action);QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(menu,&key);return;
        }
        menu->close();
    });
    QMetaObject::invokeMethod(target,"customContextMenuRequested",Qt::DirectConnection,Q_ARG(QPoint,QPoint(8,8)));
    QDialog* browser=nullptr;
    for(auto* w:QApplication::allWidgets())if(auto* dialog=qobject_cast<QDialog*>(w);dialog&&dialog->windowTitle()=="Soundcn · Sample Library")browser=dialog;
    check("download_browser",browser!=nullptr);
    if(!browser){finish();return;}
    auto* search=browser->findChild<QLineEdit*>();auto* list=browser->findChild<QListWidget*>();
    QPushButton* download=nullptr;for(auto* b:browser->findChildren<QPushButton*>())if(b->text()=="Download & assign")download=b;
    check("download_controls",search&&list&&download);if(!search||!list||!download){browser->close();finish();return;}
    // The downloaded sample must be assigned to the original absolute slot,
    // even when the user changes banks while the browser is open.
    banks->setCurrentIndex(0);
    auto* timer=new QTimer(qApp);auto ticks=std::make_shared<int>(0);
    QObject::connect(timer,&QTimer::timeout,qApp,[timer,ticks,search,list,download,browser]{
        if(list->count()==0&&++*ticks<150)return;
        timer->stop();timer->deleteLater();
        check("live_catalog_loaded",list->count()>100);
        search->setText("click-8bit");check("catalog_search",list->count()==1);
        if(list->count()!=1){browser->close();finish();return;}
        browser->grab().save(evidence+"/soundcn.png");download->click();
        auto* poll=new QTimer(qApp);auto retries=std::make_shared<int>(0);
        QObject::connect(poll,&QTimer::timeout,qApp,[poll,retries]{
            auto* settings=obs_source_get_settings(pad);QString path=QString::fromUtf8(obs_data_get_string(settings,"pad_17"));QString old=QString::fromUtf8(obs_data_get_string(settings,"pad_0"));const bool aUnchanged=!obs_data_get_string(settings,"pad_1")[0]&&obs_data_get_int(settings,"pad_bank")==0;obs_data_release(settings);
            if(path.isEmpty()&&++*retries<200)return;
            poll->stop();poll->deleteLater();
            check("download_assigned",path.endsWith("click-8bit.wav")&&QFileInfo::exists(path));
            check("old_pad_preserved",old.endsWith("fixture.wav"));
            check("download_original_bank",aUnchanged);
            check("download_provenance",QFileInfo::exists(path.chopped(4)+".json"));
            if(path.isEmpty()){finish();return;}
            QTimer::singleShot(350,qApp,[]{
                auto* banks=panel()->findChild<QComboBox*>("hyperdspPadBank");if(banks)banks->setCurrentIndex(1);
                auto before=audible.load();auto* hit=panel()->findChild<QPushButton*>("hyperdspPad1");if(hit)hit->click();
                QTimer::singleShot(500,qApp,[before]{check("downloaded_pad_audio",audible.load()>before);finish();});
            });
        });poll->start(100);
    });timer->start(100);
}
void checkSlices(QComboBox* banks){
    banks->setCurrentIndex(2);
    auto* hit=panel()->findChild<QPushButton*>("hyperdspPad0");
    if(!hit){check("slice_pad_present",false);checkDownload();return;}
    auto slice=[&](bool save){
        bool confirmed=false;
        QTimer::singleShot(100,qApp,[&]{
            auto* menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());if(!menu)return;
            for(auto* action:menu->actions())if(action->text().contains("Slice assigned sample")){
                QTimer::singleShot(100,qApp,[&]{
                    auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());if(!box)return;
                    auto* button=box->button(save?QMessageBox::Yes:QMessageBox::Cancel);
                    confirmed=button&&box->text().contains("Found 3 slices");
                    if(button)button->click();else box->close();
                });
                menu->setActiveAction(action);QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(menu,&key);return;
            }
            menu->close();
        });
        QMetaObject::invokeMethod(hit,"customContextMenuRequested",Qt::DirectConnection,Q_ARG(QPoint,QPoint(5,5)));
        auto* data=obs_source_get_settings(pad);
        bool ok=confirmed;
        if(save){
            for(int i=0;i<3;++i){auto key=std::to_string(32+i);
                ok=ok&&QString::fromUtf8(obs_data_get_string(data,("pad_"+key).c_str())).endsWith("transients.wav")
                    &&obs_data_get_int(data,("pad_start_"+key).c_str())==100+200*i
                    &&obs_data_get_int(data,("pad_end_"+key).c_str())==(i==2?1000:300+200*i);}
            ok=ok&&obs_data_get_int(data,"midi_note_33")==91&&obs_data_get_int(data,"pad_mode_33")==2;
        }else ok=ok&&!obs_data_get_string(data,"pad_33")[0]&&obs_data_get_int(data,"pad_start_32")==0;
        obs_data_release(data);return ok;
    };
    check("slice_cancel_preserves",slice(false));
    check("slice_confirm_assigns",slice(true));
    QTimer::singleShot(400,qApp,[banks]{
        auto* hit=panel()->findChild<QPushButton*>("hyperdspPad1");auto before=audible.load();if(hit)hit->click();
        QTimer::singleShot(450,qApp,[banks,before]{
            check("slice_dock_audio",audible.load()-before==2400);
            banks->setCurrentIndex(0);checkDownload();
        });
    });
}
void checkBanks(){
    auto* dock=panel();auto* banks=dock?dock->findChild<QComboBox*>("hyperdspPadBank"):nullptr;
    check("bank_selector",banks&&banks->count()==4);
    if(!banks){finish();return;}
    banks->setCurrentIndex(1);
    auto* hit=dock->findChild<QPushButton*>("hyperdspPad0");
    check("bank_b_label",hit&&hit->text().contains("B01"));
    if(!hit){finish();return;}
    bool edited=false,appearance=false;
    QTimer::singleShot(100,qApp,[&]{
        auto* menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());if(!menu)return;
        for(auto* action:menu->actions())if(action->text().contains("Pad settings")){
            QTimer::singleShot(100,qApp,[&]{
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());if(!dialog)return;
                auto* gain=dialog->findChild<QDoubleSpinBox*>("padGain");
                auto* start=dialog->findChild<QDoubleSpinBox*>("padTrimStart");
                auto* end=dialog->findChild<QDoubleSpinBox*>("padTrimEnd");
                auto* choke=dialog->findChild<QSpinBox*>("padChoke");
                auto* mode=dialog->findChild<QComboBox*>("padMode");
                auto* stretch=dialog->findChild<QSpinBox*>("padStretch");
                auto* color=dialog->findChild<QLineEdit*>("padColor");
                auto* icon=dialog->findChild<QComboBox*>("padIcon");
                auto* import=dialog->findChild<QPushButton*>("padImportIcon");
                auto* remove=dialog->findChild<QPushButton*>("padRemoveIcon");
                QImage picture(96,48,QImage::Format_ARGB32);picture.fill(QColor("#22bb88"));
                picture.save(evidence+"/custom-icon.png");
                QFile svg(evidence+"/custom-icon.svg");
                if(svg.open(QIODevice::WriteOnly)){svg.write(R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><rect x="2" y="2" width="20" height="20" rx="2" fill="#22bb88"/><circle cx="12" cy="12" r="4" fill="#ee3366"/></svg>)");svg.close();}
                auto* tint=dialog->findChild<QCheckBox*>("padIconTint");
                appearance=color&&icon&&icon->findData("drum")>=0&&import&&remove&&tint;
                if(appearance){
                    QTimer filePoll;filePoll.setInterval(100);
                    int tries=0;
                    QObject::connect(&filePoll,&QTimer::timeout,&filePoll,[&]{
                        ++tries;
                        for(auto* w:QApplication::allWidgets())if(auto* files=qobject_cast<QFileDialog*>(w);files&&files->isVisible()){
                            files->setDirectory(evidence);
                            auto* entry=files->findChild<QLineEdit*>("fileNameEdit");
                            if(entry)entry->setText("custom-icon.svg");
                            files->selectFile("custom-icon.svg");
                            if(tries>20){files->reject();return;}
                            QMetaObject::invokeMethod(files,"accept",Qt::DirectConnection);
                            return;
                        }
                        if(tries>20){for(auto* w:QApplication::allWidgets())if(auto* d=qobject_cast<QDialog*>(w);d&&d->isVisible()&&d!=dialog)d->reject();}
                    });
                    filePoll.start();
                    import->click();
                    tint->setChecked(true);
                }
                if(appearance){color->setText("#D47842");}
                edited=gain&&start&&end&&choke&&mode&&mode->count()==4&&stretch&&stretch->minimum()==50&&stretch->maximum()==200&&stretch->value()==100;
                if(edited){gain->setValue(50);start->setValue(25);end->setValue(75);choke->setValue(2);mode->setCurrentIndex(2);dialog->accept();}
                else dialog->reject();
            });
            menu->setActiveAction(action);QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(menu,&key);return;
        }
        menu->close();
    });
    QMetaObject::invokeMethod(hit,"customContextMenuRequested",Qt::DirectConnection,Q_ARG(QPoint,QPoint(5,5)));
    auto* data=obs_source_get_settings(pad);
    check("bank_settings",edited&&obs_data_get_int(data,"pad_bank")==1&&obs_data_get_double(data,"pad_gain_16")==.5&&obs_data_get_int(data,"pad_start_16")==250&&obs_data_get_int(data,"pad_end_16")==750&&obs_data_get_int(data,"pad_choke_16")==2&&obs_data_get_double(data,"pad_gain_0")==1);
    check("playback_mode_saved",obs_data_get_int(data,"pad_mode_16")==2&&obs_data_get_int(data,"pad_mode_0")==0);
    check("appearance_saved",appearance&&QString::fromUtf8(obs_data_get_string(data,"pad_color_16")).compare("#d47842",Qt::CaseInsensitive)==0&&QString::fromUtf8(obs_data_get_string(data,"pad_icon_16"))=="custom"&&!obs_data_get_string(data,"pad_color_0")[0]);
    auto decoded=QByteArray::fromBase64(obs_data_get_string(data,"pad_icon_svg_16"));
    check("custom_svg_saved",decoded.contains("<svg")&&decoded.contains("#22bb88")&&decoded.contains("#ee3366")&&!obs_data_get_string(data,"pad_icon_png_16")[0]&&obs_data_get_bool(data,"pad_icon_tint_16"));
    check("custom_original_removed",QFile::remove(evidence+"/custom-icon.svg"));
    QFile::remove(evidence+"/custom-icon.png");
    auto small=hit->icon().pixmap(24,24).toImage();auto large=hit->icon().pixmap(96,96).toImage();
    check("svg_scalable_tint",small.size()==QSize(24,24)&&large.size()==QSize(96,96)&&large.pixelColor(48,48)==QColor(Qt::black));
    obs_data_release(data);
    check("appearance_visible",hit->styleSheet().contains("#d47842",Qt::CaseInsensitive)&&!hit->icon().isNull());
    dock->grab().save(evidence+"/sound-pad.png");
    auto before=audible.load();hit->click();
    QTimer::singleShot(350,qApp,[banks,before]{
        check("bank_b_trim_audio",audible.load()-before==2400);
        banks->setCurrentIndex(0);
        auto* hit=panel()->findChild<QPushButton*>("hyperdspPad0");
        check("bank_a_restored",hit&&hit->text().contains("A01"));
        check("appearance_default",hit&&hit->styleSheet().isEmpty()&&hit->icon().isNull());
        banks->setCurrentIndex(1);
        check("appearance_bank_persisted",hit&&!hit->icon().isNull()&&hit->styleSheet().contains("#d47842",Qt::CaseInsensitive));
        auto removeIcon=[&](bool save){
            bool visited=false;
            QTimer::singleShot(100,qApp,[&]{
                auto* menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());if(!menu)return;
                for(auto* action:menu->actions())if(action->text().contains("Pad settings")){
                    QTimer::singleShot(100,qApp,[&]{
                        auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());if(!dialog)return;
                        auto* remove=dialog->findChild<QPushButton*>("padRemoveIcon");
                        auto* stretch=dialog->findChild<QSpinBox*>("padStretch");
                        visited=remove&&remove->isEnabled()&&stretch;
                        if(visited){remove->click();stretch->setValue(150);}
                        if(save)dialog->accept();else dialog->reject();
                    });
                    menu->setActiveAction(action);QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(menu,&key);return;
                }
                menu->close();
            });
            QMetaObject::invokeMethod(hit,"customContextMenuRequested",Qt::DirectConnection,Q_ARG(QPoint,QPoint(5,5)));
            auto* data=obs_source_get_settings(pad);
            bool stored=obs_data_get_string(data,"pad_icon_svg_16")[0];
            obs_data_release(data);
            return visited&&(save?!stored:stored);
        };
        check("custom_cancel_preserves",removeIcon(false)&&!hit->icon().isNull());
        auto duration=[&](int slot){auto* data=obs_source_get_settings(pad);auto value=obs_data_get_int(data,("pad_stretch_"+std::to_string(slot)).c_str());obs_data_release(data);return value;};
        check("stretch_cancel_preserves",duration(16)==100);
        check("custom_remove_clears",removeIcon(true)&&hit->icon().isNull());
        check("stretch_confirm_saved",duration(16)==150&&duration(0)==100);
        checkSlices(banks);
    });
}
void run(){
    evidence=QString::fromLocal8Bit(qgetenv("SOURCE_PANEL_EVIDENCE"));
    auto* main=mainWindow();auto* bar=main?main->findChild<QToolBar*>("sourcesToolbar"):nullptr;
    auto* action=bar?bar->findChild<QAction*>("aftermarket-source-dock-action"):nullptr;
    auto* button=action?qobject_cast<QToolButton*>(bar->widgetForAction(action)):nullptr;
    check("native_dock_button",button&&button->isVisible());
    auto* scene=obs_frontend_get_current_scene();
    auto* s=obs_data_create();obs_data_set_string(s,"pad_0",(evidence+"/fixture.wav").toUtf8().constData());
    obs_data_set_string(s,"pad_16",(evidence+"/fixture.wav").toUtf8().constData());
    obs_data_set_string(s,"pad_32",(evidence+"/transients.wav").toUtf8().constData());
    obs_data_set_int(s,"midi_note_33",91);obs_data_set_int(s,"pad_mode_33",2);
    pad=obs_source_create("hyperdsp_sound_pad","Pad integration fixture",s,nullptr);obs_data_release(s);
    auto* item=scene&&pad?obs_scene_add(obs_scene_from_source(scene),pad):nullptr;
    if(item)obs_sceneitem_select(item,true);
    if(scene)obs_source_release(scene);
    check("source_created",item&&pad);
    if(!item||!button){finish();return;}
    obs_source_add_audio_capture_callback(pad,receive,nullptr);
    QTimer::singleShot(600,qApp,[button]{
        button->click();
        QTimer::singleShot(400,qApp,[button]{
            auto* first=panel();check("panel_opened",first&&first->isVisible());
            if(!first){finish();return;}
            button->click();
            check("focus_same_panel",panel()==first);
            auto* hit=first->findChild<QPushButton*>("hyperdspPad0");
            check("native_pad_button",hit!=nullptr);
            check("pad_text_fits",hit&&hit->height()>=3*hit->fontMetrics().lineSpacing()+12);
            if(hit)hit->click();
            first->grab().save(evidence+"/sound-pad.png");
            QTimer::singleShot(450,qApp,[]{
                check("actual_pad_audio",audible.load()>=4000);
                blog(LOG_INFO,"SOURCE_PANEL audible=%u",audible.load());
                checkBanks();
            });
        });
    });
}
void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,run);}
}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
