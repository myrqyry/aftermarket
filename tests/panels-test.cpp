#include "panels.h"
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QMenu>
#include <QVBoxLayout>
#include <QListWidget>
#include <QPointer>
#include <QToolButton>
#include <QButtonGroup>
#include <QFont>
#include <QScrollArea>
#include <QScrollBar>
#include <QSlider>
#include <QScreen>
#include <QVariantAnimation>
#include <QEventLoop>
#include <QTimer>
#include <iostream>
#define REQUIRE(x) do {if(!(x)){std::cerr<<"FAILED "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(false)
int main(int argc,char **argv) {
 QApplication app(argc,argv);app.setStyle("Fusion");
 QMainWindow main;main.setCentralWidget(new QLabel("Preview",&main));
 auto *a=new QDockWidget("Sources",&main);a->setObjectName("sources");
 auto *body=new QLabel("Native contents",a);body->setMinimumSize(100,120);a->setWidget(body);
 auto *b=new QDockWidget("Scenes",&main);b->setWidget(new QLabel("Scenes",b));
 main.addDockWidget(Qt::LeftDockWidgetArea,a);main.splitDockWidget(a,b,Qt::Vertical);
 main.resize(640,480);main.show();app.processEvents();
 bool pipMotionEnabled=false;
 augment::Panels panels(nullptr,[&]{return pipMotionEnabled;});
 const int height=a->height(),max=a->maximumHeight(),min=a->minimumHeight(),width=a->width(),minWidth=a->minimumWidth();
 REQUIRE(panels.canCollapse(a));
 QMenu stateMenu;
 auto *collapse=panels.addCollapseAction(&stateMenu,a);
 REQUIRE(collapse==stateMenu.actions().first());
 REQUIRE(collapse->text()=="Collapse"&&collapse->isEnabled());
 collapse->trigger();app.processEvents();
 REQUIRE(panels.collapsed(a));
 stateMenu.clear();
 auto *expand=panels.addCollapseAction(&stateMenu,a);
 REQUIRE(expand->text()=="Expand"&&expand->isEnabled());
 expand->trigger();app.processEvents();
 REQUIRE(!panels.collapsed(a));
 REQUIRE(panels.toggle(a));app.processEvents();
 REQUIRE(panels.collapsed(a)&&body->isHidden()&&!a->isHidden());
 REQUIRE(a->height()<height/2); REQUIRE(a->width()>=width);
 REQUIRE(panels.toggle(a));app.processEvents();
 REQUIRE(!panels.collapsed(a)&&a->widget()==body&&!body->isHidden());
 REQUIRE(a->maximumHeight()==max&&a->minimumHeight()==min&&a->height()>height/2); REQUIRE(a->minimumWidth()==minWidth);
 const QPointF point(12,4);
 QMouseEvent click(QEvent::MouseButtonRelease,point,a->mapToGlobal(point.toPoint()),Qt::MiddleButton,Qt::NoButton,Qt::NoModifier);
 QApplication::sendEvent(a,&click);app.processEvents();
 REQUIRE(panels.collapsed(a));
 panels.restoreAll();app.processEvents();REQUIRE(!body->isHidden()&&!panels.collapsed(a));
 main.tabifyDockWidget(a,b);app.processEvents();REQUIRE(!panels.canCollapse(a));
 stateMenu.clear();
 auto *unavailable=panels.addCollapseAction(&stateMenu,a);
 REQUIRE(unavailable->text()=="Collapse"&&!unavailable->isEnabled());
 unavailable->trigger();app.processEvents();
 REQUIRE(!panels.collapsed(a));
 main.removeDockWidget(b);b->hide();app.processEvents();
 REQUIRE(panels.canCollapse(a));REQUIRE(panels.toggle(a));a->hide();app.processEvents();
 REQUIRE(!panels.collapsed(a)&&!body->isHidden());
 // Motion-on animates native dock height, but does not replace or clone
 // its native content; rapid reverse and motion-off must fully restore.
 a->show();app.processEvents();
 bool animateDocks=true,layoutSafe=true;
 augment::Panels motionPanels(nullptr,[&]{return animateDocks;});
 motionPanels.setLayoutMotionGuard([&]{return layoutSafe;});
 REQUIRE(motionPanels.canCollapse(a));
 // Driving the animation clock at 1 ms intervals must not cause
 // a native dock layout transaction for each sampled value.
 REQUIRE(motionPanels.toggle(a));
 auto *bounded=a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion");
 REQUIRE(bounded);
 int changed=0,last=a->maximumHeight();
 for(int t=1;t<165;++t){
     bounded->setCurrentTime(t);
     if(a->maximumHeight()!=last){++changed;last=a->maximumHeight();}
 }
 REQUIRE(changed<=5);
 bounded->setCurrentTime(165);QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);app.processEvents();
 REQUIRE(motionPanels.collapsed(a)&&body->isHidden());
 REQUIRE(motionPanels.toggle(a));
 auto *reopen=a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion");
 REQUIRE(reopen&&body->isHidden());
 reopen->setCurrentTime(165);QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);app.processEvents();
 REQUIRE(body->isVisible()&&a->minimumHeight()==min&&a->maximumHeight()==max);
 const int animationStartHeight=a->height();
 REQUIRE(motionPanels.toggle(a));
 REQUIRE(motionPanels.collapsed(a));
 auto *collapseMotion=a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion");
 REQUIRE(collapseMotion&&collapseMotion->state()==QAbstractAnimation::Running);
 // Advance the animation clock explicitly rather than depending on timer
 // scheduling under load. Compare against the current single-dock geometry.
 collapseMotion->setCurrentTime(99);app.processEvents();
 REQUIRE(a->maximumHeight()<animationStartHeight);
 REQUIRE(a->height()<animationStartHeight);
 REQUIRE(a->height()>45); // intermediate actual native dock height
 REQUIRE(motionPanels.toggle(a)); // reverse before collapse completes
 REQUIRE(!motionPanels.collapsed(a));
 auto *expandMotion=a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion");
 REQUIRE(expandMotion&&expandMotion->state()==QAbstractAnimation::Running);
 QEventLoop settle;
 QTimer::singleShot(250,&settle,&QEventLoop::quit);settle.exec();app.processEvents();
 REQUIRE(a->maximumHeight()==max&&a->minimumHeight()==min);
 REQUIRE(body->isVisible());
 REQUIRE(a->findChildren<QVariantAnimation*>("aftermarket-dock-height-motion").isEmpty());
 // Emergency restore can arrive during the expand half. It must cancel
 // motion AND restore the native dock's exact original size constraints.
 REQUIRE(motionPanels.toggle(a));
 auto *midCollapse=a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion");
 REQUIRE(midCollapse);midCollapse->setCurrentTime(99);app.processEvents();
 REQUIRE(motionPanels.toggle(a));
 REQUIRE(a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion"));
 motionPanels.restoreAll();app.processEvents();
 REQUIRE(!motionPanels.collapsed(a));
 REQUIRE(a->maximumHeight()==max&&a->minimumHeight()==min);
 REQUIRE(a->minimumWidth()==minWidth);
 REQUIRE(!a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion"));
 REQUIRE(motionPanels.toggle(a));
 auto *again=a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion");
 REQUIRE(again);again->setCurrentTime(165);QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);app.processEvents();
 REQUIRE(motionPanels.toggle(a));REQUIRE(body->isHidden());
 REQUIRE(motionPanels.toggle(a)); // expand interrupted by another collapse
 motionPanels.restoreAll();app.processEvents();
 REQUIRE(body->isVisible()&&a->minimumHeight()==min&&a->maximumHeight()==max);
 animateDocks=false;
 REQUIRE(motionPanels.toggle(a));app.processEvents();
 REQUIRE(motionPanels.collapsed(a));
 REQUIRE(!a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion"));
 motionPanels.restoreAll();app.processEvents();
 REQUIRE(!motionPanels.collapsed(a)&&a->maximumHeight()==max);
 // Output protection suppresses layout animation, not paint-only motion.
 animateDocks=true;layoutSafe=false;
 REQUIRE(motionPanels.motionAllowed());
 REQUIRE(motionPanels.toggle(a)&&motionPanels.collapsed(a));
 REQUIRE(!a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion"));
 REQUIRE(motionPanels.toggle(a)&&!motionPanels.collapsed(a)&&body->isVisible());
 REQUIRE(!a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion"));
 layoutSafe=true;
 // The same native dock may be destroyed by OBS while a motion is
 // running; its tracking must disappear before emergency restore.
 animateDocks=true;
 REQUIRE(motionPanels.canCollapse(a));
 REQUIRE(motionPanels.toggle(a));
 REQUIRE(a->findChild<QVariantAnimation*>("aftermarket-dock-height-motion"));
 delete a;app.processEvents();
 motionPanels.restoreAll();app.processEvents();
 // Preview must be the original OBS widget, including its live child
 // display and Studio Mode additions—not a duplicate renderer.
 QMainWindow previewMain;
 auto *central=new QWidget(&previewMain);central->setObjectName("centralwidget");
 auto *centralLayout=new QVBoxLayout(central);
 auto *canvas=new QWidget(central);canvas->setObjectName("canvasEditor");
 auto *canvasLayout=new QHBoxLayout(canvas);
 auto *previewContainer=new QWidget(canvas);previewContainer->setObjectName("previewContainer");
 auto *preview=new QWidget(previewContainer);preview->setObjectName("preview");
 canvasLayout->addWidget(previewContainer);
 centralLayout->addWidget(canvas);
 auto *context=new QLabel("Source tools",central);context->setObjectName("contextContainer");
 centralLayout->addWidget(context);
 previewMain.setCentralWidget(central);
 auto *otherDock=new QDockWidget("Sources",&previewMain);otherDock->setWidget(new QLabel("Source list"));
 previewMain.addDockWidget(Qt::LeftDockWidgetArea,otherDock);
 previewMain.resize(900,600);previewMain.show();app.processEvents();
 REQUIRE(!panels.previewDocked(&previewMain));
 {
     augment::Panels editingPanels;
     const int stretch=centralLayout->stretch(centralLayout->indexOf(context));
     REQUIRE(editingPanels.setSourceToolbarAbove(&previewMain,true));
     REQUIRE(centralLayout->indexOf(context)<centralLayout->indexOf(canvas));
     REQUIRE(context->parentWidget()==central&&context->isVisible());
     REQUIRE(centralLayout->stretch(centralLayout->indexOf(context))==stretch);
     context->hide();
     REQUIRE(editingPanels.setSourceToolbarAbove(&previewMain,true));
     REQUIRE(context->isHidden());
     REQUIRE(editingPanels.setPreviewDocked(&previewMain,true));
     REQUIRE(centralLayout->indexOf(context)<centralLayout->indexOf(canvas));
     REQUIRE(editingPanels.setPreviewDocked(&previewMain,false));
     REQUIRE(centralLayout->indexOf(context)<centralLayout->indexOf(canvas));
     REQUIRE(context->isHidden());
     REQUIRE(editingPanels.setSourceToolbarAbove(&previewMain,false));
     REQUIRE(centralLayout->indexOf(canvas)==0&&centralLayout->indexOf(context)==1);
     REQUIRE(context->isHidden());
     context->show();
     REQUIRE(editingPanels.setSourceToolbarAbove(&previewMain,true));
 }
 REQUIRE(centralLayout->indexOf(canvas)==0&&centralLayout->indexOf(context)==1);
 auto *panelPage=panels.createPage(&previewMain,&previewMain);
 auto *previewButton=panelPage->findChild<QPushButton*>("augment-preview-toggle");
 auto *showButton=panelPage->findChild<QPushButton*>("augment-preview-show");
 REQUIRE(previewButton&&previewButton->isEnabled()&&previewButton->text()=="Make preview dockable");
 REQUIRE(showButton&&!showButton->isEnabled());
 previewButton->click();app.processEvents();
 REQUIRE(panels.previewDocked(&previewMain));
 REQUIRE(previewButton->text()=="Restore fixed preview");
 REQUIRE(panels.setPreviewDocked(&previewMain,true));app.processEvents();
 QPointer<QDockWidget> dock=panels.previewDock(&previewMain);
 REQUIRE(dock&&dock->isVisible()&&dock->widget()==central);
 REQUIRE(preview->parentWidget()==previewContainer&&canvas->findChild<QWidget*>("preview")==preview);
 REQUIRE(previewMain.centralWidget()==nullptr&&central->findChild<QWidget*>("contextContainer")==context);
 REQUIRE(centralLayout->indexOf(canvas)==1&&centralLayout->indexOf(context)>=0);
 REQUIRE(previewMain.dockWidgetArea(dock)!=Qt::NoDockWidgetArea);
 auto *program=new QWidget(canvas);program->setObjectName("program");canvasLayout->addWidget(program);
 app.processEvents();
 REQUIRE(canvas->findChild<QWidget*>("program")==program);
 REQUIRE(canvasLayout->direction()==QBoxLayout::BottomToTop);
 canvasLayout->removeWidget(program);program->hide();app.processEvents();
 REQUIRE(canvasLayout->direction()==QBoxLayout::LeftToRight);
 canvasLayout->addWidget(program);program->show();app.processEvents();
 REQUIRE(canvasLayout->direction()==QBoxLayout::BottomToTop);
 // If closed, the panel can be shown again without touching native display state.
 dock->close();app.processEvents();
 REQUIRE(panels.previewDocked(&previewMain)&&!dock->isVisible());
 showButton->click();app.processEvents();
 REQUIRE(panels.setPreviewDocked(&previewMain,true));app.processEvents();
 REQUIRE(dock->isVisible());
 const QSize originalDockSize=dock->size();
 dock->setFloating(true);app.processEvents();
 REQUIRE(dock->isFloating());
 REQUIRE(dock->width()<=qMax(originalDockSize.width()+64,app.primaryScreen()->availableGeometry().width()*4/5));
 const auto bounds=app.primaryScreen()->availableGeometry();
 REQUIRE(bounds.intersects(dock->frameGeometry()));
 REQUIRE(panels.setPreviewDocked(&previewMain,false));app.processEvents();
 REQUIRE(!panels.previewDocked(&previewMain));
 REQUIRE(previewMain.centralWidget()==central&&canvas->parentWidget()==central&&centralLayout->indexOf(canvas)==0);
 REQUIRE(canvas->findChild<QWidget*>("preview")==preview);
 REQUIRE(canvas->findChild<QWidget*>("program")==program);
 REQUIRE(canvasLayout->direction()==QBoxLayout::LeftToRight);
 REQUIRE(dock.isNull());
 REQUIRE(previewMain.findChildren<QDockWidget*>("aftermarket-preview-dock").isEmpty());
 REQUIRE(panels.setPreviewDocked(&previewMain,true));
 panels.restorePreview(&previewMain);app.processEvents();
 REQUIRE(!panels.previewDocked(&previewMain));
 // Invalid host: refuse without disturbing native content.
 // Native OBS starts Studio Mode with program widgets already in
 // previewLayout; capture of its current item count must not treat that
 // pre-existing program as the ordinary single-preview baseline.
 QMainWindow studioMain;
 auto *studioCentral=new QWidget(&studioMain);
 auto *studioRoot=new QVBoxLayout(studioCentral);
 auto *studioCanvas=new QWidget(studioCentral);studioCanvas->setObjectName("canvasEditor");
 auto *studioLayout=new QHBoxLayout(studioCanvas);
 auto *studioPreview=new QWidget(studioCanvas);
 studioPreview->setObjectName("preview");
 studioLayout->addWidget(studioPreview);
 studioLayout->addWidget(new QWidget(studioCanvas)); // disabled preview
 studioLayout->addWidget(new QWidget(studioCanvas)); // program options
 studioLayout->addWidget(new QWidget(studioCanvas)); // program video
 studioRoot->addWidget(studioCanvas);
 auto *studioContext=new QLabel("tools",studioCentral);studioContext->setObjectName("contextContainer");
 studioRoot->addWidget(studioContext);
 studioMain.setCentralWidget(studioCentral);studioMain.resize(600,580);studioMain.show();app.processEvents();
 REQUIRE(panels.setPreviewDocked(&studioMain,true));app.processEvents();
 REQUIRE(studioLayout->direction()==QBoxLayout::BottomToTop);
 REQUIRE(panels.setPreviewDocked(&studioMain,false));app.processEvents();
 REQUIRE(studioLayout->direction()==QBoxLayout::LeftToRight);
 REQUIRE(studioMain.centralWidget()==studioCentral);
 REQUIRE(panels.setPreviewDocked(&studioMain,true));app.processEvents();
 studioMain.close();app.processEvents();
 REQUIRE(!panels.previewDocked(&studioMain));
 REQUIRE(studioMain.centralWidget()==studioCentral);
 REQUIRE(studioMain.findChildren<QDockWidget*>("aftermarket-preview-dock").isEmpty());
 // A real OBS-shaped studio layout has two native video surfaces and the
 // actual transition group. No replacement renderer or fake buttons.
 QMainWindow responsive;
 auto *workspace=new QWidget(&responsive);workspace->setObjectName("centralwidget");
 auto *workspaceLayout=new QVBoxLayout(workspace);
 auto *editor=new QWidget(workspace);editor->setObjectName("canvasEditor");
 auto *editorLayout=new QHBoxLayout(editor);
 auto *disabled=new QWidget(editor);disabled->setObjectName("previewDisabledWidget");disabled->hide();
 auto *previewPane=new QWidget(editor);previewPane->setObjectName("previewContainer");
 auto *previewLabel=new QLabel("Preview: Scene",previewPane);previewLabel->setObjectName("previewLabel");
 const QFont originalPreviewLabelFont=previewLabel->font();
 auto *previewDisplay=new QWidget(previewPane);previewDisplay->setObjectName("preview");
 auto *previewPaneLayout=new QVBoxLayout(previewPane);previewPaneLayout->addWidget(previewLabel);previewPaneLayout->addWidget(previewDisplay);
 editorLayout->addWidget(disabled);editorLayout->addWidget(previewPane);
 auto *options=new QWidget(editor);
 auto *optionsLayout=new QVBoxLayout(options);
 optionsLayout->addWidget(new QPushButton("Transition",options));
 optionsLayout->addWidget(new QLabel("Quick Transitions",options));
 int triggerCount=0;
 for(int i=0;i<12;++i){
     auto *native=new QPushButton(QString("Quick transition %1").arg(i),options);
     native->setProperty("id",i+1);
     QObject::connect(native,&QPushButton::clicked,[&]{++triggerCount;});
     optionsLayout->insertWidget(2+i,native);
 }
 auto *nativeFader=new QSlider(Qt::Horizontal,options);
 nativeFader->setProperty("class","slider-tbar");
 nativeFader->setRange(0,1023);nativeFader->setValue(250);
 optionsLayout->addWidget(nativeFader);
 const int originalFaderMinimum=nativeFader->minimumWidth();
 const int originalFaderStretch=optionsLayout->stretch(optionsLayout->indexOf(nativeFader));
 const int originalPreviewIndent=previewLabel->indent();
 auto *programPane=new QWidget(editor);
 auto *programPaneLayout=new QVBoxLayout(programPane);
 auto *programLabel=new QLabel("Program: Scene",programPane);programLabel->setObjectName("programLabel");
 auto *programDisplay=new QWidget(programPane);programDisplay->setObjectName("program");
 programPaneLayout->addWidget(programLabel);programPaneLayout->addWidget(programDisplay);
 editorLayout->addWidget(options);editorLayout->addWidget(programPane);
 workspaceLayout->addWidget(editor);
 auto *contextToolbar=new QWidget(workspace);contextToolbar->setObjectName("contextContainer");
 workspaceLayout->addWidget(contextToolbar);
 responsive.setCentralWidget(workspace);responsive.resize(820,620);responsive.show();app.processEvents();
 REQUIRE(panels.setPreviewDocked(&responsive,true));app.processEvents();
 auto *toolbar=workspace->findChild<QWidget*>("aftermarket-studio-toolbar");
 REQUIRE(toolbar&&toolbar->isVisible());
 auto *autoButton=toolbar->findChild<QToolButton*>("aftermarket-studio-auto");
 auto *bothButton=toolbar->findChild<QToolButton*>("aftermarket-studio-both");
 auto *programButton=toolbar->findChild<QToolButton*>("aftermarket-studio-program");
 auto *previewButtonMode=toolbar->findChild<QToolButton*>("aftermarket-studio-preview");
 REQUIRE(autoButton&&bothButton&&programButton&&previewButtonMode);
 REQUIRE(autoButton->isChecked());
 auto *studioTitle=toolbar->findChild<QLabel*>("aftermarket-studio-title");
 REQUIRE(studioTitle&&studioTitle->font().weight()==QFont::DemiBold);
 REQUIRE(studioTitle->font().family()==responsive.font().family());
 REQUIRE(studioTitle->font().pixelSize()<=responsive.font().pixelSize()+1);
 // Selected state is rendered by a thin theme-derived button, not by
 // Colorway's generic bold checked-state typography.
 REQUIRE(autoButton->property("aftermarket-thin-state").toBool());
 REQUIRE(autoButton->font().weight()<=QFont::Medium);
 REQUIRE(editorLayout->direction()==QBoxLayout::BottomToTop);
 REQUIRE(optionsLayout->direction()==QBoxLayout::LeftToRight);
 QPointer<QScrollArea> strip=editor->findChild<QScrollArea*>("aftermarket-studio-transition-strip");
 REQUIRE(strip&&strip->widget()==options);
 REQUIRE(strip->width()<=panels.previewDock(&responsive)->width());
 REQUIRE(strip->horizontalScrollBar()->maximum()>0);
 auto *left=toolbar->findChild<QToolButton*>("aftermarket-studio-scroll-left");
 auto *right=toolbar->findChild<QToolButton*>("aftermarket-studio-scroll-right");
 REQUIRE(left&&right&&right->isEnabled());
 const int beforeScroll=strip->horizontalScrollBar()->value();
 right->click();app.processEvents();
 REQUIRE(strip->horizontalScrollBar()->value()>beforeScroll);
 auto *native=options->findChildren<QPushButton*>().last();
 native->click();REQUIRE(triggerCount==1);
 const int originalScrollMax=strip->horizontalScrollBar()->maximum();
 auto *newNative=new QPushButton("Extra long native Quick Transition with dynamic options",options);
 newNative->setProperty("id",40);
 optionsLayout->insertWidget(3,newNative);app.processEvents();app.processEvents();
 REQUIRE(strip->horizontalScrollBar()->maximum()>originalScrollMax);
 optionsLayout->removeWidget(newNative);delete newNative;app.processEvents();
 REQUIRE(strip->horizontalScrollBar()->maximum()<=originalScrollMax);
 REQUIRE(previewPane->isVisible()&&programPane->isVisible());
 REQUIRE(editorLayout->stretch(editorLayout->indexOf(programPane)) >
         editorLayout->stretch(editorLayout->indexOf(previewPane)));
 const int bothProgramHeight=programPane->height();
 REQUIRE(previewLabel->font().family()==originalPreviewLabelFont.family());
 REQUIRE(previewLabel->font().weight()==QFont::Medium);
 if(originalPreviewLabelFont.pixelSize()>0)
     REQUIRE(previewLabel->font().pixelSize()==qMax(9,originalPreviewLabelFont.pixelSize()-1));
 else if(originalPreviewLabelFont.pointSizeF()>0)
     REQUIRE(qAbs(previewLabel->font().pointSizeF()-qMax(7.5,originalPreviewLabelFont.pointSizeF()-0.5))<0.01);
 previewButtonMode->click();app.processEvents();
 REQUIRE(previewPane->isVisible()&&!programPane->isVisible());
 programButton->click();app.processEvents();
 REQUIRE(!previewPane->isVisible()&&programPane->isVisible());
 REQUIRE(programPane->height()>bothProgramHeight+20);
 bothButton->click();app.processEvents();
 REQUIRE(previewPane->isVisible()&&programPane->isVisible());
 REQUIRE(panels.setStudioViewMode(&responsive,augment::Panels::StudioViewMode::Auto));app.processEvents();
 REQUIRE(autoButton->isChecked());
 // Wide dock retains the same horizontal strip below both views.
 auto *responsiveDock=panels.previewDock(&responsive);
 responsiveDock->setFloating(true);app.processEvents();app.processEvents();responsiveDock->resize(1050,650);app.processEvents();app.processEvents();
 REQUIRE(editorLayout->direction()==QBoxLayout::LeftToRight);
 REQUIRE(optionsLayout->direction()==QBoxLayout::LeftToRight);
 REQUIRE(strip&&strip->widget()==options);
 REQUIRE(workspaceLayout->indexOf(strip)==workspaceLayout->indexOf(editor)+1);
 REQUIRE(editorLayout->indexOf(strip)<0&&editorLayout->count()==3);
 REQUIRE(previewPane->geometry().right()<programPane->geometry().left());
 REQUIRE(qAbs(previewPane->width()-programPane->width())<=4);
 REQUIRE(strip->mapToGlobal(QPoint()).y()>=editor->mapToGlobal(QPoint(0,editor->height())).y());
 REQUIRE(strip->width()>=editor->width()-4);
 REQUIRE(strip->widgetResizable());
 REQUIRE(nativeFader->parentWidget()==options&&nativeFader->minimumWidth()>=220&&nativeFader->value()==250);
 REQUIRE(optionsLayout->stretch(optionsLayout->indexOf(nativeFader))>originalFaderStretch);
 REQUIRE(previewLabel->findChild<QWidget*>("aftermarket-studio-role-tally")&&programLabel->findChild<QWidget*>("aftermarket-studio-role-tally")&&previewLabel->indent()>=10&&programLabel->indent()>=10);
 auto *faderJump=toolbar->findChild<QToolButton*>("aftermarket-studio-fader");
 REQUIRE(faderJump&&faderJump->isVisible());
 faderJump->click();app.processEvents();
 REQUIRE(strip->viewport()->rect().contains(nativeFader->mapTo(strip->viewport(),nativeFader->rect().center())));
 REQUIRE(nativeFader->value()==250);

 REQUIRE(panels.setStudioViewMode(&responsive,augment::Panels::StudioViewMode::Program));app.processEvents();
 REQUIRE(!previewPane->isVisible()&&programPane->isVisible()&&strip->isVisible());
 auto *pipButton=toolbar->findChild<QToolButton*>("aftermarket-studio-pip");
 REQUIRE(pipButton);
 const auto fullProgram=programPane->geometry();
 pipMotionEnabled=true;
 pipButton->click();
 auto *pipAnimation=panels.findChild<QVariantAnimation*>("aftermarket-studio-pip-motion");
 REQUIRE(pipAnimation&&pipAnimation->state()==QAbstractAnimation::Running);
 REQUIRE(programPane->geometry()==fullProgram);
 pipAnimation->setCurrentTime(110);
 REQUIRE(programPane->width()<fullProgram.width()&&programPane->width()>fullProgram.width()*.30);
 pipAnimation->setCurrentTime(pipAnimation->duration());
 app.processEvents();app.processEvents();
 pipMotionEnabled=false;
 REQUIRE(panels.studioViewMode(&responsive)==augment::Panels::StudioViewMode::PictureInPicture);
 REQUIRE(previewPane->isVisible()&&programPane->isVisible());
 REQUIRE(programPane->parentWidget()==editor&&previewPane->parentWidget()==editor);
 REQUIRE(editorLayout->indexOf(programPane)<0&&editorLayout->indexOf(previewPane)>=0);
 REQUIRE(previewPane->width()>editor->width()*.85&&programPane->width()<previewPane->width()*.5);
 REQUIRE(previewPane->geometry().contains(programPane->geometry()));
 REQUIRE(strip->isVisible()&&nativeFader->value()==250);

 REQUIRE(panels.setStudioViewMode(&responsive,augment::Panels::StudioViewMode::Both));app.processEvents();
 REQUIRE(previewPane->isVisible()&&programPane->isVisible());
 REQUIRE(editorLayout->indexOf(programPane)>=0);
 responsiveDock->resize(430,580);app.processEvents();
 REQUIRE(editorLayout->direction()==QBoxLayout::BottomToTop);
 REQUIRE(optionsLayout->direction()==QBoxLayout::LeftToRight);
 strip=editor->findChild<QScrollArea*>("aftermarket-studio-transition-strip");
 REQUIRE(!strip.isNull()&&strip->widget()==options);
 REQUIRE(editorLayout->indexOf(strip)==2&&workspaceLayout->indexOf(strip)<0);
 REQUIRE(!strip->widgetResizable()&&nativeFader->minimumWidth()==originalFaderMinimum);
 REQUIRE(optionsLayout->stretch(optionsLayout->indexOf(nativeFader))==originalFaderStretch);
 REQUIRE(previewLabel->indent()==originalPreviewIndent&&!previewLabel->findChild<QWidget*>("aftermarket-studio-role-tally")&&!programLabel->findChild<QWidget*>("aftermarket-studio-role-tally"));
 REQUIRE(!faderJump->isVisible());

 REQUIRE(panels.setPreviewDocked(&responsive,false));app.processEvents();
 REQUIRE(responsive.centralWidget()==workspace);
 REQUIRE(workspace->findChild<QWidget*>("aftermarket-studio-toolbar")==nullptr);
 REQUIRE(previewPane->isVisible()&&programPane->isVisible());
 REQUIRE(editorLayout->direction()==QBoxLayout::LeftToRight);
 REQUIRE(optionsLayout->direction()==QBoxLayout::TopToBottom);
 REQUIRE(nativeFader->parentWidget()==options&&nativeFader->value()==250&&nativeFader->minimumWidth()==originalFaderMinimum);
 REQUIRE(previewLabel->indent()==originalPreviewIndent&&!previewLabel->findChild<QWidget*>("aftermarket-studio-role-tally"));

 REQUIRE(previewLabel->font().pixelSize()!=12);
 REQUIRE(contextToolbar->parentWidget()==workspace);
 // OBS deletes programOptions and programWidget on Studio Mode exit.
 // The temporary scroll container must disappear before a new studio set.
 REQUIRE(panels.setPreviewDocked(&responsive,true));app.processEvents();
 auto *exitDock=panels.previewDock(&responsive);
 exitDock->setFloating(true);exitDock->resize(1050,650);app.processEvents();
 QPointer<QScrollArea> oldStrip=workspace->findChild<QScrollArea*>("aftermarket-studio-transition-strip");
 REQUIRE(workspaceLayout->indexOf(oldStrip)>=0);
 REQUIRE(oldStrip);
 REQUIRE(panels.setStudioViewMode(&responsive,augment::Panels::StudioViewMode::PictureInPicture));app.processEvents();
 REQUIRE(editorLayout->indexOf(programPane)<0);
 delete options;
 delete programPane;
 app.processEvents();
 REQUIRE(oldStrip.isNull());
 REQUIRE(editorLayout->count()==2);
 auto *nextOptions=new QWidget(editor);
 auto *nextOptionsLayout=new QVBoxLayout(nextOptions);
 nextOptionsLayout->addWidget(new QPushButton("Next session transition",nextOptions));
 auto *nextProgram=new QWidget(editor);
 auto *nextProgramLayout=new QVBoxLayout(nextProgram);
 nextProgramLayout->addWidget(new QLabel("Program scene",nextProgram));
 editorLayout->addWidget(nextOptions);editorLayout->addWidget(nextProgram);
 app.processEvents();
 auto *newStrip=workspace->findChild<QScrollArea*>("aftermarket-studio-transition-strip");
 REQUIRE(newStrip&&newStrip->widget()==nextOptions);
 REQUIRE(panels.setPreviewDocked(&responsive,false));app.processEvents();
 REQUIRE(editorLayout->indexOf(nextOptions)>=0);
 REQUIRE(editorLayout->indexOf(nextProgram)>=0);
 REQUIRE(nextOptionsLayout->direction()==QBoxLayout::TopToBottom);
 QMainWindow invalid;invalid.setCentralWidget(new QLabel("nothing"));
 REQUIRE(!panels.setPreviewDocked(&invalid,true));
 std::cout<<"dock height, native content identity, restore, header gesture, tab guard and preview docking passed\n";
}
