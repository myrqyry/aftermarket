#include "panels.h"
#include "motion.h"
#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QDockWidget>
#include <QMainWindow>
#include <QPointer>
#include <QHash>
#include <QMouseEvent>
#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLayout>
#include <QBoxLayout>
#include <QSizePolicy>
#include <QFrame>
#include <QToolButton>
#include <QMenu>
#include <QAction>
#include <QButtonGroup>
#include <QFont>
#include "visual-polish.h"
#include <QScrollArea>
#include <QScrollBar>
#include <QSlider>
#include <QPainter>
#include <QStyle>
#include <QTimer>
#include <QScopedValueRollback>
#include <QVariantAnimation>
#include <QSet>
#include <QSettings>
#include <QEasingCurve>
#include <functional>
#include <cmath>
#include <algorithm>
namespace augment {
namespace {
// A painted child is not affected by theme-specific QLabel border rules.
class StudioRoleMark final:public QWidget {
public:
    explicit StudioRoleMark(QLabel *parent):QWidget(parent) {
        setObjectName("aftermarket-studio-role-tally");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
    }
    void setColor(const QColor &color){if(color_!=color){color_=color;update();}}
protected:
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);p.setBrush(color_);p.drawRoundedRect(rect(),1.5,1.5);
    }
private:
    QColor color_;
};
QMainWindow *owner(QDockWidget *dock) {
    for(auto *w=dock?dock->parentWidget():nullptr;w;w=w->parentWidget())
        if(auto *main=qobject_cast<QMainWindow*>(w))return main;
    return nullptr;
}
const char *studioModeId(Panels::StudioViewMode mode) {
    using Mode=Panels::StudioViewMode;
    switch(mode){
    case Mode::Both:return "both";
    case Mode::Program:return "program";
    case Mode::Preview:return "preview";
    case Mode::PictureInPicture:return "pip";
    case Mode::Auto:return "auto";
    }
    return "auto";
}
Panels::StudioViewMode studioModeFromId(const QString &id) {
    using Mode=Panels::StudioViewMode;
    for(auto mode:{Mode::Both,Mode::Program,Mode::Preview,Mode::PictureInPicture})
        if(id==QLatin1String(studioModeId(mode)))return mode;
    return Mode::Auto;
}
int headerHeight(QDockWidget *dock) {
    if(!dock||!dock->widget())return 0;
    return dock->widget()->mapTo(dock,QPoint()).y();
}
}
struct Panels::State {
    struct Entry {
        QPointer<QWidget> content;
        QPointer<QMainWindow> main;
        int minimum,maximum,height,header,minimumWidth,width;
        bool contentWasHidden;
        QMetaObject::Connection destroyed,location,floating;
    };
    QHash<QDockWidget*,Entry> entries;
    QHash<QDockWidget*,QPointer<QVariantAnimation>> heightMotions;
    QSet<QDockWidget*> observedDocks;
    struct ExpandBounds {
        int minimum,maximum,height,width;
        QPointer<QMainWindow> main;
        QPointer<QWidget> content;
        bool showContent=false;
    };
    QHash<QDockWidget*,ExpandBounds> pendingExpansion;
    std::function<bool()> motionEnabled,layoutMotionGuard;
    QPointer<QDialog> manager;
    bool restoringDockState=false;
    quint64 dockStateGeneration=0;
    QPointer<QMainWindow> fixedStudioHost;
    QString studioSettingsPath;
    struct Preview {
        QPointer<QMainWindow> main;
        QPointer<QDockWidget> dock;
        QPointer<QWidget> content, canvas;
        QPointer<QBoxLayout> canvasLayout;
        QBoxLayout::Direction originalDirection=QBoxLayout::LeftToRight;
        int baseWidgetCount=0;
        bool refreshPending=false;
        QSize dockedSize;
        QPoint dockedOrigin;
        StudioViewMode mode=StudioViewMode::Auto;
        QPointer<QWidget> studioToolbar,studioOptions,studioProgram,studioPreview;
        QPointer<QScrollArea> transitionStrip;
        QPointer<QBoxLayout> studioOptionsLayout;
        QBoxLayout::Direction originalOptionsDirection=QBoxLayout::TopToBottom;
        Qt::Alignment originalOptionsAlignment;
        int originalOptionsPosition=-1,originalOptionsStretch=0;
        QPointer<QLabel> programTitle,previewTitle;
        QFont originalProgramFont,originalPreviewFont,appliedProgramFont,appliedPreviewFont;
        bool studioPreviewHiddenByUs=false,studioProgramHiddenByUs=false;
        int originalPreviewStretch=0,originalProgramStretch=0;
        QPointer<QSlider> performanceFader;
        int originalFaderMinimum=0,originalFaderStretch=0;
        bool pipActive=false,pipDragging=false;
        QPointer<QWidget> pipProgram,pipPreview;
        QPointer<QLabel> pipTitle;
        QSizePolicy pipTitlePolicy;
        QCursor pipTitleCursor;
        bool pipTitleHadCursor=false;
        QPointer<QObject> pipSizeObserver;
        QPointer<QVariantAnimation> pipMotion;
        QSize pipOriginalProgramMax,pipOriginalPreviewMax;
        int pipProgramPosition=-1,pipProgramStretch=0;
        Qt::Alignment pipProgramAlignment;
        bool pipOriginalFill=false;
        QPointF pipAnchor{1.,0.};
        QPoint pipDragOffset;
        QRect pipTarget,pipEnterStart;

        struct Tally {
            QPointer<QLabel> label;
            QPointer<StudioRoleMark> mark;
            int originalIndent=-1,appliedIndent=-1;
            void restore() {
                if(mark)delete mark.data();
                if(label&&label->indent()==appliedIndent)label->setIndent(originalIndent);
                label=nullptr;mark=nullptr;
            }
            void apply(QLabel *now,const QColor &color) {
                if(label!=now){restore();label=now;if(now)originalIndent=now->indent();}
                if(!label)return;
                if(label->indent()!=appliedIndent&&label->indent()!=originalIndent)
                    originalIndent=label->indent();
                appliedIndent=qMax(10,originalIndent);
                if(label->indent()!=appliedIndent)label->setIndent(appliedIndent);
                if(!mark)mark=new StudioRoleMark(label);
                mark->setColor(color);
                const int h=qBound(4,label->height()-6,16);
                const QRect bounds(label->contentsRect().left()+1,(label->height()-h)/2,4,h);
                if(mark->geometry()!=bounds)mark->setGeometry(bounds);
                if(mark->isHidden())mark->show();
            }
        } previewTally,programTally;
        void restoreFader() {
            if(performanceFader){
                if(performanceFader->minimumWidth()==qMax(220,originalFaderMinimum))performanceFader->setMinimumWidth(originalFaderMinimum);
                if(studioOptionsLayout){
                    const int idx=studioOptionsLayout->indexOf(performanceFader);
                    if(idx>=0&&studioOptionsLayout->stretch(idx)==3)studioOptionsLayout->setStretch(idx,originalFaderStretch);
                }
            }
            performanceFader=nullptr;
        }

    } preview;
    struct SourceToolbar {
        QPointer<QMainWindow> main;
        QPointer<QWidget> context,canvas;
        QPointer<QBoxLayout> layout;
        int originalIndex=-1,stretch=0,canvasDistance=0;
        Qt::Alignment alignment;
    } sourceToolbar;
};
Panels::Panels(QObject *p,std::function<bool()> motionEnabled,QString studioSettingsPath):QObject(p),state(new State) {
    state->studioSettingsPath=std::move(studioSettingsPath);
    state->motionEnabled=std::move(motionEnabled);
    qApp->installEventFilter(this);
}
Panels::~Panels() {
    if(qApp)qApp->removeEventFilter(this);
    delete state->manager.data();
    restoreAll();
    restorePreview(state->preview.main.data());
    setSourceToolbarAbove(state->sourceToolbar.main.data(),false);
}
bool Panels::setSourceToolbarAbove(QMainWindow *main,bool enabled) {
    auto &entry=state->sourceToolbar;
    if(!enabled) {
        if(!entry.layout||!entry.context||!entry.canvas) {
            entry={};return false;
        }
        if(entry.main!=main)return false;
        auto *layout=entry.layout.data();
        auto *context=entry.context.data();
        if(layout->indexOf(context)<0||layout->indexOf(entry.canvas)<0) {
            entry={};return false;
        }
        layout->removeWidget(context);
        const int position=qBound(0,layout->indexOf(entry.canvas)+entry.canvasDistance,layout->count());
        layout->insertWidget(position,context,entry.stretch,entry.alignment);
        entry={};
        return true;
    }
    if(!main)return false;
    if(entry.layout&&entry.context&&entry.canvas)
        return entry.main==main&&entry.layout->indexOf(entry.context)>=0&&
               entry.layout->indexOf(entry.context)<entry.layout->indexOf(entry.canvas);
    auto *content=previewDocked(main)?state->preview.content.data():main->centralWidget();
    if(!content)return false;
    auto *layout=qobject_cast<QBoxLayout*>(content->layout());
    auto *canvas=content->findChild<QWidget*>("canvasEditor",Qt::FindDirectChildrenOnly);
    auto *context=content->findChild<QWidget*>("contextContainer",Qt::FindDirectChildrenOnly);
    if(!layout||layout->direction()!=QBoxLayout::TopToBottom||!canvas||!context)return false;
    const int before=layout->indexOf(context),canvasIndex=layout->indexOf(canvas);
    if(before<0||canvasIndex<0)return false;
    // If the native host already places the toolbar above the preview,
    // no ownership or restoration is necessary.
    if(before<canvasIndex)return true;
    entry={main,context,canvas,layout,before,layout->stretch(before),before-canvasIndex,
           layout->itemAt(before)->alignment()};
    layout->removeWidget(context);
    layout->insertWidget(layout->indexOf(canvas),context,entry.stretch,entry.alignment);
    return true;
}
bool Panels::restoreDockState(QMainWindow *main,const QByteArray &bytes){
    if(!main)return false;
    ++state->dockStateGeneration;
    QScopedValueRollback<bool> guard(state->restoringDockState,true);
    return main->restoreState(bytes);
}
bool Panels::previewDocked(QMainWindow *main)const {
    return main&&state->preview.main==main&&state->preview.dock&&state->preview.content;
}
QDockWidget *Panels::previewDock(QMainWindow *main)const {
    return previewDocked(main)?state->preview.dock.data():nullptr;
}

Panels::StudioViewMode Panels::studioViewMode(QMainWindow *main) const {
    return main&&state->preview.main==main&&state->preview.content?state->preview.mode:StudioViewMode::Auto;
}
bool Panels::setStudioViewMode(QMainWindow *main,StudioViewMode mode) {
    if(!main||state->preview.main!=main||!state->preview.content)return false;
    auto &entry=state->preview;
    if(mode==StudioViewMode::PictureInPicture&&entry.mode!=mode&&entry.studioProgram&&entry.studioProgram->isVisible())
        entry.pipEnterStart=entry.studioProgram->geometry();
    else if(mode!=StudioViewMode::PictureInPicture)entry.pipEnterStart={};
    state->preview.mode=mode;
    if(auto *bar=state->preview.studioToolbar.data()) {
        if(auto *button=bar->findChild<QToolButton*>(QStringLiteral("aftermarket-studio-")+QLatin1String(studioModeId(mode))))
            button->setChecked(true);
    }
    updatePreviewLayout();
    return true;
}
bool Panels::attachFixedStudio(QMainWindow *main) {
    if(!main)return false;
    if(state->preview.content)return state->preview.main==main;
    auto *content=main->centralWidget();
    auto *canvas=content?content->findChild<QWidget*>("canvasEditor",Qt::FindDirectChildrenOnly):nullptr;
    auto *canvasLayout=canvas?qobject_cast<QBoxLayout*>(canvas->layout()):nullptr;
    if(!content||!canvas||!canvas->findChild<QWidget*>("preview")||!canvasLayout||
        !content->findChild<QWidget*>("contextContainer",Qt::FindDirectChildrenOnly))return false;
    auto &entry=state->preview;
    entry.main=main;entry.content=content;entry.canvas=canvas;entry.canvasLayout=canvasLayout;
    if(!state->studioSettingsPath.isEmpty()){
        QSettings settings(state->studioSettingsPath,QSettings::IniFormat);
        entry.mode=studioModeFromId(settings.value("studio/mode").toString());
        bool xOk=false,yOk=false;
        const double x=settings.value("studio/pipX").toDouble(&xOk);
        const double y=settings.value("studio/pipY").toDouble(&yOk);
        if(xOk&&yOk&&std::isfinite(x)&&std::isfinite(y)&&x>=0&&x<=1&&y>=0&&y<=1)
            entry.pipAnchor={x,y};
    }
    entry.originalDirection=canvasLayout->direction();
    entry.baseWidgetCount=qMin(2,canvasLayout->count());
    if(auto *nativePreview=canvas->findChild<QWidget*>("previewContainer",Qt::FindDirectChildrenOnly)){
        const int index=canvasLayout->indexOf(nativePreview);
        if(index>=0)entry.originalPreviewStretch=canvasLayout->stretch(index);
    }
    // Share this presentation across fixed and docked native previews.
    if(auto *centralLayout=qobject_cast<QBoxLayout*>(content->layout())) {
        auto *toolbar=new QWidget(content);
        toolbar->setObjectName("aftermarket-studio-toolbar");
        auto *row=new QHBoxLayout(toolbar);
        row->setContentsMargins(6,2,6,2);row->setSpacing(4);
        auto *title=new QLabel("Studio",toolbar);
        title->setObjectName("aftermarket-studio-title");
        title->setFont(subtleHeadingFont(title->font(),0));
        row->addWidget(title);
        auto *group=new QButtonGroup(toolbar);group->setExclusive(true);
        for(const auto &item:{std::pair{"auto","Auto"},std::pair{"both","Both"},
                               std::pair{"program","Program"},std::pair{"preview","Preview"},std::pair{"pip","PiP"}}) {
            auto *button=new FineStateToolButton(toolbar);
            button->setMotionProvider(state->motionEnabled);
            button->setObjectName(QStringLiteral("aftermarket-studio-")+item.first);
            button->setText(item.second);button->setCheckable(true);
            button->setAutoRaise(true);
            button->setToolTip(QStringLiteral("Studio display: ")+item.second);
            button->setMinimumHeight(24);
            group->addButton(button);row->addWidget(button);
            if(QLatin1String(item.first)==QLatin1String(studioModeId(entry.mode)))button->setChecked(true);
        }
        auto *fader=new QToolButton(toolbar);
        fader->setObjectName("aftermarket-studio-fader");
        fader->setText("Fader");fader->setAutoRaise(true);fader->setMinimumHeight(24);
        fader->setToolTip("Locate the original OBS transition fader");
        row->addWidget(fader);fader->hide();
        connect(fader,&QToolButton::clicked,this,[this]{
            auto &entry=state->preview;
            if(entry.transitionStrip&&entry.performanceFader)
                entry.transitionStrip->ensureWidgetVisible(entry.performanceFader,12,0);
        });
        auto *hint=new QLabel(toolbar);hint->setObjectName("aftermarket-studio-hint");
        row->addStretch(1);row->addWidget(hint);
        for(const auto &step:{std::pair{"left","‹"},std::pair{"right","›"}}) {
            auto *arrow=new QToolButton(toolbar);
            arrow->setObjectName(QStringLiteral("aftermarket-studio-scroll-")+step.first);
            arrow->setText(QString::fromUtf8(step.second));
            arrow->setAutoRaise(true);
            arrow->setMinimumSize(26,24);
            arrow->setToolTip("Browse native transition controls");
            row->addWidget(arrow);
            arrow->hide();
            const int direction=QString::fromLatin1(step.first)=="left"?-1:1;
            connect(arrow,&QToolButton::clicked,this,[this,direction]{
                auto *scroll=state->preview.transitionStrip.data();
                if(!scroll)return;
                auto *bar=scroll->horizontalScrollBar();
                bar->setValue(bar->value()+direction*qMax(90,scroll->viewport()->width()/2));
            });
        }
        centralLayout->insertWidget(0,toolbar);
        state->preview.studioToolbar=toolbar;
        toolbar->hide();
        connect(group,&QButtonGroup::buttonClicked,this,[this,main](QAbstractButton *clicked){
            if(!clicked||state->preview.main!=main)return;
            const auto mode=studioModeFromId(clicked->objectName().mid(QStringLiteral("aftermarket-studio-").size()));
            // Only deliberate toolbar choices become the startup default.
            // Recalling an arrangement or replaying Undo is session-local.
            if(setStudioViewMode(main,mode)&&!state->studioSettingsPath.isEmpty()){
                QSettings settings(state->studioSettingsPath,QSettings::IniFormat);
                settings.setValue("studio/mode",QString::fromLatin1(studioModeId(mode)));
                settings.sync();
            }
        });
    }
    return true;
}
void Panels::enableFixedStudio(QMainWindow *main) {
    if(attachFixedStudio(main)){
        state->fixedStudioHost=main;
        updatePreviewLayout();
    }
}
bool Panels::setPreviewDocked(QMainWindow *main,bool enabled) {
    if(!main)return false;
    if(!enabled) {
        if(!previewDocked(main))return false;
        if(state->fixedStudioHost==main){
            auto *dock=state->preview.dock.data();
            auto *content=state->preview.content.data();
            if(collapsed(dock))expand(dock);
            dock->hide();
            state->preview.dock=nullptr;
            main->removeDockWidget(dock);
            content->setParent(main);
            main->setCentralWidget(content);
            content->show();
            delete dock;
            updatePreviewLayout();
        }else restorePreview(main);
        return !previewDocked(main);
    }
    if(previewDocked(main)) {
        state->preview.dock->show();state->preview.dock->raise();
        return true;
    }
    if(!attachFixedStudio(main))return false;
    auto *content=main->takeCentralWidget();
    if(content!=state->preview.content)return false;
    auto *dock=new QDockWidget("Preview",main);
    state->preview.dock=dock;
    dock->setObjectName("aftermarket-preview-dock");
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    dock->setFeatures(QDockWidget::DockWidgetClosable |
                      QDockWidget::DockWidgetMovable |
                      QDockWidget::DockWidgetFloatable);
    connect(dock,&QDockWidget::topLevelChanged,this,[this,dock](bool floating){
        if(!floating||state->restoringDockState)return;
        QPointer<QDockWidget> safe(dock);
        const auto generation=state->dockStateGeneration;
        QTimer::singleShot(0,this,[this,safe,generation]{
            if(generation!=state->dockStateGeneration||!safe||state->preview.dock!=safe||!safe->isFloating())return;
            auto *screen=QGuiApplication::screenAt(safe->frameGeometry().center());
            if(!screen)screen=QGuiApplication::primaryScreen();
            if(!screen)return;
            const auto bounds=screen->availableGeometry().adjusted(8,8,-8,-8);
            QRect rect=safe->frameGeometry();
            const auto saved=state->preview.dockedSize;
            QSize initial=saved.isValid()?saved:QSize(680,420);
            const QSize maximum(qMin(bounds.width(),qMax(480,bounds.width()*4/5)),
                                qMin(bounds.height(),qMax(320,bounds.height()*4/5)));
            initial=initial.expandedTo(QSize(qMin(360,maximum.width()),qMin(240,maximum.height())))
                           .boundedTo(maximum);
            rect.setSize(initial);
            rect.moveTopLeft(state->preview.dockedOrigin);
            rect.moveLeft(qBound(bounds.left(),rect.left(),bounds.right()-rect.width()+1));
            rect.moveTop(qBound(bounds.top(),rect.top(),bounds.bottom()-rect.height()+1));
            if(rect!=safe->frameGeometry())safe->setGeometry(rect);
        });
    });
    content->hide();
    dock->setWidget(content);
    main->addDockWidget(Qt::RightDockWidgetArea,dock);
    dock->show();content->show();
    main->resizeDocks({dock},{qMax(260,main->height()*2/3)},Qt::Vertical);
    main->resizeDocks({dock},{qMax(380,main->width()/2)},Qt::Horizontal);
    state->preview.dockedSize=dock->size();
    state->preview.dockedOrigin=dock->mapToGlobal(QPoint());
    updatePreviewLayout();
    return true;
}
void Panels::restorePreview(QMainWindow *main) {
    if(!main||state->preview.main!=main||!state->preview.content)return;
    restorePictureInPicture();
    state->preview.restoreFader();
    state->preview.previewTally.restore();state->preview.programTally.restore();
    const auto item=state->preview;
    if(item.dock&&collapsed(item.dock))expand(item.dock);
    if(!item.content)return;
    auto *dock=item.dock.data();
    auto *content=item.content.data();
    if(dock){content->hide();dock->hide();}
    if(item.studioPreviewHiddenByUs&&item.studioPreview)item.studioPreview->show();
    if(item.studioProgramHiddenByUs&&item.studioProgram)item.studioProgram->show();
    restoreStudioControlStrip();
    if(item.studioOptionsLayout)item.studioOptionsLayout->setDirection(item.originalOptionsDirection);
    if(item.canvasLayout&&item.studioOptions)
        item.canvasLayout->setAlignment(item.studioOptions,item.originalOptionsAlignment);
    if(item.canvasLayout) {
        if(item.studioPreview) {
            const int idx=item.canvasLayout->indexOf(item.studioPreview);
            if(idx>=0)item.canvasLayout->setStretch(idx,item.originalPreviewStretch);
        }
        if(item.studioProgram) {
            const int idx=item.canvasLayout->indexOf(item.studioProgram);
            if(idx>=0)item.canvasLayout->setStretch(idx,item.originalProgramStretch);
        }
    }
    if(item.previewTitle&&item.previewTitle->font()==item.appliedPreviewFont)
        item.previewTitle->setFont(item.originalPreviewFont);
    if(item.programTitle&&item.programTitle->font()==item.appliedProgramFont)
        item.programTitle->setFont(item.originalProgramFont);
    if(item.studioToolbar)delete item.studioToolbar.data();
    if(item.canvasLayout)item.canvasLayout->setDirection(item.originalDirection);
    if(dock){
        main->removeDockWidget(dock);
        // QDockWidget owns its content. Return the original widget tree
        // to OBS before deleting the temporary dock.
        content->setParent(main);
        main->setCentralWidget(content);
        content->show();
        delete dock;
    }
    state->preview={};
}
void Panels::restoreStudioControlStrip() {
    auto &entry=state->preview;
    auto *scroll=entry.transitionStrip.data();
    if(!scroll||!entry.canvasLayout)return;
    const int pos=entry.canvasLayout->indexOf(scroll);
    if(auto *root=qobject_cast<QBoxLayout*>(entry.content->layout()))root->removeWidget(scroll);
    QWidget *widget=scroll->takeWidget(); // transfer OBS-owned widget, never delete it
    entry.canvasLayout->removeWidget(scroll);
    if(widget) {
        widget->hide();
        widget->setParent(entry.canvas);
        const int restorePos=entry.originalOptionsPosition>=0?entry.originalOptionsPosition:pos;
        entry.canvasLayout->insertWidget(restorePos,widget,entry.originalOptionsStretch);
        entry.canvasLayout->setAlignment(widget,entry.originalOptionsAlignment);
        widget->show();
    }
    delete scroll;
    entry.transitionStrip=nullptr;
}
void Panels::restorePictureInPicture() {
    auto &e=state->preview;
    if(!e.pipActive)return;
    e.pipActive=false;e.pipDragging=false;
    if(e.pipMotion){e.pipMotion->stop();e.pipMotion->deleteLater();e.pipMotion=nullptr;}
    if(e.pipTitle){
        e.pipTitle->setSizePolicy(e.pipTitlePolicy);
        if(e.pipTitleHadCursor)e.pipTitle->setCursor(e.pipTitleCursor);else e.pipTitle->unsetCursor();
    }
    e.pipTitle=nullptr;
    if(e.pipPreview)e.pipPreview->setMaximumSize(e.pipOriginalPreviewMax);
    if(e.pipProgram){
        e.pipProgram->setProperty("aftermarket-studio-pip",QVariant{});
        e.pipProgram->setAutoFillBackground(e.pipOriginalFill);
        e.pipProgram->setMaximumSize(e.pipOriginalProgramMax);
        if(e.canvasLayout&&e.canvasLayout->indexOf(e.pipProgram)<0)
            e.canvasLayout->insertWidget(qBound(0,e.pipProgramPosition,e.canvasLayout->count()),e.pipProgram,e.pipProgramStretch,e.pipProgramAlignment);
    }
    if(e.canvas&&e.pipSizeObserver)e.canvas->installEventFilter(e.pipSizeObserver);
    e.pipSizeObserver=nullptr;e.pipProgram=nullptr;e.pipPreview=nullptr;e.pipTarget={};
}
void Panels::updatePictureInPicture() {
    auto &e=state->preview;
    if(!e.studioPreview||!e.studioProgram||!e.canvasLayout||!e.canvas)return;
    auto *program=e.studioProgram.data(),*preview=e.studioPreview.data();
    const bool entering=!e.pipActive;
    const QRect start=e.pipEnterStart.isValid()?e.pipEnterStart:program->geometry();
    if(entering)e.pipEnterStart={};
    if(entering){
        const int index=e.canvasLayout->indexOf(program);
        if(index<0)return;
        // OBS 32's size observer equalizes sibling display sizes. Suspend only
        // the uniquely identified native observer while the layout is asymmetric;
        // never replace the renderer, reparent a surface or change scene state.
        const auto observers=e.main->findChildren<QObject*>();
        QObject *observer=nullptr;
        for(auto *o:observers)if(QByteArray(o->metaObject()->className())=="PreviewProgramSizeObserver"){
            if(observer)return; // ambiguous native host, preserve standard layout
            observer=o;
        }
        if(observer){e.canvas->removeEventFilter(observer);e.pipSizeObserver=observer;}
        e.pipActive=true;e.pipProgram=program;e.pipPreview=preview;
        e.pipOriginalProgramMax=program->maximumSize();e.pipOriginalPreviewMax=preview->maximumSize();
        e.pipOriginalFill=program->autoFillBackground();
        if(auto *label=program->findChild<QLabel*>()){
            e.pipTitle=label;e.pipTitlePolicy=label->sizePolicy();
            e.pipTitleHadCursor=label->testAttribute(Qt::WA_SetCursor);e.pipTitleCursor=label->cursor();
            auto policy=e.pipTitlePolicy;policy.setHorizontalPolicy(QSizePolicy::Ignored);
            label->setSizePolicy(policy);label->setCursor(Qt::SizeAllCursor);
        }
        e.pipProgramPosition=index;e.pipProgramStretch=e.canvasLayout->stretch(index);
        e.pipProgramAlignment=e.canvasLayout->itemAt(index)->alignment();
        e.canvasLayout->removeWidget(program);
        program->setProperty("aftermarket-studio-pip",true);
        program->setAutoFillBackground(true);
        program->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        preview->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        e.canvasLayout->activate();
    }
    // A previously queued native equalization can finish immediately after
    // entry. Restore the unbounded preview once that queued work is observed.
    if(preview->maximumWidth()!=QWIDGETSIZE_MAX||preview->maximumHeight()!=QWIDGETSIZE_MAX)
        preview->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
    if(program->maximumWidth()!=QWIDGETSIZE_MAX||program->maximumHeight()!=QWIDGETSIZE_MAX)
        program->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
    const QRect bounds=preview->geometry().intersected(e.canvas->contentsRect()).adjusted(8,8,-8,-8);
    if(bounds.width()<1||bounds.height()<1)return;
    const int title=program->findChild<QLabel*>()?program->findChild<QLabel*>()->sizeHint().height():20;
    const int insetWidth=qMin(qMin(bounds.width(),420),qMax(160,qRound(bounds.width()*.30)));
    const int insetHeight=qMin(bounds.height(),qRound(insetWidth*9./16.)+title);
    const QRect target(QPoint(bounds.left()+qRound((bounds.width()-insetWidth)*e.pipAnchor.x()),
                              bounds.top()+qRound((bounds.height()-insetHeight)*e.pipAnchor.y())),QSize(insetWidth,insetHeight));
    if(e.pipMotion&&e.pipTarget!=target){e.pipMotion->stop();e.pipMotion->deleteLater();e.pipMotion=nullptr;}
    e.pipTarget=target;
    if(entering&&layoutMotionAllowed()&&start.isValid()&&start!=target){
        auto *animation=new QVariantAnimation(this);e.pipMotion=animation;
        animation->setObjectName("aftermarket-studio-pip-motion");
        animation->setDuration(220);animation->setEasingCurve(QEasingCurve::OutCubic);
        animation->setStartValue(start);animation->setEndValue(target);
        QPointer<QWidget> safe(program);
        connect(animation,&QVariantAnimation::valueChanged,this,[safe](const QVariant &v){if(safe){safe->setGeometry(v.toRect());safe->raise();}});
        connect(animation,&QVariantAnimation::finished,this,[this,animation]{if(state->preview.pipMotion==animation)state->preview.pipMotion=nullptr;animation->deleteLater();});
        program->setGeometry(start);animation->start();
    }else if(!e.pipMotion&&program->geometry()!=target)program->setGeometry(target);
    program->raise();
}
void Panels::updatePreviewLayout() {
    auto &entry=state->preview;
    if(!entry.main||!entry.content||!entry.canvasLayout||!entry.canvas)return;
    if(entry.pipActive&&(entry.mode!=StudioViewMode::PictureInPicture||!entry.pipProgram||
        !entry.transitionStrip||!entry.transitionStrip->widget()))restorePictureInPicture();
    const bool studio=entry.canvasLayout->count()>entry.baseWidgetCount||entry.pipActive;
    // OBS dynamically creates and destroys these widgets on Studio Mode
    // changes. Read the live layout, never retain a stale raw program pointer.
    QWidget *options=nullptr,*program=nullptr;
    QBoxLayout *optionsLayout=nullptr;
    auto *root=qobject_cast<QBoxLayout*>(entry.content->layout());
    const bool stripBelow=entry.transitionStrip&&root&&root->indexOf(entry.transitionStrip)>=0;
    if(studio&&stripBelow&&(entry.canvasLayout->count()>=3||entry.pipActive)){
        options=entry.transitionStrip->widget();
        program=entry.pipActive?entry.pipProgram.data():entry.canvasLayout->itemAt(entry.canvasLayout->count()-1)->widget();
        optionsLayout=options?qobject_cast<QBoxLayout*>(options->layout()):nullptr;
        if(!optionsLayout||!program||!program->findChild<QLabel*>()){
            options=nullptr;program=nullptr;optionsLayout=nullptr;
        }
    }else if(studio&&entry.canvasLayout->count()>=4) {
        options=entry.canvasLayout->itemAt(entry.canvasLayout->count()-2)->widget();
        if(auto *scroll=qobject_cast<QScrollArea*>(options))options=scroll->widget();
        program=entry.canvasLayout->itemAt(entry.canvasLayout->count()-1)->widget();
        optionsLayout=options?qobject_cast<QBoxLayout*>(options->layout()):nullptr;
        if(!optionsLayout||!program||!program->findChild<QLabel*>()) {
            options=nullptr;program=nullptr;optionsLayout=nullptr;
        }
    }
    if(entry.studioOptions!=options) {
        entry.restoreFader();
        restoreStudioControlStrip();
        // A new Studio Mode session receives new native controls.
        entry.studioOptions=options;
        entry.studioOptionsLayout=optionsLayout;
        if(optionsLayout) {
            entry.originalOptionsDirection=optionsLayout->direction();
            const int idx=entry.canvasLayout->indexOf(options);
            entry.originalOptionsAlignment=idx>=0?entry.canvasLayout->itemAt(idx)->alignment():Qt::Alignment{};
            entry.originalOptionsPosition=idx;
            entry.originalOptionsStretch=idx>=0?entry.canvasLayout->stretch(idx):0;
        }
    }
    if(entry.studioProgram!=program) {
        entry.studioProgram=program;
        entry.originalProgramStretch=program?
            entry.canvasLayout->stretch(entry.canvasLayout->indexOf(program)):0;
        entry.studioProgramHiddenByUs=false;
        entry.programTitle=nullptr;
    }
    auto *preview=entry.canvas->findChild<QWidget*>("previewContainer",Qt::FindDirectChildrenOnly);
    if(entry.studioPreview!=preview) {
        entry.studioPreview=preview;
        entry.studioPreviewHiddenByUs=false;
        entry.previewTitle=nullptr;
    }
    if(auto *bar=entry.studioToolbar.data())bar->setVisible(studio&&optionsLayout!=nullptr);
    const auto *host=entry.dock?static_cast<QWidget*>(entry.dock.data()):entry.content.data();
    const int width=host->width(),height=host->height();
    const bool wide=width>=900;
    const bool pip=studio&&optionsLayout&&program&&preview&&entry.mode==StudioViewMode::PictureInPicture;
    const bool compact=studio&&!wide&&!pip;
    auto desired=compact?QBoxLayout::BottomToTop:entry.originalDirection;
    if(entry.canvasLayout->direction()!=desired)entry.canvasLayout->setDirection(desired);
    if(optionsLayout) {
        const bool horizontal=compact||(root&&root->direction()==QBoxLayout::TopToBottom&&root->indexOf(entry.canvas)>=0);
        const auto optionDirection=horizontal?QBoxLayout::LeftToRight:entry.originalOptionsDirection;
        if(optionsLayout->direction()!=optionDirection)optionsLayout->setDirection(optionDirection);
        if(horizontal&&!entry.transitionStrip&&entry.canvasLayout->indexOf(options)>=0) {
            const int position=entry.canvasLayout->indexOf(options);
            options->hide();
            entry.canvasLayout->removeWidget(options);
            auto *scroll=new QScrollArea(entry.canvas);
            scroll->setObjectName("aftermarket-studio-transition-strip");
            scroll->setFrameShape(QFrame::NoFrame);
            scroll->setWidgetResizable(false);
            scroll->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            scroll->setMinimumWidth(0);
            scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
            scroll->setFixedHeight(qBound(54,options->sizeHint().height()+
                scroll->style()->pixelMetric(QStyle::PM_ScrollBarExtent)+6,80));
            scroll->setWidget(options);
            entry.canvasLayout->insertWidget(position,scroll);
            entry.canvasLayout->setAlignment(scroll,{});
            entry.transitionStrip=scroll;
            scroll->show();
            options->show();
            QPointer<QScrollArea> safeScroll(scroll);
            connect(options,&QObject::destroyed,this,[this,safeScroll]{
                if(!safeScroll||state->preview.transitionStrip!=safeScroll)return;
                QTimer::singleShot(0,this,[this,safeScroll]{
                    if(safeScroll&&state->preview.transitionStrip==safeScroll) {
                        restoreStudioControlStrip();
                        updatePreviewLayout();
                    }
                });
            });
            auto updateArrows=[this,safeScroll] {
                if(!safeScroll||state->preview.transitionStrip!=safeScroll)return;
                auto *scroll=safeScroll.data();
                auto *bar=state->preview.studioToolbar.data();
                if(!bar)return;
                auto *sb=scroll->horizontalScrollBar();
                const int max=sb->maximum();
                for(const auto &step:{std::pair{"left",-1},std::pair{"right",1}}) {
                    auto *button=bar->findChild<QToolButton*>(
                        QStringLiteral("aftermarket-studio-scroll-")+step.first);
                    if(!button)continue;
                    button->setVisible(max>0);
                    button->setEnabled(step.second<0?sb->value()>0:sb->value()<max);
                }
            };
            // Qt recalculates the scrollbar range *during* geometry changes.
            // Never re-enter layout work from those synchronous signals.
            connect(scroll->horizontalScrollBar(),&QScrollBar::rangeChanged,this,
                [this,updateArrows](int,int){QTimer::singleShot(0,this,updateArrows);});
            connect(scroll->horizontalScrollBar(),&QScrollBar::valueChanged,this,
                [this,updateArrows](int){QTimer::singleShot(0,this,updateArrows);});
            QTimer::singleShot(0,this,updateArrows);
        } else if(!horizontal&&entry.transitionStrip) {
            restoreStudioControlStrip();
        }
        if(auto *scroll=entry.transitionStrip.data()) {
            // Preserve the original OBS widget and its QVBoxLayout object.
            // Only the scroll wrapper moves: stacked between surfaces, wide
            // below the canvas and above the native source context toolbar.
            if(!compact&&root&&root->indexOf(scroll)<0){
                entry.canvasLayout->removeWidget(scroll);
                root->insertWidget(root->indexOf(entry.canvas)+1,scroll);
                scroll->show();
            }else if(compact&&entry.canvasLayout->indexOf(scroll)<0){
                if(root)root->removeWidget(scroll);
                entry.canvasLayout->insertWidget(entry.originalOptionsPosition,scroll);
                scroll->show();
            }
            // Wide Studio is a performance surface: expand the original
            // native control strip, giving the real T-bar room to move.
            // Keep all items in OBS's own layout (quick transition indices
            // and lifetime are managed by OBS).
            QSlider *fader=nullptr;
            if(wide)for(int i=0;i<optionsLayout->count();++i)
                if(auto *slider=qobject_cast<QSlider*>(optionsLayout->itemAt(i)->widget()))
                    if(slider->orientation()==Qt::Horizontal&&slider->property("class").toString()=="slider-tbar"){fader=slider;break;}
            if(entry.performanceFader!=fader){
                entry.restoreFader();
                if(fader){
                    entry.performanceFader=fader;
                    entry.originalFaderMinimum=fader->minimumWidth();
                    entry.originalFaderStretch=optionsLayout->stretch(optionsLayout->indexOf(fader));
                }
            }
            if(fader){
                const int index=optionsLayout->indexOf(fader);
                const int width=qMax(220,entry.originalFaderMinimum);
                if(fader->minimumWidth()!=width)fader->setMinimumWidth(width);
                if(optionsLayout->stretch(index)!=3)optionsLayout->setStretch(index,3);
            }
            if(scroll->widgetResizable()!=bool(fader))scroll->setWidgetResizable(bool(fader));
            if(!fader&&options->size()!=options->sizeHint())options->adjustSize();
        }
    }
    if(!entry.transitionStrip) {
        if(auto *bar=entry.studioToolbar.data())
            for(const auto &name:{"left","right"})
                if(auto *button=bar->findChild<QToolButton*>(QStringLiteral("aftermarket-studio-scroll-")+name))
                    button->hide();
    }
    const bool focusAuto=width<430||height<380;
    const bool showProgram=optionsLayout&&(entry.mode==StudioViewMode::Program||
        (entry.mode==StudioViewMode::Auto&&focusAuto));
    const bool showPreview=optionsLayout&&entry.mode==StudioViewMode::Preview;
    if(entry.studioPreview) {
        if(showProgram&&!entry.studioPreviewHiddenByUs&&entry.studioPreview->isVisible()){
            entry.studioPreview->hide();entry.studioPreviewHiddenByUs=true;
        } else if(!showProgram&&entry.studioPreviewHiddenByUs) {
            entry.studioPreviewHiddenByUs=false;entry.studioPreview->show();
        }
    }
    if(entry.studioProgram) {
        if(showPreview&&!entry.studioProgramHiddenByUs&&entry.studioProgram->isVisible()){
            entry.studioProgram->hide();entry.studioProgramHiddenByUs=true;
        } else if(!showPreview&&entry.studioProgramHiddenByUs) {
            entry.studioProgramHiddenByUs=false;entry.studioProgram->show();
        }
    }
    // Give the live Program a little more space in stacked mode. Focus
    // modes give the selected native display the available space instead
    // of leaving an OBS-sized empty region above/below it.
    auto applyStretch=[&](QWidget *widget,int amount){
        const int index=widget?entry.canvasLayout->indexOf(widget):-1;
        if(index>=0&&entry.canvasLayout->stretch(index)!=amount)
            entry.canvasLayout->setStretch(index,amount);
    };
    applyStretch(entry.studioPreview,compact?(showProgram?0:showPreview?6:2):studio&&optionsLayout?(showProgram?0:1):entry.originalPreviewStretch);
    applyStretch(entry.studioProgram,compact?(showPreview?0:showProgram?6:3):studio&&optionsLayout?(showPreview?0:1):entry.originalProgramStretch);
    auto *nativePreviewTitle=entry.studioPreview?
        entry.studioPreview->findChild<QLabel*>("previewLabel"):nullptr;
    auto *nativeProgramTitle=entry.studioProgram?
        entry.studioProgram->findChild<QLabel*>():nullptr;
    auto adaptFont=[compact](QPointer<QLabel> &tracked,QLabel *now,QFont &original,QFont &applied){
        if(tracked!=now){
            if(tracked&&tracked->font()==applied)tracked->setFont(original);
            tracked=now;
            if(now)original=now->font();
        }
        if(!tracked)return;
        if(compact){
            QFont font=original;
            font.setWeight(QFont::Medium);
            if(font.pixelSize()>0)font.setPixelSize(qMax(9,font.pixelSize()-1));
            else if(font.pointSizeF()>0)font.setPointSizeF(qMax(7.5,font.pointSizeF()-0.5));
            applied=font;
            if(tracked->font()!=font)tracked->setFont(font);
        } else if(tracked->font()==applied&&tracked->font()!=original){
            tracked->setFont(original);
        }
    };
    adaptFont(entry.previewTitle,nativePreviewTitle,entry.originalPreviewFont,entry.appliedPreviewFont);
    adaptFont(entry.programTitle,nativeProgramTitle,entry.originalProgramFont,entry.appliedProgramFont);
    if(pip)updatePictureInPicture();
    // Deck role accents are local to the wide workspace; Program is the on-air
    // composition, not a claim that streaming/recording is active.
    if(studio&&optionsLayout&&(wide||pip)){
        const bool light=entry.content->palette().color(QPalette::Window).lightness()>140;
        entry.previewTally.apply(nativePreviewTitle,QColor(light?"#237b50":"#65b68b"));
        entry.programTally.apply(nativeProgramTitle,QColor(light?"#b53f3b":"#e37d78"));
    }else{
        entry.previewTally.restore();entry.programTally.restore();
    }
    if(auto *bar=entry.studioToolbar.data())
        if(auto *jump=bar->findChild<QToolButton*>("aftermarket-studio-fader"))
            jump->setVisible(wide&&entry.performanceFader&&entry.transitionStrip);

    if(auto *bar=entry.studioToolbar.data()) {
        if(auto *hint=bar->findChild<QLabel*>("aftermarket-studio-hint")){
            const auto mode=pip?"Picture in picture":showPreview?"Preview focus":showProgram?"Program focus":wide?"Side by side":"Stacked";
            hint->setText(mode);
            hint->setVisible(width>=650);
        }
    }
}
void Panels::restoreExpandedBounds(QDockWidget *dock){
    if(!dock||!state->pendingExpansion.contains(dock))return;
    const auto bounds=state->pendingExpansion.take(dock);
    dock->setMaximumHeight(bounds.maximum);
    dock->setMinimumHeight(bounds.minimum);
    if(bounds.showContent&&bounds.content&&dock->widget()==bounds.content)bounds.content->show();
    if(bounds.main&&!dock->isFloating()&&dock->isVisible()){
        bounds.main->resizeDocks({dock},{bounds.height},Qt::Vertical);
        bounds.main->resizeDocks({dock},{bounds.width},Qt::Horizontal);
    }
}
void Panels::stopHeightMotion(QDockWidget *dock){
    auto animation=state->heightMotions.take(dock);
    if(animation){animation->stop();delete animation.data();}
    // Emergency restore and rapid interruption must not strand a native
    // dock with its temporary expanding maximumHeight constraint.
    restoreExpandedBounds(dock);
}
void Panels::startHeightMotion(QDockWidget *dock,int start,int finish,
                              std::function<void()> completed){
    if(!dock||start==finish){if(completed)completed();return;}
    stopHeightMotion(dock);
    if(!state->observedDocks.contains(dock)){
        state->observedDocks.insert(dock);
        connect(dock,&QObject::destroyed,this,[this,dock]{
            state->observedDocks.remove(dock);
            state->heightMotions.remove(dock);
            state->pendingExpansion.remove(dock);
        });
    }
    auto *animation=new QVariantAnimation(dock);
    animation->setObjectName("aftermarket-dock-height-motion");
    animation->setDuration(165);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    QPointer<QDockWidget> safe=dock;
    QPointer<QMainWindow> main=owner(dock);
    // Sample elapsed time rather than replaying missed frames. At most
    // five native layout updates (including endpoint) over 165 ms, even
    // when Qt samples the animation at its normal 60 Hz cadence.
    connect(animation,&QVariantAnimation::valueChanged,this,
        [this,safe,main,animation,start,finish,budget=MotionFrameBudget{}](const QVariant &) mutable {
            if(!safe)return;
            if(!layoutMotionAllowed()&&animation->currentTime()<animation->duration()){
                // Schedule endpoint outside this valueChanged callback.
                QPointer<QVariantAnimation> pending=animation;
                QTimer::singleShot(0,animation,[pending]{if(pending)pending->setCurrentTime(pending->duration());});
                return;
            }
            if(!budget.advance(animation->currentTime(),animation->duration()))return;
            const auto progress=QEasingCurve(QEasingCurve::InOutCubic).valueForProgress(budget.progress(animation->duration()));
            const int height=qRound(start+(finish-start)*progress);
            if(safe->minimumHeight()==height&&safe->maximumHeight()==height)return;
            safe->setFixedHeight(height);
            if(main&&!safe->isFloating()&&safe->isVisible())
                main->resizeDocks({safe},{height},Qt::Vertical);
        });
    connect(animation,&QVariantAnimation::finished,this,
        [this,safe,animation,completed=std::move(completed)]{
            if(safe&&state->heightMotions.value(safe)==animation){
                state->heightMotions.remove(safe);
                if(completed)completed();
            }
            animation->deleteLater();
        });
    state->heightMotions.insert(dock,animation);
    animation->start();
}
bool Panels::motionAllowed() const{return state->motionEnabled&&state->motionEnabled();}
void Panels::setLayoutMotionGuard(std::function<bool()> guard){state->layoutMotionGuard=std::move(guard);}
bool Panels::layoutMotionAllowed() const{return motionAllowed()&&(!state->layoutMotionGuard||state->layoutMotionGuard());}
bool Panels::collapsed(QDockWidget *dock)const {return state->entries.contains(dock);}
bool Panels::dimensionsAvailable(QDockWidget *dock)const {return dock&&!collapsed(dock)&&!state->pendingExpansion.contains(dock);}
bool Panels::canCollapse(QDockWidget *dock)const {
    if(!dock)return false;
    if(collapsed(dock)||state->pendingExpansion.contains(dock))return true;
    if(dock->property("aftermarket-dimensions-locked").toBool())return false;
    auto *main=owner(dock);
    return main&&dock->isVisible()&&!dock->isFloating()&&dock->widget()&&
        dock->widget()->isVisible()&&!(dock->features()&QDockWidget::DockWidgetVerticalTitleBar)&&
        main->dockWidgetArea(dock)!=Qt::NoDockWidgetArea&&main->tabifiedDockWidgets(dock).isEmpty()&&
        headerHeight(dock)>=8&&headerHeight(dock)<dock->height()-4;
}
QAction *Panels::addCollapseAction(QMenu *menu,QDockWidget *dock) {
    if(!menu)return nullptr;
    const bool isCollapsed=collapsed(dock);
    auto *action=menu->addAction(isCollapsed?"Expand":"Collapse");
    action->setObjectName("aftermarket-collapse-action");
    action->setEnabled(canCollapse(dock));
    QPointer<Panels> owner=this;
    QPointer<QDockWidget> target=dock;
    connect(action,&QAction::triggered,menu,[owner,target]{
        if(owner&&target)owner->toggle(target);
    });
    return action;
}
bool Panels::toggle(QDockWidget *dock,bool animate) {
    if(collapsed(dock))return expand(dock,animate);
    if(state->pendingExpansion.contains(dock))stopHeightMotion(dock);
    if(!canCollapse(dock))return false;
    State::Entry entry{dock->widget(),owner(dock),dock->minimumHeight(),dock->maximumHeight(),
        dock->height(),headerHeight(dock),dock->minimumWidth(),dock->width(),dock->widget()->isHidden(),{},{},{}};
    entry.destroyed=connect(dock,&QObject::destroyed,this,[this,dock]{
        state->entries.remove(dock);
        state->heightMotions.remove(dock);
        state->pendingExpansion.remove(dock);
    });
    entry.location=connect(dock,&QDockWidget::dockLocationChanged,this,[this,dock]{expand(dock,false);});
    entry.floating=connect(dock,&QDockWidget::topLevelChanged,this,[this,dock]{expand(dock,false);});
    state->entries.insert(dock,entry);
    // Hidden content no longer contributes a width hint; keep the column
    // width so the title does not collapse to an ellipsis.
    dock->setMinimumWidth(entry.width);
    const bool motion=animate&&layoutMotionAllowed()&&
        dock->isVisible()&&dock->height()>entry.header+24&&
        dock->style()->styleHint(QStyle::SH_Widget_Animate,nullptr,dock);
    if(motion)dock->setMinimumHeight(entry.height);
    dock->widget()->hide();
    if(!motion)dock->setMinimumHeight(0);
    dock->setMaximumHeight(motion?entry.height:entry.header);
    dock->updateGeometry();
    if(motion) {
        if(entry.main)entry.main->resizeDocks({dock},{entry.height},Qt::Vertical);
        QPointer<QDockWidget> safe=dock;
        startHeightMotion(dock,entry.height,entry.header,[safe]{
            if(safe)safe->setMinimumHeight(0);
        });
    }else if(entry.main)entry.main->resizeDocks({dock},{entry.header},Qt::Vertical);
    return true;
}
bool Panels::expand(QDockWidget *dock,bool animate) {
    if(!collapsed(dock))return false;
    const auto e=state->entries.take(dock);
    disconnect(e.destroyed);disconnect(e.location);disconnect(e.floating);
    const int current=dock->maximumHeight();
    stopHeightMotion(dock);
    if(dock->minimumWidth()==e.width)dock->setMinimumWidth(e.minimumWidth);
    const bool motion=animate&&layoutMotionAllowed()&&
        dock->isVisible()&&!dock->isFloating()&&e.height>current+24&&
        dock->style()->styleHint(QStyle::SH_Widget_Animate,nullptr,dock);
    dock->setMinimumHeight(motion?current:e.minimum);
    dock->setMaximumHeight(motion?current:e.maximum);
    if(!motion&&e.content&&e.content==dock->widget()&&!e.contentWasHidden)e.content->show();
    dock->updateGeometry();
    if(motion){
        QPointer<QDockWidget> safe=dock;
        startHeightMotion(dock,current,e.height,[this,safe]{
            if(safe)restoreExpandedBounds(safe);
        });
        state->pendingExpansion.insert(dock,{e.minimum,e.maximum,e.height,e.width,e.main,e.content,!e.contentWasHidden});
    }else if(e.main&&!dock->isFloating()&&dock->isVisible()) {
        e.main->resizeDocks({dock},{e.height},Qt::Vertical);
        e.main->resizeDocks({dock},{e.width},Qt::Horizontal);
    }
    return true;
}
void Panels::restoreAll() {
    for(auto *dock:state->entries.keys())expand(dock,false);
    for(auto *dock:state->heightMotions.keys())stopHeightMotion(dock);
}
bool Panels::eventFilter(QObject *o,QEvent *event) {
    auto &pip=state->preview;
    if(pip.pipActive&&pip.pipProgram&&pip.pipPreview&&pip.canvas&&o==pip.programTitle){
        if(event->type()==QEvent::MouseButtonPress){
            auto *mouse=static_cast<QMouseEvent*>(event);
            if(mouse->button()==Qt::LeftButton){
                if(pip.pipMotion){pip.pipMotion->stop();pip.pipMotion->deleteLater();pip.pipMotion=nullptr;}
                pip.pipDragging=true;
                pip.pipDragOffset=pip.canvas->mapFromGlobal(mouse->globalPosition().toPoint())-pip.pipProgram->pos();
                return true;
            }
        }else if(event->type()==QEvent::MouseMove&&pip.pipDragging){
            auto *mouse=static_cast<QMouseEvent*>(event);
            if(!(mouse->buttons()&Qt::LeftButton)){pip.pipDragging=false;return false;}
            const auto bounds=pip.pipPreview->geometry().intersected(pip.canvas->contentsRect()).adjusted(8,8,-8,-8);
            const auto pos=pip.canvas->mapFromGlobal(mouse->globalPosition().toPoint())-pip.pipDragOffset;
            pip.pipAnchor={qBound(0.,qreal(pos.x()-bounds.left())/qMax(1,bounds.width()-pip.pipProgram->width()),1.),
                           qBound(0.,qreal(pos.y()-bounds.top())/qMax(1,bounds.height()-pip.pipProgram->height()),1.)};
            updatePictureInPicture();return true;
        }else if(event->type()==QEvent::MouseButtonRelease&&pip.pipDragging){
            if(static_cast<QMouseEvent*>(event)->button()!=Qt::LeftButton)return false;
            pip.pipDragging=false;
            // Write once at the end of the drag, never from layout/resize.
            if(!state->studioSettingsPath.isEmpty()){
                QSettings settings(state->studioSettingsPath,QSettings::IniFormat);
                settings.setValue("studio/pipX",pip.pipAnchor.x());
                settings.setValue("studio/pipY",pip.pipAnchor.y());
                settings.sync();
            }
            return true;
        }
    }

    if(o==state->preview.dock&&event->type()==QEvent::Resize&&
       state->preview.dock&&!state->preview.dock->isFloating()) {
        state->preview.dockedSize=state->preview.dock->size();
        state->preview.dockedOrigin=state->preview.dock->mapToGlobal(QPoint());
    }
    if(state->preview.content && (o==state->preview.content||o==state->preview.dock||o==state->preview.canvas||
        o==state->preview.canvasLayout||o==state->preview.studioOptions||
        o==state->preview.studioOptionsLayout||o==state->preview.previewTitle||o==state->preview.programTitle) &&
        (event->type()==QEvent::Resize||event->type()==QEvent::ChildAdded||
         event->type()==QEvent::ChildRemoved||event->type()==QEvent::LayoutRequest||
         event->type()==QEvent::Show||event->type()==QEvent::Hide)) {
        if(!state->preview.refreshPending) {
            state->preview.refreshPending=true;
            QTimer::singleShot(0,this,[this]{
                state->preview.refreshPending=false;
                updatePreviewLayout();
            });
        }
    }
    if(event->type()==QEvent::Close&&qobject_cast<QMainWindow*>(o)) {
        for(auto *dock:state->entries.keys())if(state->entries.value(dock).main==o)expand(dock,false);
        restorePreview(qobject_cast<QMainWindow*>(o));
        return false;
    }
    auto *dock=qobject_cast<QDockWidget*>(o);
    if(dock) {
        if(event->type()==QEvent::Hide||event->type()==QEvent::Close){
            expand(dock,false);
            stopHeightMotion(dock);
        }
        if(event->type()==QEvent::MouseButtonRelease) {
            auto *mouse=static_cast<QMouseEvent*>(event);
            const int header=collapsed(dock)?state->entries.value(dock).header:headerHeight(dock);
            if(mouse->button()==Qt::MiddleButton&&mouse->position().y()>=0&&mouse->position().y()<header&&
               dock->rect().contains(mouse->position().toPoint())&&toggle(dock))return true;
        }
    }
    return false;
}
QWidget *Panels::createPage(QMainWindow *main,QWidget *parent) {
    auto *dlg=new QWidget(parent);
    auto *layout=new QVBoxLayout(dlg);
    auto *hint=new QLabel("Use a dock title’s three-dot menu or middle-click its title to collapse/expand. You can also choose a panel here. Floating and tabbed docks are left alone.",dlg);
    hint->setWordWrap(true);layout->addWidget(hint);
    auto *previewRow=new QHBoxLayout;
    auto *previewToggle=new QPushButton("Make preview dockable",dlg);
    previewToggle->setObjectName("augment-preview-toggle");
    previewToggle->setToolTip("Move the existing OBS canvas into a movable, floatable, closable native dock. Session-only; restores when OBS closes.");
    auto *previewShow=new QPushButton("Show preview",dlg);
    previewShow->setObjectName("augment-preview-show");
    previewShow->setToolTip("Reopen a preview dock that was closed or hidden.");
    previewRow->addWidget(previewToggle,1);
    previewRow->addWidget(previewShow);
    layout->addLayout(previewRow);
    auto *previewStatus=new QLabel(dlg);
    previewStatus->setWordWrap(true);layout->addWidget(previewStatus);
    auto *list=new QListWidget(dlg);list->setObjectName("augment-panel-list");layout->addWidget(list,1);
    auto *status=new QLabel(dlg);status->setWordWrap(true);layout->addWidget(status);
    auto *buttons=new QHBoxLayout;
    auto *toggleButton=new QPushButton("Collapse / expand",dlg);toggleButton->setObjectName("augment-panel-toggle");
    auto *restoreButton=new QPushButton("Expand all",dlg);
    auto *refreshButton=new QPushButton("Refresh",dlg);refreshButton->setObjectName("augment-panel-refresh");
    buttons->addWidget(toggleButton);buttons->addWidget(restoreButton);buttons->addWidget(refreshButton);layout->addLayout(buttons);
    auto targets=std::make_shared<QVector<QPointer<QDockWidget>>>();
    QPointer<Panels> safe(this);
    QPointer<QMainWindow> window(main);
    auto refresh=[=]{
        if(!safe||!window)return;
        const bool docked=safe->previewDocked(window);
        const auto *canvas=window->centralWidget()?
            window->centralWidget()->findChild<QWidget*>("canvasEditor",Qt::FindDirectChildrenOnly):nullptr;
        previewToggle->setEnabled(docked||(canvas&&window->centralWidget()->findChild<QWidget*>("contextContainer",Qt::FindDirectChildrenOnly)));
        previewToggle->setText(docked?"Restore fixed preview":"Make preview dockable");
        const auto *previewDock=docked?safe->previewDock(window):nullptr;
        previewShow->setEnabled(previewDock&&!previewDock->isVisible());
        if(!docked&&canvas)
            previewStatus->setText("The existing preview stays in OBS until you enable docking. The source controls move with it.");
        else if(docked)
            previewStatus->setText(previewDock->isFloating()?"Preview is floating. Drag its title to dock.":"Preview is dockable. Drag its title, float it, or close it and reopen here.");
        else
            previewStatus->setText("OBS preview widget unavailable in this window.");
        QPointer<QDockWidget> previous;
        if(list->currentRow()>=0&&list->currentRow()<targets->size())previous=targets->at(list->currentRow());
        list->clear();targets->clear();
        auto docks=window->findChildren<QDockWidget*>();
        std::sort(docks.begin(),docks.end(),[](auto *a,auto *b){return a->windowTitle().localeAwareCompare(b->windowTitle())<0;});
        for(auto *dock:docks) {
            if(owner(dock)!=window||dock->isHidden()||dock->windowTitle().isEmpty())continue;
            const auto label=dock->windowTitle()+(safe->collapsed(dock)?"  ·  Collapsed":safe->canCollapse(dock)?"  ·  Expanded":"  ·  Unavailable");
            list->addItem(label);targets->append(dock);
            if(dock==previous)list->setCurrentRow(list->count()-1);
        }
        if(list->currentRow()<0&&list->count())list->setCurrentRow(0);
        const int row=list->currentRow();
        toggleButton->setEnabled(row>=0&&row<targets->size()&&safe->canCollapse(targets->at(row)));
    };
    connect(previewToggle,&QPushButton::clicked,dlg,[=]{
        if(!safe||!window)return;
        const bool enable=!safe->previewDocked(window);
        if(!safe->setPreviewDocked(window,enable))
            status->setText("The preview could not be moved safely in this layout.");
        else status->setText(enable?"Preview moved into a native dock.":"Original fixed preview restored.");
        refresh();
    });
    connect(previewShow,&QPushButton::clicked,dlg,[=]{
        if(safe&&window&&safe->previewDocked(window))
            safe->setPreviewDocked(window,true);
        refresh();
    });
    connect(toggleButton,&QPushButton::clicked,dlg,[=]{
        const int row=list->currentRow();
        if(!safe||row<0||row>=targets->size()||!targets->at(row))return;
        auto *dock=targets->at(row).data();
        status->setText(safe->toggle(dock)?(safe->collapsed(dock)?"Panel collapsed.":"Panel expanded."):"This panel cannot be collapsed in its current layout.");
        refresh();
    });
    connect(restoreButton,&QPushButton::clicked,dlg,[=]{if(!safe)return;safe->restoreAll();status->setText("All collapsed panels expanded.");refresh();});
    connect(refreshButton,&QPushButton::clicked,dlg,refresh);
    connect(list,&QListWidget::currentRowChanged,dlg,[=](int row){
        toggleButton->setEnabled(safe&&row>=0&&row<targets->size()&&safe->canCollapse(targets->at(row)));
    });
    refresh();return dlg;
}
void Panels::showManager(QMainWindow *main) {
    if(!main)return;
    if(state->manager){state->manager->raise();state->manager->activateWindow();return;}
    auto *dlg=new QDialog(main);state->manager=dlg;
    dlg->setObjectName("aftermarket-panels");
    dlg->setWindowTitle("Aftermarket · Panels");
    dlg->setAttribute(Qt::WA_DeleteOnClose);dlg->resize(400,380);
    auto *layout=new QVBoxLayout(dlg);layout->setContentsMargins(0,0,0,0);
    layout->addWidget(createPage(main,dlg));dlg->show();
}
}
