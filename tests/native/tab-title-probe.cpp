#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QTabBar>
#include <QToolButton>
#include <QMenu>
#include <QContextMenuEvent>
#include <QTimer>
#include <QTest>
#include <QLabel>
#include <QCursor>
OBS_DECLARE_MODULE()
static QMainWindow *mainWindow;
static QDockWidget *a,*b;
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"TABCHECK %s=%d",key,ok);}
static QTabBar *bar(){
 for(auto *t:mainWindow->findChildren<QTabBar*>(QString(),Qt::FindDirectChildrenOnly))
  if(t->count()==2&&t->isVisible()&&(t->tabText(0).trimmed()=="Tab fixture A"||t->tabText(1).trimmed()=="Tab fixture A"))return t;
 return nullptr;
}
static int idx(QTabBar *t,QDockWidget *d){for(int i=0;i<t->count();++i)if(t->tabData(i).toULongLong()==quintptr(d))return i;return -1;}
static bool collapsed(QDockWidget*d){return d&&d->titleBarWidget()&&d->titleBarWidget()->height()==0;}
static void finish(){mainWindow->close();}
static void verifyBuiltins(){
 auto *scenes=mainWindow->findChild<QDockWidget*>("scenesDock");
 auto *sources=mainWindow->findChild<QDockWidget*>("sourcesDock");
 if(!scenes||!sources){check("builtin_fixture",false);finish();return;}
 mainWindow->tabifyDockWidget(scenes,sources);sources->raise();QTest::qWait(400);
 QTabBar *tabs=nullptr;
 for(auto *t:mainWindow->findChildren<QTabBar*>(QString(),Qt::FindDirectChildrenOnly))
    if(t->isVisible()&&idx(t,scenes)>=0&&idx(t,sources)>=0){tabs=t;break;}
 check("builtin_glyphs",tabs&&!tabs->tabIcon(idx(tabs,scenes)).isNull()&&!tabs->tabIcon(idx(tabs,sources)).isNull()&&tabs->tabIcon(idx(tabs,scenes)).pixmap(14,14).toImage()!=tabs->tabIcon(idx(tabs,sources)).pixmap(14,14).toImage());
 check("builtin_title_tabs",tabs&&collapsed(scenes)&&collapsed(sources)&&sources->widget()->geometry().top()==0);
 if(tabs){
    const auto pos=tabs->tabRect(idx(tabs,sources)).center();
    QContextMenuEvent context(QContextMenuEvent::Mouse,pos,tabs->mapToGlobal(pos));QApplication::sendEvent(tabs,&context);QTest::qWait(150);
    auto *menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
    auto *close=menu?menu->findChild<QAction*>("aftermarket-dock-close-action"):nullptr;
    check("builtin_close_policy",close&&close->isEnabled()==bool(sources->features()&QDockWidget::DockWidgetClosable));
    if(menu)menu->hide();
    tabs->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/builtin-tabs.png");
 }else check("builtin_close_policy",false);
 finish();
}
static void verify(){
 auto*t=bar();check("native_tabs",t&&t->isMovable()&&idx(t,a)>=0&&idx(t,b)>=0);
 if(!t){finish();return;}
 check("single_title_row",collapsed(a)&&collapsed(b)&&b->widget()->geometry().top()==0);
 check("top_strip",mainWindow->tabPosition(Qt::RightDockWidgetArea)==QTabWidget::North&&t->mapToGlobal(t->rect().bottomLeft()).y()<b->widget()->mapToGlobal(QPoint()).y());
 check("full_native_names",t->tabText(idx(t,a))=="Tab fixture A"&&t->tabText(idx(t,b))=="Tab fixture B");
 check("inactive_compact",t->tabRect(idx(t,a)).width()<t->tabRect(idx(t,b)).width()&&
     t->tabToolTip(idx(t,a))=="Tab fixture A"&&a->windowTitle()=="Tab fixture A");
 const auto widthBefore=t->tabRect(idx(t,a)).width();
 a->setWindowTitle("A substantially longer fixture title");QTest::qWait(160);
 check("inactive_rename_width",t->tabRect(idx(t,a)).width()==widthBefore&&t->tabToolTip(idx(t,a))=="A substantially longer fixture title");
 a->setWindowTitle("Tab fixture A");QTest::qWait(160);
 const bool fill=qEnvironmentVariable("TAB_TITLE_FILL")=="true";
 auto *layer=t->findChild<QWidget*>("aftermarket-title-gradient");
 blog(LOG_INFO,"TABDETAIL font tab=%f dock=%f pixel=%d/%d weight=%d layer=%d",t->font().pointSizeF(),b->font().pointSizeF(),t->font().pixelSize(),b->font().pixelSize(),int(t->font().weight()),bool(layer));
 check("native_tab_glyphs",!t->tabIcon(idx(t,a)).isNull()&&!t->tabIcon(idx(t,b)).isNull()&&t->iconSize()==QSize(14,14));
 if(qEnvironmentVariableIntValue("TAB_INK_TEST")==1){
    bool matches=true;
    for(auto*d:{a,b}){
      t->setCurrentIndex(idx(t,d));QCursor::setPos(d->widget()->mapToGlobal(d->widget()->rect().center()));QTest::qWait(350);
      const auto active=t->currentIndex();
      auto icon=t->tabIcon(active).pixmap(14,14).toImage();
      QColor ink;int maxAlpha=0;
      for(int y=0;y<icon.height();++y)for(int x=0;x<icon.width();++x){
        const auto c=icon.pixelColor(x,y);if(c.alpha()>maxAlpha){maxAlpha=c.alpha();ink=c;}
      }
      auto actual=t->grab(t->tabRect(active)).toImage();
      int glyph=0,label=0;
      for(int y=2;y<actual.height()-2;++y)for(int x=2;x<actual.width()-24;++x){
        const auto c=actual.pixelColor(x,y);
        if(qAbs(c.red()-ink.red())<=3&&qAbs(c.green()-ink.green())<=3&&qAbs(c.blue()-ink.blue())<=3){
          if(x<24)++glyph;else ++label;
        }
      }
      blog(LOG_INFO,"TABDETAIL ink=%s glyph=%d label=%d",qPrintable(ink.name()),glyph,label);
      matches&=maxAlpha>220&&glyph>2&&label>2;
    }
    b->raise();QTest::qWait(200);
    check("selected_icon_matches_rendered_text",matches);
    if(!qEnvironmentVariable("TAB_PRESSED_INK").isEmpty()){
      const QColor expected(qEnvironmentVariable("TAB_PRESSED_INK"));
      const int active=t->currentIndex();
      const auto before=t->tabIcon(active).pixmap(14,14).toImage();
      const auto hit=t->tabRect(active).center();
      QCursor::setPos(t->mapToGlobal(hit));QTest::qWait(80);
      QTest::mousePress(t,Qt::LeftButton,Qt::NoModifier,hit);QTest::qWait(150);
      const auto pressed=t->tabIcon(active).pixmap(14,14).toImage();
      const auto actual=t->grab(t->tabRect(active)).toImage();
      int inkPixels=0,glyph=0,label=0;
      auto near=[&](QColor c,int tolerance){return qAbs(c.red()-expected.red())<=tolerance&&qAbs(c.green()-expected.green())<=tolerance&&qAbs(c.blue()-expected.blue())<=tolerance;};
      for(int y=0;y<pressed.height();++y)for(int x=0;x<pressed.width();++x){
        const auto c=pressed.pixelColor(x,y);if(c.alpha()>220&&near(c,3))++inkPixels;
      }
      for(int y=2;y<actual.height()-2;++y)for(int x=2;x<actual.width()-24;++x){
        if(x<24&&near(actual.pixelColor(x,y),3))++glyph;
        else if(x>=24&&near(actual.pixelColor(x,y),12))++label;
      }
      actual.save(qEnvironmentVariable("PRESET_ROOT")+"/tab-pressed.png");
      QTest::mouseRelease(t,Qt::LeftButton,Qt::NoModifier,hit);
      QCursor::setPos(b->widget()->mapToGlobal(b->widget()->rect().center()));QTest::qWait(200);
      const bool restored=t->tabIcon(active).pixmap(14,14).toImage()==before;
      blog(LOG_INFO,"TABDETAIL pressed=%s icon=%d glyph=%d label=%d restored=%d",qPrintable(expected.name()),inkPixels,glyph,label,restored);
      check("pressed_icon_matches_rendered_text",expected.isValid()&&inkPixels>2&&glyph>2&&label>2&&pressed!=before&&restored);
    }
 }

 check("matching_title_font",t->font().pixelSize()==b->font().pixelSize()&&qAbs(t->font().pointSizeF()-b->font().pointSizeF())<.1&&t->font().bold());
 check("gradient_title_layer",fill?(layer&&layer->isVisible()&&layer->testAttribute(Qt::WA_TransparentForMouseEvents)&&layer->geometry()==t->rect()):!layer);
 bool animated=false;
 if(layer){const auto initial=layer->grab().toImage();for(int i=0;i<4&&!animated;++i){QTest::qWait(100);animated=initial!=layer->grab().toImage();}}
 check("gradient_motion",fill?animated:!layer);
 auto *moreB=qobject_cast<QToolButton*>(t->tabButton(idx(t,b),QTabBar::RightSide));
 check("tab_overflow_slots",!t->tabButton(idx(t,a),QTabBar::RightSide)&&moreB&&moreB->objectName()=="aftermarket-tab-more");
 bool reveal=false,conceal=false,correct=false,stable=false,inactiveClean=false;
 if(moreB){
    const auto rA=t->tabRect(idx(t,a)),rB=t->tabRect(idx(t,b));
    QCursor::setPos(b->widget()->mapToGlobal(b->widget()->rect().center()));QTest::qWait(120);
    const auto restingB=moreB->grab().toImage();
    QCursor::setPos(t->mapToGlobal(rA.center()));QTest::qWait(180);
    inactiveClean=!t->tabButton(idx(t,a),QTabBar::RightSide)&&moreB->grab().toImage()==restingB&&rA.width()<=32;
    QCursor::setPos(t->mapToGlobal(rB.center()));QTest::qWait(180);
    reveal=moreB->grab().toImage()!=restingB;
    stable=t->tabRect(idx(t,a))==rA&&t->tabRect(idx(t,b))==rB;
    t->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/tab-hover-overflow.png");
    const int selected=t->currentIndex();
    QCursor::setPos(moreB->mapToGlobal(moreB->rect().center()));QTest::qWait(100);
    QTimer::singleShot(100,t,[&]{
        auto *popup=qobject_cast<QMenu*>(QApplication::activePopupWidget());
        auto *owned=b->findChild<QToolButton*>("aftermarket-dock-more",Qt::FindDirectChildrenOnly);
        correct=popup&&owned&&popup==owned->menu()&&popup->findChild<QAction*>("aftermarket-dock-popout-action");
        if(popup)popup->hide();
    });
    QTest::mouseClick(moreB,Qt::LeftButton);QTest::qWait(100);
    correct=correct&&t->currentIndex()==selected;
    QCursor::setPos(b->widget()->mapToGlobal(b->widget()->rect().center()));QTest::qWait(180);
    conceal=moreB->grab().toImage()==restingB;
 }
 check("tab_hover_reveal",reveal);
 check("tab_hover_conceal",conceal);
 check("tab_geometry_stable",stable);
 check("tab_active_menu",correct);
 check("tab_inactive_clean",inactiveClean);



 mainWindow->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/title-tabs.png");
 QTest::mouseClick(t,Qt::LeftButton,Qt::NoModifier,t->tabRect(idx(t,a)).center());QTest::qWait(150);
 check("switch_tab",t->currentIndex()==idx(t,a)&&a->widget()->geometry().top()==0);
 auto *switchedA=t->tabButton(idx(t,a),QTabBar::RightSide),*switchedB=t->tabButton(idx(t,b),QTabBar::RightSide);
 check("tab_active_hit_target",switchedA&&!switchedB&&!switchedA->testAttribute(Qt::WA_TransparentForMouseEvents));

 check("active_title_expands",t->tabRect(idx(t,a)).width()>t->tabRect(idx(t,b)).width());
 t->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/active-tab-switched.png");
 t->moveTab(idx(t,a),1-idx(t,a));QTest::qWait(150);
 check("reorder_native",t->currentIndex()==idx(t,a)&&mainWindow->tabifiedDockWidgets(a).contains(b));
 check("reordered_active_expanded",t->tabRect(idx(t,a)).width()>t->tabRect(idx(t,b)).width());
 auto *reordered=qobject_cast<QToolButton*>(t->tabButton(idx(t,a),QTabBar::RightSide));
 auto *original=a->findChild<QToolButton*>("aftermarket-dock-more",Qt::FindDirectChildrenOnly);
 check("overflow_follows_dock",reordered&&original&&reordered->menu()==original->menu());
 const auto pos=t->tabRect(idx(t,a)).center();
 QContextMenuEvent context(QContextMenuEvent::Mouse,pos,t->mapToGlobal(pos));QApplication::sendEvent(t,&context);QTest::qWait(150);
 auto*menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());auto*toggle=menu?menu->findChild<QAction*>("aftermarket-tabs-in-titlebar"):nullptr;
 auto*popout=menu?menu->findChild<QAction*>("aftermarket-dock-popout-action"):nullptr;
 check("native_tab_options",toggle&&toggle->isChecked()&&popout&&popout->isEnabled());
 if(menu)menu->hide();
 b->setFloating(true);QTest::qWait(300);
 check("restored_on_float",b->isFloating()&&!b->titleBarWidget()&&!a->titleBarWidget());
 bool noTabOverflow=true;
 for(auto *tab:mainWindow->findChildren<QTabBar*>(QString(),Qt::FindDirectChildrenOnly))
  if(idx(tab,a)>=0&&idx(tab,b)<0){auto *button=tab->tabButton(idx(tab,a),QTabBar::RightSide);noTabOverflow&=!button||button->objectName()!="aftermarket-tab-more";}
 check("overflow_restored_after_float",noTabOverflow);
 bool noTabLayer=true;
 for(auto *tab:mainWindow->findChildren<QTabBar*>(QString(),Qt::FindDirectChildrenOnly))
  if(idx(tab,a)>=0&&idx(tab,b)<0)noTabLayer&=!tab->findChild<QWidget*>("aftermarket-title-gradient");
 check("gradient_restored_after_float",noTabLayer&&!a->property("aftermarket-title-tabs").toBool());
 b->setFloating(false);mainWindow->tabifyDockWidget(a,b);b->raise();QTest::qWait(400);
 check("retabify",collapsed(a)&&collapsed(b)&&bar());
 auto *restoredBar=bar();auto *restoredLayer=restoredBar?restoredBar->findChild<QWidget*>("aftermarket-title-gradient"):nullptr;
 check("retabify_gradient",fill?(restoredLayer&&restoredLayer->isVisible()):!restoredLayer);
 verifyBuiltins();
}
static void start(){
 mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 a=new QDockWidget("Tab fixture A",mainWindow);b=new QDockWidget("Tab fixture B",mainWindow);
 a->setObjectName("am-tab-probe-a");b->setObjectName("am-tab-probe-b");
 a->setWidget(new QLabel("Native dock content A"));b->setWidget(new QLabel("Native dock content B"));
 a->setMinimumWidth(260);b->setMinimumWidth(260);
 mainWindow->addDockWidget(Qt::RightDockWidgetArea,a);mainWindow->addDockWidget(Qt::RightDockWidgetArea,b);
 mainWindow->tabifyDockWidget(a,b);mainWindow->resize(1200,800);a->show();b->show();b->raise();
 QTimer::singleShot(800,qApp,verify);
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1000,qApp,start);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
