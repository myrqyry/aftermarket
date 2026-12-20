#include "health-stats.h"
#include <QMainWindow>
#include <QStatusBar>
#include <QMenuBar>
#include <QHBoxLayout>
#include <QToolButton>
#include <QSettings>
#include <QMenu>
#include <QStyle>
#include <QStyleOptionToolButton>
#include <QLineEdit>
#include <QEvent>
#include <QPainter>
#include <QPixmap>
#include <QIcon>
#include <cmath>

namespace augment {
QStringList HealthPolicy::update(const HealthSample &s){
    if(!s.valid){reset();return {};}
    QStringList reasons;
    auto issue=[&](const QString &name,bool available,bool high,bool immediate){
        if(!available){states_.remove(name);return;}
        auto &state=states_[name];
        state.high=high?qMin(3,state.high+1):0;
        if(high&&(immediate||state.high>=3))state.hold=6;
        else if(state.hold>0)--state.hold;
        if(state.hold>0)reasons.append(name);
    };
    auto pressure=[&](const QString&name,std::optional<double> value,double threshold){
        const bool valid=value&&std::isfinite(*value)&&*value>=0;
        issue(name,valid,valid&&*value>=threshold,false);
    };
    const auto p=previous_;
    const bool rendering=p&&s.rendered>=p->rendered&&s.renderMissed>=p->renderMissed;
    const bool encoding=p&&s.encoded>=p->encoded&&s.encodeSkipped>=p->encodeSkipped;
    issue("Rendering lag",rendering,rendering&&s.renderMissed>p->renderMissed,true);
    issue("Encoding lag",encoding,encoding&&s.encodeSkipped>p->encodeSkipped,true);
    if(!p||!p->stream||p->streamId!=s.streamId){states_.remove("Reconnecting");states_.remove("Connection congestion");}
    const bool sameStream=s.stream&&p&&p->stream&&s.streamId==p->streamId&&s.networkDropped>=p->networkDropped;
    issue("Network drops",sameStream,sameStream&&s.networkDropped>p->networkDropped,true);
    issue("Reconnecting",s.stream,s.reconnecting,true);
    pressure("Connection congestion",s.stream?s.congestion:std::nullopt,.6);
    pressure("OBS CPU",s.obsCpu,90);
    pressure("System CPU",s.systemCpu,90);
    pressure("GPU load",s.gpu,90);
    const bool memoryValid=s.gpuMemory&&s.gpuMemory->valid();
    // Different adapters must not contribute to the same consecutive run.
    if(!p||!p->gpuMemory||!memoryValid||p->gpuMemory->label!=s.gpuMemory->label)
        states_.remove("VRAM occupancy");
    issue("VRAM occupancy",memoryValid,memoryValid&&s.gpuMemory->percent()>=95.,false);
    pressure("Render budget",s.renderBudget,90);
    issue("Recording disk space",s.recordingFreeBytes.has_value(),s.recordingFreeBytes&&*s.recordingFreeBytes<uint64_t(diskWarningGiB_)*1024*1024*1024,true);
    // A deliberate mute can be appropriate; this opt-in reminder is
    // only relevant while a stream or unpaused recording is active.
    if(micWarnings_&&(s.stream||s.recording)&&!s.mutedMicrophones.isEmpty())reasons.append("Microphone muted");
    // Producer already confirms the clock stall and freshness. Do not
    // hold warnings after telemetry expires or a source leaves program.
    if(!s.mediaIssues.isEmpty())reasons.append("Media playback");
    previous_=s;
    return reasons;
}
namespace {
// Fixed, high-contrast semantic ink/surface pairs: they remain legible
// even in a theme whose accent is indistinguishable from its background.
void styleAlert(QToolButton *button,const QString &severity){
    if(button->property("alertSeverity").toString()==severity)return;
    button->setProperty("alertSeverity",severity);
    const bool critical=severity=="critical";
    const QString bg=critical?"#b3263b":"#efb64d";
    const QString ink=critical?"#ffffff":"#251800";
    const QString hover=critical?"#942033":"#ffcf78";
    const QString sel="QToolButton#"+button->objectName();
    button->setStyleSheet(sel+" { background: "+bg+"; color: "+ink+
        "; border: none; border-radius: 6px; margin: 0px; padding: 0px 4px;"
        " min-height: 0px; min-width: 0px; }"+sel+":hover { background: "+hover+"; color: "+ink+"; }"+
        sel+":pressed { background: "+bg+"; color: "+ink+"; }");
    // A monochrome vector warning mark, instead of the platform's
    // yellow icon on a yellow background. DPR-aware rasterization.
    QPixmap pix(32,32);pix.setDevicePixelRatio(2);pix.fill(Qt::transparent);
    QPainter painter(&pix);painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(QColor(ink),1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);
    painter.setPen(pen);painter.setBrush(Qt::NoBrush);
    QPolygonF triangle;triangle<<QPointF(8,2)<<QPointF(14.5,13.5)<<QPointF(1.5,13.5)<<QPointF(8,2);
    painter.drawPolyline(triangle);painter.drawLine(QPointF(8,5.5),QPointF(8,9));
    painter.drawPoint(QPointF(8,11.5));painter.end();
    button->setIcon(QIcon(pix));button->setIconSize(QSize(14,14));
}
QString diskFree(std::optional<uint64_t> bytes){
    return bytes?QString::number(double(*bytes)/(1024.*1024.*1024.),'f',1)+" GiB":QStringLiteral("Unavailable");
}
QString percent(std::optional<double> value,double multiplier=1.){
    return value&&std::isfinite(*value)&&*value>=0?QString::number(*value*multiplier,'f',0)+"%":QStringLiteral("Unavailable");
}
}
HealthStats::HealthStats(QMainWindow *main,QString settingsPath,Provider provider,bool automatic)
    :main_(main),settingsPath_(std::move(settingsPath)),provider_(std::move(provider)),automatic_(automatic){
    if(!settingsPath_.isEmpty()){
        QSettings s(settingsPath_,QSettings::IniFormat);enabled_=s.value("health/enabled",true).toBool();
        const int position=s.value("health/placement",3).toInt();
        if(position>=0&&position<=3)placement_=static_cast<HealthPlacement>(position);
        policy_.setDiskWarningGiB(s.value("health/diskWarningGiB",5).toInt());
        policy_.setMicWarnings(s.value("health/micWarnings",false).toBool());
    }
    if(!main)return;
    button_=makeButton("aftermarket-health-stats");
    menuButton_=makeButton("aftermarket-health-stats-menu");
    placeButtons();
    timer_.setInterval(1000);connect(&timer_,&QTimer::timeout,this,&HealthStats::poll);
    if(enabled_&&automatic_)timer_.start();
}
QToolButton *HealthStats::makeButton(const QString &name){
    auto *button=new QToolButton(main_);
    button->setObjectName(name);
    button->setAutoRaise(true);button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setIcon(button->style()->standardIcon(QStyle::SP_MessageBoxWarning));
    button->setAccessibleName("Performance alerts");
    button->hide();
    connect(button,&QToolButton::clicked,this,[this,button]{
        auto *menu=new QMenu(button);menu->setAttribute(Qt::WA_DeleteOnClose);
        for(const auto &line:button->toolTip().split('\n')){
            auto*a=menu->addAction(line);a->setEnabled(false);
        }
        menu->setObjectName("aftermarket-health-triage");
        const auto hasAny=[this](const QStringList &names){
            for(const auto &name:names)if(activeReasons_.contains(name))return true;
            return false;
        };
        bool section=false;
        auto add=[&](const QString &label,const QString &id,std::function<void()> callback){
            if(!callback)return;
            if(!section){menu->addSection("Quick triage");section=true;}
            auto *a=menu->addAction(label);a->setObjectName(id);
            // Dispatch after the menu closes, and cancel automatically if
            // the health adapter is destroyed during UI teardown.
            connect(a,&QAction::triggered,this,[this,callback]{
                QTimer::singleShot(0,this,[this,callback]{if(enabled_)callback();});
            });
        };
        if(hasAny({"Reconnecting","Network drops","Connection congestion","Encoding lag"}))
            add("Open Production Output Monitor…","aftermarket-health-output",callbacks_.openOutputMonitor);
        if(hasAny({"Rendering lag","Render budget","GPU load","VRAM occupancy","OBS CPU","System CPU","Media playback"}))
            add("Open Plugin Diagnostics…","aftermarket-health-diagnostics",callbacks_.openDiagnostics);
        if(hasAny({"Recording disk space"}))
            add("Inspect Recording Storage Health…","aftermarket-health-storage",callbacks_.openHistoricalStorage);
        if(hasAny({"Microphone muted"})&&callbacks_.unmuteMicrophone){
            for(const auto &target:latestSample_.microphoneTargets){
                if(target.slot<3||target.slot>6||target.uuid.isEmpty()||target.collection.isEmpty())continue;
                add(QString("Unmute %1 (Mic/Aux slot %2)").arg(target.name).arg(target.slot),
                    QString("aftermarket-health-unmute-%1").arg(target.slot),[this,target]{
                    // Refresh before using a target captured by an older menu.
                    poll();
                    const bool ok=micWarnings()&&activeReasons_.contains("Microphone muted")&&
                        latestSample_.microphoneTargets.contains(target)&&callbacks_.unmuteMicrophone&&callbacks_.unmuteMicrophone(target);
                    if(main_)main_->statusBar()->showMessage(ok?"Microphone unmuted":"Microphone no longer matches this alert; no change made",5000);
                    poll();
                });
            }
        }
        if(section)menu->addSeparator();
        auto *close=menu->addAction("Close");
        connect(close,&QAction::triggered,menu,&QMenu::close);
        connect(menu,&QMenu::aboutToHide,menu,&QObject::deleteLater);
        const bool top=main_&&button->parentWidget()!=main_->statusBar();
        const auto pos=top?QPoint(0,button->height()):QPoint(0,-menu->sizeHint().height());
        menu->popup(button->mapToGlobal(pos));
    });
    return button;
}
void HealthStats::refreshMenuGeometry(){
    if(!main_)return;
    auto *bar=main_->menuBar();
    if(auto *host=bar->findChild<QWidget*>("aftermarket-menu-settings-host")){
        // QMenuBar repositions its corner on a later layout pass. Resize
        // and right-anchor it together so the permanent Settings button
        // never travels with the transient warning text (even for a frame).
        if(auto *corner=bar->cornerWidget(Qt::TopRightCorner)){
            const int right=corner->geometry().right();
            if(host->layout()){host->layout()->invalidate();host->layout()->activate();}
            host->updateGeometry();
            if(corner->layout()){corner->layout()->invalidate();corner->layout()->activate();}
            corner->updateGeometry();corner->adjustSize();
            if(corner->layout())corner->layout()->activate();
            corner->move(right-corner->width()+1,corner->y());
        }
        bar->updateGeometry();bar->update();
    }
}
void HealthStats::setCommandField(QLineEdit *field){
    if(commandField_==field)return;
    if(commandField_){
        commandField_->removeEventFilter(this);
        commandField_->setTextMargins(commandMargins_);
        if(button_&&button_->parentWidget()==commandField_)button_->setParent(main_);
    }
    commandField_=field;
    if(field){
        commandMargins_=field->textMargins();
        field->installEventFilter(this);
    }
    placeButtons();
}
bool HealthStats::eventFilter(QObject *object,QEvent *event){
    if(object==commandField_&&placement_==HealthPlacement::CommandField){
        if(event->type()==QEvent::Resize||event->type()==QEvent::FontChange||event->type()==QEvent::StyleChange)
            layoutCommandAlert();
        else if(event->type()==QEvent::Show||event->type()==QEvent::Hide)
            QTimer::singleShot(0,this,[this]{
                if(placement_==HealthPlacement::CommandField)placeButtons();
            });
    }
    return QObject::eventFilter(object,event);
}
void HealthStats::layoutCommandAlert(){
    if(!commandField_||!button_)return;
    auto margins=commandMargins_;
    if(button_->parentWidget()==commandField_&&!button_->isHidden()){
        auto *field=commandField_.data();
        const int h=qMax(1,field->height()-4);
        const int limit=qMax(h,field->width()-150);
        // Measure the text without flipping the live tool-button style
        // on every sampling tick (especially in icon-only mode).
        QStyleOptionToolButton option;
        option.initFrom(button_);
        option.toolButtonStyle=Qt::ToolButtonTextBesideIcon;
        option.text=button_->text();
        option.icon=button_->icon();
        option.iconSize=button_->iconSize();
        const QSize content(option.iconSize.width()+button_->fontMetrics().horizontalAdvance(option.text)+6,
                            qMax(option.iconSize.height(),button_->fontMetrics().height()));
        const int desired=qMax(h,button_->style()->sizeFromContents(QStyle::CT_ToolButton,&option,content,button_).width());
        const bool iconOnly=field->width()<280||desired>limit;
        const auto style=iconOnly?Qt::ToolButtonIconOnly:Qt::ToolButtonTextBesideIcon;
        if(button_->toolButtonStyle()!=style)button_->setToolButtonStyle(style);
        const int w=iconOnly?h:desired;
        const QRect rect(field->width()-w-2,2,w,h);
        if(button_->geometry()!=rect)button_->setGeometry(rect);
        button_->raise();
        margins.setRight(margins.right()+w+4);
    }
    if(commandField_->textMargins()!=margins)commandField_->setTextMargins(margins);
}
void HealthStats::syncVisibility(){
    if(!main_||!button_||!menuButton_)return;
    const bool show=enabled_&&alert_;
    const bool firstChanged=button_->isHidden()==show;
    button_->setVisible(show);
    const bool second=show&&placement_==HealthPlacement::Both&&menuButton_->parentWidget()!=main_;
    const bool secondChanged=menuButton_->isHidden()==second;
    menuButton_->setVisible(second);
    layoutCommandAlert();
    if(firstChanged||secondChanged)refreshMenuGeometry();
}
void HealthStats::placeButtons(){
    if(!main_||!button_||!menuButton_)return;
    auto *bar=main_->menuBar();
    auto *host=bar->isNativeMenuBar()?nullptr:bar->findChild<QWidget*>("aftermarket-menu-settings-host");
    auto *layout=host?qobject_cast<QHBoxLayout*>(host->layout()):nullptr;
    auto *gear=host?host->findChild<QToolButton*>("aftermarket-menu-settings"):nullptr;
    const bool topAvailable=layout&&gear;
    auto move=[&](QToolButton *button,bool top,bool used){
        button->hide();
        if(button->parentWidget()==main_->statusBar())main_->statusBar()->removeWidget(button);
        else if(auto *parent=button->parentWidget();parent&&parent->layout())parent->layout()->removeWidget(button);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        if(!used)button->setParent(main_);
        else if(top&&topAvailable){layout->insertWidget(layout->indexOf(gear),button);}
        else main_->statusBar()->addPermanentWidget(button);
        button->hide();
    };
    const bool inCommand=placement_==HealthPlacement::CommandField&&commandField_&&commandField_->isVisible();
    if(inCommand){
        if(button_->parentWidget()!=commandField_){
            move(button_,false,false);
            button_->setParent(commandField_);
        }
        button_->setFocusPolicy(Qt::TabFocus);
    }else{
        move(button_,placement_==HealthPlacement::MenuBar,true);
        button_->setFocusPolicy(Qt::TabFocus);
    }
    move(menuButton_,true,placement_==HealthPlacement::Both&&topAvailable);
    syncVisibility();refreshMenuGeometry();
}
HealthStats::~HealthStats(){timer_.stop();if(commandField_){commandField_->removeEventFilter(this);commandField_->setTextMargins(commandMargins_);}delete button_.data();delete menuButton_.data();refreshMenuGeometry();}
bool HealthStats::setPlacement(HealthPlacement placement){
    const int value=static_cast<int>(placement);if(value<0||value>3)return false;
    if(!settingsPath_.isEmpty()){
        QSettings s(settingsPath_,QSettings::IniFormat);s.setValue("health/placement",value);s.sync();
        if(s.status()!=QSettings::NoError)return false;
    }
    if(placement_==placement)return true;
    placement_=placement;placeButtons();return true;
}
bool HealthStats::setDiskWarningGiB(int value){
    if(value<1||value>1000)return false;
    if(!settingsPath_.isEmpty()){
        QSettings s(settingsPath_,QSettings::IniFormat);s.setValue("health/diskWarningGiB",value);s.sync();
        if(s.status()!=QSettings::NoError)return false;
    }
    policy_.setDiskWarningGiB(value);return true;
}
bool HealthStats::setMicWarnings(bool value){
    if(!settingsPath_.isEmpty()){
        QSettings s(settingsPath_,QSettings::IniFormat);s.setValue("health/micWarnings",value);s.sync();
        if(s.status()!=QSettings::NoError)return false;
    }
    policy_.setMicWarnings(value);return true;
}
bool HealthStats::setEnabled(bool enabled){
    if(!settingsPath_.isEmpty()){
        QSettings s(settingsPath_,QSettings::IniFormat);s.setValue("health/enabled",enabled);s.sync();
        if(s.status()!=QSettings::NoError)return false;
    }
    enabled_=enabled;policy_.reset();
    if(enabled_&&automatic_)timer_.start();else timer_.stop();
    alert_=false;latestSample_={};activeReasons_.clear();syncVisibility();
    return true;
}
void HealthStats::poll(){
    if(!enabled_||!button_||!provider_)return;
    const auto s=provider_();auto reasons=policy_.update(s);
    latestSample_=s;activeReasons_=reasons;
    if(!s.valid){alert_=false;syncVisibility();return;}
    const bool criticalDisk=reasons.contains("Recording disk space")&&s.recordingFreeBytes&&*s.recordingFreeBytes<1024ULL*1024*1024;
    // Actual output impairment outranks sustained resource pressure.
    const QStringList criticalReasons={"Reconnecting","Network drops","Rendering lag","Encoding lag"};
    QString criticalReason;
    if(criticalDisk)criticalReason="Recording disk space";
    else for(const auto &reason:criticalReasons)if(reasons.contains(reason)){criticalReason=reason;break;}
    if(!criticalReason.isEmpty()){reasons.removeAll(criticalReason);reasons.prepend(criticalReason);}
    const QString severity=criticalReason.isEmpty()?"warning":"critical";
    QString title=reasons.isEmpty()?QString{}:reasons.first();
    if(title=="GPU load")title+=" "+percent(s.gpu);
    else if(title=="VRAM occupancy"&&s.gpuMemory&&s.gpuMemory->valid())
        title+=" "+percent(s.gpuMemory->percent());
    else if(title=="System CPU")title+=" "+percent(s.systemCpu);
    else if(title=="OBS CPU")title+=" "+percent(s.obsCpu);
    else if(title=="Render budget")title+=" "+percent(s.renderBudget);
    else if(title=="Connection congestion")title+=" "+percent(s.congestion,100.);
    else if(title=="Recording disk space")title="Disk: "+diskFree(s.recordingFreeBytes);
    if(reasons.size()>1)title+=QString(" +%1").arg(reasons.size()-1);
    const QString tip=QStringList{
        reasons.isEmpty()?QStringLiteral("Performance normal"):"Performance alerts: "+reasons.join(", "),
        "OBS CPU: "+percent(s.obsCpu),"System CPU: "+percent(s.systemCpu),
        "GPU ("+(s.gpuLabel.isEmpty()?QStringLiteral("device load"):s.gpuLabel)+"): "+percent(s.gpu),
        s.gpuMemory&&s.gpuMemory->valid()
            ?"VRAM ("+s.gpuMemory->label+"): "+
                QString::number(double(s.gpuMemory->usedBytes)/(1024.*1024.*1024.),'f',1)+" / "+
                QString::number(double(s.gpuMemory->totalBytes)/(1024.*1024.*1024.),'f',1)+" GiB"
            :QStringLiteral("VRAM: Unavailable"),
        "Render frame budget: "+percent(s.renderBudget),
        "Recording disk free: "+diskFree(s.recordingFreeBytes),
        "Rendering missed (total): "+QString::number(s.renderMissed),
        "Encoding skipped (total): "+QString::number(s.encodeSkipped),
        s.stream?"Stream dropped (total): "+QString::number(s.networkDropped):QStringLiteral("Stream: inactive"),
        s.stream?"Connection congestion: "+percent(s.congestion,100.):QStringLiteral("Network metrics: inactive"),
        micWarnings()&&reasons.contains("Microphone muted")?QString("Muted microphone inputs: ")+s.mutedMicrophones.join(", "):QString("Microphone reminder: ")+(micWarnings()?"enabled":"disabled"),
        s.mediaIssues.isEmpty()?QStringLiteral("No confirmed active media playback alerts"):
            QString("Active media playback: ")+s.mediaIssues.join("; "),
        "Alerts clear after recovery."
    }.join('\n');
    bool changed=false;
    for(auto *button:{button_.data(),menuButton_.data()})if(button){
        if(!reasons.isEmpty())styleAlert(button,severity);
        if(button->text()!=title){button->setText(title);changed=true;}
        if(button->toolTip()!=tip)button->setToolTip(tip);
    }
    alert_=!reasons.isEmpty();syncVisibility();
    if(changed&&alert_)refreshMenuGeometry();
}
}
