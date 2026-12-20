#include "dock-title-icons.h"
#include "dock-faces.h"
#include "panels.h"
#include "dock-header-button.h"
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QLabel>
#include <QToolButton>
#include <QMenu>
#include <QSettings>
#include <QTemporaryDir>
#include "plugin-theme-fixture.h"
#include "plugin-theme-icons.h"
#include <QStyleOptionDockWidget>
#include <QStyle>
#include <QFontMetrics>
#include <QEventLoop>
#include <QTimer>
#include <QMouseEvent>
#include <QHoverEvent>
#include <QPointer>
#include <QImage>
#include <QTabBar>
#include <QContextMenuEvent>
#include <iostream>
#define REQUIRE(x) do {if(!(x)){std::cerr<<"FAILED "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)

class QuickAccessDock : public QWidget {
 Q_OBJECT
 public: using QWidget::QWidget;
};

int main(int argc,char **argv){
 QApplication app(argc,argv);app.setStyle("Fusion");
 using Kind=augment::DockTitleIcons::Kind;
 REQUIRE(augment::DockTitleIcons::classify("scenesDock","Escenas")==Kind::Scenes);
 REQUIRE(augment::DockTitleIcons::classify("sourcesDock","Sources")==Kind::Sources);
 REQUIRE(augment::DockTitleIcons::classify("mixerDock","Audio Mixer")==Kind::Audio);
 REQUIRE(augment::DockTitleIcons::classify("transitionsDock","Scene Transitions")==Kind::Transitions);
 REQUIRE(augment::DockTitleIcons::classify("controlsDock","Controls")==Kind::Controls);
 REQUIRE(augment::DockTitleIcons::classify("aftermarket-preview-dock","Preview")==Kind::Preview);
 REQUIRE(augment::DockTitleIcons::classify("thirdPartyDock","Twitch Chat")==Kind::Chat);
 REQUIRE(augment::DockTitleIcons::classify("thirdPartyDock","Browser Widgets")==Kind::Browser);
 REQUIRE(augment::DockTitleIcons::classify("notRecognized","Custom Suite")==Kind::Generic);
 REQUIRE(augment::DockTitleIcons::classify("Camera A","Camera A","SourceDock")==Kind::Sources);
 REQUIRE(augment::DockTitleIcons::classify("Audio Camera","Audio Camera","SourceDock")==Kind::Sources);
 REQUIRE(augment::DockTitleIcons::classify("Camera A","Camera A","QSplitter")==Kind::Generic);

 // Native dock title bars can leave a sliver of space beside long labels.
 // Use a smaller glyph only when it fits; never collide with Qt controls.
 REQUIRE(augment::DockTitleIcons::glyphSizeForRoom(21)==14);
 REQUIRE(augment::DockTitleIcons::glyphSizeForRoom(14)==10);
 REQUIRE(augment::DockTitleIcons::glyphSizeForRoom(10)==0);
 REQUIRE(augment::DockTitleIcons::titleTextInset()==20);
 augment::DockHeaderButton compact(augment::DockHeaderGlyph::More);
 compact.fitTitleHeight(16);
 REQUIRE(compact.height()==16&&compact.width()==20);
 compact.fitTitleHeight(24);
 REQUIRE(compact.height()==18&&compact.width()==20);

 QMainWindow main;main.setCentralWidget(new QLabel("Preview",&main));
 struct Dock {QDockWidget *dock;QString title;QWidget *nativeTitle;};
 QList<Dock> docks;
 const struct {const char *id;const char *title; Qt::DockWidgetArea area;} specs[]={
    {"scenesDock","Scenes",Qt::LeftDockWidgetArea},
    {"sourcesDock","Sources",Qt::LeftDockWidgetArea},
    {"mixerDock","Audio Mixer",Qt::RightDockWidgetArea},
    {"transitionsDock","Scene Transitions",Qt::RightDockWidgetArea},
    {"controlsDock","Controls",Qt::RightDockWidgetArea},
 };
 for(const auto &spec:specs){
    auto *dock=new QDockWidget(spec.title,&main);
    dock->setObjectName(spec.id);
    dock->setMinimumWidth(230);
    dock->setWidget(new QLabel(spec.title,dock));
    main.addDockWidget(spec.area,dock);
    docks.append({dock,spec.title,dock->titleBarWidget()});
 }
 // OBS deliberately removes DockWidgetClosable from its built-in
 // docks; the overflow must honor this rather than granting close access.
 docks[0].dock->setFeatures(QDockWidget::DockWidgetMovable |
                            QDockWidget::DockWidgetFloatable);
 main.resize(1350,720);main.show();app.processEvents();
 QTemporaryDir tmp;
 REQUIRE(tmp.isValid());
 REQUIRE(writePluginThemeFixture(tmp.path()));
 {
   const augment::PluginThemeIcons registry;
   // Test actual SVG alpha, fractional display scaling, distinct colors
   // with the same brightness polarity, and bounded invalid sizes.
   const auto maskPath=tmp.filePath("alpha.svg");
   QFile mask(maskPath);REQUIRE(mask.open(QIODevice::WriteOnly));
   mask.write(R"(<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 16 16"><rect x="2" y="2" width="6" height="12" fill="#e0def4"/><rect x="8" y="2" width="6" height="12" fill="#e0def4" fill-opacity="0.5"/></svg>)");mask.close();
   const augment::PluginThemeIcons::Glyph alpha{maskPath,maskPath};
   auto first=alpha.tinted(QColor("#ebdbb2"),QSize(16,16),1.5);
   auto second=alpha.tinted(QColor("#d8dee9"),QSize(16,16),1.5);
   REQUIRE(first.size()==QSize(24,24)&&first.devicePixelRatio()==1.5);
   REQUIRE(first.toImage().pixelColor(6,12)==QColor("#ebdbb2"));
   REQUIRE(second.toImage().pixelColor(6,12)==QColor("#d8dee9"));
   REQUIRE(first.toImage().pixelColor(0,0).alpha()==0);
   REQUIRE(qAbs(first.toImage().pixelColor(18,12).alpha()-128)<=1);
   REQUIRE(first.toImage().pixelColor(18,12).alpha()==second.toImage().pixelColor(18,12).alpha());
   REQUIRE(alpha.tinted(QColor("#ebdbb2"),QSize(16,16),1.5).cacheKey()==first.cacheKey());
   REQUIRE(alpha.tinted(Qt::white,QSize(1000,1000)).isNull());
   REQUIRE(registry.dock("Camera A","SourceDock").valid());
   REQUIRE(registry.dock("Camera B","SourceDock").valid());
   REQUIRE(!registry.dock("Camera A","QSplitter").valid());
   REQUIRE(registry.dock("AudioMonitorDock","SourceDock").light.endsWith("/source-dock.svg"));
   REQUIRE(registry.dock("AudioMonitorDock","QSplitter").light.endsWith("/audio-monitor.svg"));
 }
 const QString settingsPath=tmp.filePath("dock-titles.ini");
 {
   augment::Panels panels;
   augment::DockTitleIcons icons(&main,&panels,settingsPath);
   icons.refresh();app.processEvents();
   REQUIRE(icons.decoratedCount()==5);
   QList<QImage> pictures;
   for(const auto &entry:docks){
      auto *dock=entry.dock;
      auto *glyph=icons.glyph(dock);
      REQUIRE(glyph&&glyph->parentWidget()==dock);
      REQUIRE(glyph->objectName()=="aftermarket-dock-title-icon");
      REQUIRE(glyph->testAttribute(Qt::WA_TransparentForMouseEvents));
      REQUIRE(glyph->isVisible());
      REQUIRE(glyph->width()>=12&&glyph->height()>=12);
      REQUIRE(icons.originalTitle(dock)==entry.title);
      REQUIRE(dock->windowTitle().trimmed()==entry.title);
      REQUIRE(dock->toggleViewAction()->text()==entry.title);
      REQUIRE(dock->titleBarWidget()==entry.nativeTitle);
      auto *more=icons.moreButton(dock);
      REQUIRE(more&&more->parentWidget()==dock);
      REQUIRE(more->objectName()=="aftermarket-dock-more");
      REQUIRE(more->isVisible());
      REQUIRE(more->geometry().bottom()<dock->widget()->geometry().top());
      REQUIRE(more->menu()!=nullptr);
      // Docked native float/close chrome must be moved into the working
      // three-dot overflow, not left as a second set of header buttons.
      REQUIRE(!(dock->features() & QDockWidget::DockWidgetFloatable));
      REQUIRE(!(dock->features() & QDockWidget::DockWidgetClosable));
      REQUIRE(dock->features() & QDockWidget::DockWidgetMovable);
      more->menu()->popup(more->mapToGlobal(QPoint(0,more->height())));
      app.processEvents();
      REQUIRE(!more->menu()->actions().isEmpty());
      auto *first=more->menu()->actions().first();
      REQUIRE(first->text()=="Collapse");
      REQUIRE(first->isEnabled()==panels.canCollapse(dock));
      REQUIRE(more->menu()->actions().size()==7);
      REQUIRE(more->menu()->actions()[2]->text()=="Pop out");
      REQUIRE(more->menu()->findChild<QAction*>("aftermarket-dock-dimensions-action"));
      REQUIRE(more->menu()->findChild<QAction*>("aftermarket-dock-unlock-dimensions"));
      REQUIRE(more->menu()->actions()[3]->isEnabled()==(dock!=docks[0].dock));
      more->menu()->hide();app.processEvents();
      REQUIRE(glyph->geometry().bottom()<dock->widget()->geometry().top());
      QStyleOptionDockWidget option;option.initFrom(dock);
      option.title=dock->windowTitle();
      option.closable=dock->features()&QDockWidget::DockWidgetClosable;
      option.floatable=dock->features()&QDockWidget::DockWidgetFloatable;
      option.movable=dock->features()&QDockWidget::DockWidgetMovable;
      auto region=dock->style()->subElementRect(QStyle::SE_DockWidgetTitleBarText,&option,dock);
      const int start=region.left();
      const int nativeTextWidth=QFontMetrics(dock->font()).horizontalAdvance(dock->windowTitle());
      // Icon is BEFORE (left of) native text; reserve actual painted space.
      REQUIRE(glyph->x()>=start);
      REQUIRE(glyph->geometry().right()<=start+augment::DockTitleIcons::titleTextInset()-2);
      REQUIRE(glyph->geometry().right()<start+nativeTextWidth);
      REQUIRE(icons.titleIndented(dock));
      REQUIRE(dock->toggleViewAction()->text()==entry.title);
      pictures.append(glyph->grab().toImage());
   }
   // Paint-only reveal retains the native header layout and click target.
   {
      auto *dock=docks[0].dock;
      auto *other=docks[1].dock;
      auto *button=icons.moreButton(dock);
      const auto title=dock->windowTitle();
      const auto geometry=button->geometry();
      auto hover=[&](QDockWidget *d,QPointF pos){
         QHoverEvent e(QEvent::HoverMove,pos,d->mapToGlobal(pos.toPoint()),QPointF(-1,-1));
         QApplication::sendEvent(d,&e);app.processEvents();
      };
      button->clearFocus();
      hover(dock,QPointF(10,dock->widget()->geometry().top()+10));
      const auto idle=dock->grab(button->geometry()).toImage();
      hover(dock,QPointF(20,6));
      const auto shown=dock->grab(button->geometry()).toImage();
      REQUIRE(idle!=shown);
      REQUIRE(other->windowTitle().trimmed()==docks[1].title);
      REQUIRE(button->geometry()==geometry&&dock->windowTitle()==title&&button->isVisible());
      hover(dock,QPointF(10,dock->widget()->geometry().top()+10));
      REQUIRE(dock->grab(button->geometry()).toImage()==idle);
      button->menu()->popup(button->mapToGlobal(QPoint(0,button->height())));app.processEvents();
      REQUIRE(dock->grab(button->geometry()).toImage()!=idle);
      button->menu()->hide();app.processEvents();
      hover(dock,QPointF(10,dock->widget()->geometry().top()+10));
      button->setFocus(Qt::TabFocusReason);app.processEvents();
      REQUIRE(dock->grab(button->geometry()).toImage()!=idle);
      button->clearFocus();app.processEvents();
      hover(dock,QPointF(10,dock->widget()->geometry().top()+10));
      REQUIRE(dock->grab(button->geometry()).toImage()==idle);
      REQUIRE(!icons.hoverRevealOverflow());
      const auto resting=dock->grab(button->geometry()).toImage();
      REQUIRE(resting==idle&&resting!=shown&&button->geometry()==geometry);
      REQUIRE(icons.setHoverRevealOverflow(true));
      app.processEvents();
      REQUIRE(QSettings(settingsPath,QSettings::IniFormat).value("title/hoverRevealOverflow").toBool()==true);
      hover(dock,QPointF(10,dock->widget()->geometry().top()+10));
      const auto withheld=dock->grab(button->geometry()).toImage();
      REQUIRE(withheld!=resting&&withheld!=shown);
      hover(dock,QPointF(20,6));
      REQUIRE(dock->grab(button->geometry()).toImage()!=withheld);
      REQUIRE(icons.setHoverRevealOverflow(false));
      app.processEvents();
      hover(dock,QPointF(10,dock->widget()->geometry().top()+10));
      REQUIRE(dock->grab(button->geometry()).toImage()==resting);
   }
   // Real menu action uses the existing Panels implementation, not a fake state.
   auto *scenes=docks[0].dock;
   auto *sceneMore=icons.moreButton(scenes);
   main.splitDockWidget(scenes,docks[1].dock,Qt::Vertical);app.processEvents();
   icons.refresh();app.processEvents();
   REQUIRE(panels.canCollapse(scenes));
   sceneMore->menu()->popup(sceneMore->mapToGlobal(QPoint(0,sceneMore->height())));app.processEvents();
   sceneMore->menu()->actions().first()->trigger();app.processEvents();
   REQUIRE(panels.collapsed(scenes)&&scenes->widget()->isHidden());
   sceneMore->menu()->hide();app.processEvents();
   sceneMore->menu()->popup(sceneMore->mapToGlobal(QPoint(0,sceneMore->height())));app.processEvents();
   REQUIRE(sceneMore->menu()->actions().first()->text()=="Expand");
   sceneMore->menu()->actions().first()->trigger();app.processEvents();
   REQUIRE(!panels.collapsed(scenes)&&scenes->widget()->isVisible());
   sceneMore->menu()->hide();app.processEvents();
   REQUIRE(pictures[0]!=pictures[1]);
   REQUIRE(pictures[1]!=pictures[2]);
   for(const auto &entry:docks){
      const auto shown=entry.dock->windowTitle();
      for(int i=0;i<8;++i){icons.refresh();app.processEvents();}
      REQUIRE(entry.dock->windowTitle()==shown); // never accumulate padding
      REQUIRE(entry.dock->toggleViewAction()->text()==entry.title);
   }
   // Existing controls must reserve room for the icon rather than covering it.
   auto *mixer=docks[2].dock;
   augment::DockFaces faces;
   REQUIRE(faces.attach(mixer,new QLabel("AudioHub")));
   icons.refresh();app.processEvents();
   auto *toggle=mixer->findChild<QToolButton*>("aftermarket-audiobus-toggle");
   auto *glyph=icons.glyph(mixer);
   REQUIRE(toggle&&glyph&&toggle->isVisible());
   REQUIRE(toggle->mapTo(mixer,QPoint(0,0)).y()>=mixer->widget()->geometry().top());
   REQUIRE(!mixer->findChild<QToolButton*>("aftermarket-face-flip"));
   auto *mixerMore=icons.moreButton(mixer);
   REQUIRE(mixerMore&&mixerMore->isVisible());
   auto *specialized=new augment::DockHeaderButton(augment::DockHeaderGlyph::More,mixer);
   specialized->setObjectName("aftermarket-mixer-more");
   specialized->move(mixerMore->pos());specialized->show();
   icons.refresh();app.processEvents();
   REQUIRE(!mixerMore->isVisible()); // only one ellipsis in the native mixer
   specialized->hide();icons.refresh();app.processEvents();
   REQUIRE(mixerMore->isVisible());
   delete specialized;
   // Theme-derived glyph color, not a hardcoded SVG stroke.
   auto before=glyph->grab().toImage();
   auto palette=glyph->palette();
   palette.setColor(QPalette::WindowText,QColor(211,101,25));
   palette.setColor(QPalette::Text,QColor(211,101,25));
   glyph->setPalette(palette);
   app.processEvents();
   REQUIRE(before!=glyph->grab().toImage());
   // Child added AFTER start is picked up without asking the user to restart.
   auto *custom=new QDockWidget("Unknown Plugin",&main);
   custom->setObjectName("newPluginDock");
   custom->setMinimumWidth(210);
   custom->setWidget(new QLabel("Third-party widget",custom));
   main.addDockWidget(Qt::BottomDockWidgetArea,custom);
   // Watch the dock tree: newly added plugin docks are discovered automatically.
   app.processEvents();
   REQUIRE(icons.glyph(custom));
   icons.refresh();app.processEvents(); // after Qt has assigned native dock geometry
   REQUIRE(icons.moreButton(custom)&&icons.moreButton(custom)->isVisible());
   REQUIRE(!(custom->features() & QDockWidget::DockWidgetFloatable));
   REQUIRE(!(custom->features() & QDockWidget::DockWidgetClosable));
   REQUIRE(icons.decoratedCount()==6);
   const auto genericGlyph=icons.glyph(custom)->grab().toImage();
   custom->setObjectName("AudioMonitorDock");
   icons.refresh();app.processEvents();
   auto *pluginGlyph=icons.glyph(custom);
   REQUIRE(pluginGlyph);
   auto pluginPalette=pluginGlyph->palette();
   pluginPalette.setColor(QPalette::WindowText,QColor("#575279"));
   pluginGlyph->setPalette(pluginPalette);app.processEvents();
   auto renderedPlugin=pluginGlyph->grab().toImage();
   REQUIRE(renderedPlugin.pixelColor(renderedPlugin.width()/2,renderedPlugin.height()/2)==QColor("#575279"));
   pluginPalette.setColor(QPalette::WindowText,QColor("#ebdbb2"));
   pluginGlyph->setPalette(pluginPalette);app.processEvents();
   renderedPlugin=pluginGlyph->grab().toImage();
   REQUIRE(renderedPlugin.pixelColor(renderedPlugin.width()/2,renderedPlugin.height()/2)==QColor("#ebdbb2"));
   custom->setObjectName("newPluginDock");
   icons.refresh();app.processEvents();
   custom->setWindowTitle("Twitch Chat");
   app.processEvents();
   REQUIRE(icons.glyph(custom)->isVisible());
   REQUIRE(genericGlyph!=icons.glyph(custom)->grab().toImage());
   REQUIRE(icons.originalTitle(custom)=="Twitch Chat");
   REQUIRE(custom->toggleViewAction()->text()=="Twitch Chat");
   // Long titles never obscure native text or native float/close buttons.
   custom->setWindowTitle(QString(200,'W'));
   icons.refresh();app.processEvents();
   REQUIRE(!icons.glyph(custom)->isVisible()); // long labels favor menu over icon
   REQUIRE(icons.moreButton(custom)->isVisible());
   REQUIRE(icons.originalTitle(custom)==QString(200,'W'));
   REQUIRE(custom->windowTitle().size()<200); // reversible visual elision
   REQUIRE(custom->toggleViewAction()->text()==QString(200,'W'));
   REQUIRE(custom->windowTitle().endsWith(QChar(0x2026))); // legacy end elision
   auto *more=icons.moreButton(custom);
   more->menu()->popup(more->mapToGlobal(QPoint(0,more->height())));
   app.processEvents();
   REQUIRE(more->menu()->actions().size()==7); // local Collapse, Pop out, Close
   REQUIRE(more->menu()->actions().first()->text()=="Collapse");
   more->menu()->hide();app.processEvents();
   REQUIRE(icons.setEllipsisMode(Qt::ElideMiddle));
   app.processEvents();
   REQUIRE(custom->windowTitle().contains(QChar(0x2026)));
   REQUIRE(custom->windowTitle().startsWith('W')&&custom->windowTitle().endsWith('W'));
   REQUIRE(icons.originalTitle(custom)==QString(200,'W'));
   REQUIRE(custom->toggleViewAction()->text()==QString(200,'W'));
   REQUIRE(QSettings(settingsPath,QSettings::IniFormat).value("title/ellipsis").toString()=="middle");
   REQUIRE(icons.setEllipsisMode(Qt::ElideRight));
   app.processEvents();
   REQUIRE(custom->windowTitle().endsWith(QChar(0x2026)));
   REQUIRE(icons.setEllipsisMode(Qt::ElideMiddle));
   app.processEvents();
   custom->setWindowTitle("Plugin");
   icons.refresh();app.processEvents();
   REQUIRE(icons.glyph(custom)->isVisible());
   // Floating titlebar is owned by the window manager.
   // Invoke the REAL menu Pop out action instead of setting floating on
   // the test dock. Native WM window controls return while detached.
   more->menu()->popup(more->mapToGlobal(QPoint(0,more->height())));
   app.processEvents();
   more->menu()->actions()[2]->trigger();app.processEvents();
   REQUIRE(custom->isFloating());
   REQUIRE(custom->features() & QDockWidget::DockWidgetFloatable);
   REQUIRE(custom->features() & QDockWidget::DockWidgetClosable);
   icons.refresh();app.processEvents();
   REQUIRE(!icons.glyph(custom)->isVisible());
   REQUIRE(!icons.moreButton(custom)->isVisible());
   REQUIRE(!icons.titleIndented(custom));
   custom->setFloating(false);icons.refresh();app.processEvents();
   REQUIRE(icons.glyph(custom)->isVisible());
   REQUIRE(!(custom->features() & QDockWidget::DockWidgetFloatable));
   REQUIRE(!(custom->features() & QDockWidget::DockWidgetClosable));
   // OBS Lock Docks deliberately disables all native window features.
   // The overflow must stop offering either window operation when locked.
   custom->setFeatures(QDockWidget::NoDockWidgetFeatures);
   icons.refresh();app.processEvents();
   QMenu locked;
   icons.appendDockWindowActions(&locked,custom);
   REQUIRE(!locked.actions()[0]->isEnabled());
   REQUIRE(!locked.actions()[1]->isEnabled());
   custom->setFeatures(QDockWidget::DockWidgetMovable |
                       QDockWidget::DockWidgetClosable |
                       QDockWidget::DockWidgetFloatable);
   icons.refresh();app.processEvents();
   QMenu unlocked;
   icons.appendDockWindowActions(&unlocked,custom);
   REQUIRE(unlocked.actions()[0]->isEnabled());
   REQUIRE(unlocked.actions()[1]->isEnabled());

   // Custom titlebar is respected rather than painted over.
   auto *customBar=new QWidget(custom);
   custom->setTitleBarWidget(customBar);icons.refresh();app.processEvents();
   REQUIRE(!icons.glyph(custom)->isVisible());
   REQUIRE(!icons.moreButton(custom)->isVisible());
   REQUIRE(!icons.titleIndented(custom));
   REQUIRE(custom->features() & QDockWidget::DockWidgetFloatable);
   REQUIRE(custom->features() & QDockWidget::DockWidgetClosable);
   custom->setTitleBarWidget(nullptr);
   delete customBar;
   icons.refresh();app.processEvents();
   REQUIRE(icons.glyph(custom)->isVisible());
   // Absent native capabilities must never become enabled by the menu.
   auto *restricted=new QDockWidget("Restricted",&main);
   restricted->setObjectName("restrictedPluginDock");
   restricted->setFeatures(QDockWidget::DockWidgetMovable);
   restricted->setWidget(new QLabel("Restricted",restricted));
   main.addDockWidget(Qt::BottomDockWidgetArea,restricted);
   icons.refresh();app.processEvents();
   // The helper is also called by the specialized mixer overflow; the
   // native feature flags remain authoritative even if the dock is too
   // narrow for the menu button on this synthetic stacked layout.
   QMenu restrictedMenu;
   icons.appendDockWindowActions(&restrictedMenu,restricted);
   REQUIRE(restrictedMenu.actions().size()==5);
   REQUIRE(!restrictedMenu.actions()[0]->isEnabled());
   REQUIRE(!restrictedMenu.actions()[1]->isEnabled());
   REQUIRE(restricted->features()==QDockWidget::DockWidgetMovable);
   // Close through menu uses the dock's native close() lifecycle.
   auto *closable=new QDockWidget("Closable plugin",&main);
   closable->setObjectName("closablePluginDock");
   closable->setWidget(new QLabel("Goodbye",closable));
   main.addDockWidget(Qt::BottomDockWidgetArea,closable);
   icons.refresh();app.processEvents();
   QMenu closeMenu;
   icons.appendDockWindowActions(&closeMenu,closable);
   REQUIRE(closeMenu.actions().size()==5);
   REQUIRE(closeMenu.actions()[1]->isEnabled());
   closeMenu.actions()[1]->trigger();app.processEvents();
   REQUIRE(!closable->isVisible());
   REQUIRE(closable->features() & QDockWidget::DockWidgetClosable);
   REQUIRE(closable->features() & QDockWidget::DockWidgetFloatable);
   REQUIRE(faces.detach(mixer));
   REQUIRE(mixer->titleBarWidget()==docks[2].nativeTitle);
   // Qt/OBS explicitly disallow closing built-in protected docks.
   sceneMore->menu()->popup(sceneMore->mapToGlobal(QPoint(0,sceneMore->height())));
   app.processEvents();
   REQUIRE(!sceneMore->menu()->actions()[3]->isEnabled());
   sceneMore->menu()->hide();app.processEvents();
 }
 app.processEvents();
 REQUIRE(QSettings(settingsPath,QSettings::IniFormat).value("title/ellipsis").toString()=="middle");
 {
   augment::Panels panels;
   augment::DockTitleIcons restored(&main,&panels,settingsPath);
   REQUIRE(restored.ellipsisMode()==Qt::ElideMiddle);
   auto *transitions=docks[3].dock;
   transitions->setWindowTitle(QString(180,'Z'));
   restored.refresh();app.processEvents();
   REQUIRE(transitions->windowTitle().startsWith('Z'));
   REQUIRE(transitions->windowTitle().endsWith('Z'));
   REQUIRE(restored.originalTitle(transitions)==QString(180,'Z'));
   transitions->setWindowTitle(docks[3].title);
   restored.refresh();app.processEvents();
 }
 app.processEvents();
 for(const auto &entry:docks){
   REQUIRE(!entry.dock->findChild<QWidget*>("aftermarket-dock-title-icon",Qt::FindDirectChildrenOnly));
   REQUIRE(!entry.dock->findChild<QToolButton*>("aftermarket-dock-more",Qt::FindDirectChildrenOnly));
   REQUIRE(entry.dock->windowTitle()==entry.title);
   REQUIRE(entry.dock->toggleViewAction()->text()==entry.title);
   REQUIRE(entry.dock->features() & QDockWidget::DockWidgetFloatable);
   REQUIRE(bool(entry.dock->features() & QDockWidget::DockWidgetClosable)==
           (entry.dock!=docks[0].dock));
 }
 // QAU registers arbitrary IDs and titles, but an exact native Qt
 // content class. Test the actual renderer rather than only registry lookup.
 {
   QMainWindow qauWindow;
   qauWindow.setCentralWidget(new QWidget(&qauWindow));
   auto *dock=new QDockWidget("Camera controls",&qauWindow);
   dock->setObjectName("quick-access-dock_custom-id");
   dock->setWidget(new QuickAccessDock(dock));
   dock->setMinimumWidth(230);
   qauWindow.addDockWidget(Qt::LeftDockWidgetArea,dock);
   qauWindow.resize(650,400);qauWindow.show();app.processEvents();
   augment::Panels panels;
   augment::DockTitleIcons icons(&qauWindow,&panels,tmp.filePath("qau.ini"));
   icons.refresh();app.processEvents();
   auto *glyph=icons.glyph(dock);
   REQUIRE(glyph&&glyph->isVisible());
   const auto img=glyph->grab().toImage();
   const auto expected=glyph->palette().color(QPalette::Active,QPalette::WindowText);
   REQUIRE(img.pixelColor(img.width()/2,img.height()/2)==expected);
   dock->setWindowTitle("Renamed controls");icons.refresh();app.processEvents();
   REQUIRE(glyph->grab().toImage()==img);
 }
 // A child dock can resize without the main window resizing or a title
 // rename. The full name must return as soon as its own width permits.
 {
   QMainWindow window;window.resize(900,400);
   auto *dock=new QDockWidget("A longer dock title that should become fully readable",&window);
   dock->setObjectName("resizeElisionDock");dock->setWidget(new QLabel("Content",dock));
   window.show();dock->setGeometry(0,0,180,240);dock->show();app.processEvents();
   augment::DockTitleIcons titles(&window);titles.refresh();app.processEvents();
   const auto original=titles.originalTitle(dock);
   REQUIRE(dock->windowTitle().contains(QChar(0x2026)));
   dock->resize(750,240);app.processEvents();app.processEvents();
   REQUIRE(dock->windowTitle().trimmed()==original);
   REQUIRE(dock->toggleViewAction()->text()==original);
   dock->resize(180,240);app.processEvents();app.processEvents();
   REQUIRE(dock->windowTitle().contains(QChar(0x2026)));
   // Fit the full name and overflow with 3px of clearance; optional
   // decorations must yield before cutting off even one character.
   QStyleOptionDockWidget opt;opt.initFrom(dock);opt.title=original;
   opt.closable=false;opt.floatable=false;opt.movable=true;
   const int region=dock->style()->subElementRect(QStyle::SE_DockWidgetTitleBarText,&opt,dock).width();
   const int need=QFontMetrics(dock->font()).horizontalAdvance(original)+titles.moreButton(dock)->width()+3;
   dock->resize(dock->width()+need-region,240);titles.refresh();app.processEvents();
   REQUIRE(dock->windowTitle().trimmed()==original);
   REQUIRE(titles.moreButton(dock)->isVisible());
   REQUIRE(!titles.glyph(dock)->isVisible());
 }
 // A switch has a finite, non-interactive accent transition; disabling
 // interface motion must leave no animated overlay.
 {
   QMainWindow window;window.setCentralWidget(new QLabel("Preview"));
   auto *a=new QDockWidget("Alpha",&window),*b=new QDockWidget("Beta",&window);
   a->setObjectName("scenesDock");b->setObjectName("sourcesDock");
   a->setWidget(new QLabel("Alpha"));b->setWidget(new QLabel("Beta"));
   window.addDockWidget(Qt::LeftDockWidgetArea,a);window.addDockWidget(Qt::LeftDockWidgetArea,b);
   window.tabifyDockWidget(a,b);window.resize(800,550);window.show();b->raise();
   auto wait=[&](int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();};
   bool motion=true;augment::Panels panels(nullptr,[&]{return motion;});
   augment::DockTitleIcons titles(&window,&panels,tmp.filePath("tab-motion.ini"));wait(100);
   auto *bar=window.findChild<QTabBar*>();REQUIRE(bar&&bar->count()==2);
   auto *indicator=bar->findChild<QWidget*>("aftermarket-tab-switch");
   REQUIRE(indicator&&indicator->testAttribute(Qt::WA_TransparentForMouseEvents)&&!indicator->isVisible());
   bar->setCurrentIndex(1-bar->currentIndex());wait(40);
   REQUIRE(indicator->isVisible());
   const auto first=indicator->grab().toImage();wait(65);
   REQUIRE(indicator->isVisible()&&indicator->grab().toImage()!=first);
   wait(200);REQUIRE(!indicator->isVisible());
   motion=false;bar->setCurrentIndex(1-bar->currentIndex());wait(40);
   REQUIRE(!indicator->isVisible());
 }
 // A native tab group uses the actual Qt tab strip as its single header.
 {
   QMainWindow window;window.setCentralWidget(new QLabel("Preview"));
   auto *a=new QDockWidget("Scenes",&window),*b=new QDockWidget("Sources",&window);
   a->setObjectName("scenesDock");b->setObjectName("sourcesDock");
   a->setWidget(new QLabel("Scene content"));b->setWidget(new QLabel("Source content"));
   window.addDockWidget(Qt::LeftDockWidgetArea,a);window.addDockWidget(Qt::LeftDockWidgetArea,b);
   window.setStyleSheet("QDockWidget { font-size: 16px; } QDockWidget::title { font-size: 16px; font-weight: bold; } QTabBar { font-size: 10px; } QTabBar::tab { background:#333333; } QTabBar::tab:selected { background:#555555; border-bottom:2px solid #ff00ff; }");
   window.tabifyDockWidget(a,b);window.resize(800,550);window.show();b->raise();
   auto settle=[&]{for(int i=0;i<10;++i)app.processEvents();};
   settle();const auto original=window.tabPosition(Qt::LeftDockWidgetArea);
   const auto features=b->features();
   const auto nativeBarFont=window.findChild<QTabBar*>()->font();
   {
    augment::DockTitleIcons titles(&window,nullptr,tmp.filePath("tabs.ini"));settle();
    auto *bar=window.findChild<QTabBar*>();
    REQUIRE(bar&&bar->count()==2&&bar->isVisible()&&bar->isMovable());
    REQUIRE(bar->property("aftermarket-title-tabs").toBool());
    REQUIRE(bar->styleSheet().contains("border-top-left-radius: 3px;")&&bar->styleSheet().contains("border-bottom-left-radius: 0px;"));
    {const auto image=bar->grab().toImage();int underline=0;
     for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x)underline+=image.pixelColor(x,y)==QColor("#ff00ff");
     REQUIRE(underline==0);}
    REQUIRE(bar->tabText(0)=="Scenes"&&bar->tabText(1)=="Sources");
    REQUIRE(bar->tabToolTip(0)=="Scenes");
    REQUIRE(bar->tabRect(0).width()<bar->tabRect(1).width());
    REQUIRE(a->windowTitle()=="Scenes"&&a->toggleViewAction()->text()=="Scenes");
    const int collapsedWidth=bar->tabRect(0).width();
    const auto hiddenName=bar->grab(bar->tabRect(0)).toImage();
    a->setWindowTitle("Longer scene title");settle();
    REQUIRE(bar->tabRect(0).width()==collapsedWidth);
    REQUIRE(bar->tabToolTip(0)=="Longer scene title");
    REQUIRE(bar->grab(bar->tabRect(0)).toImage()==hiddenName);
    a->setWindowTitle("Scenes");settle();
    auto *secondMore=qobject_cast<QToolButton*>(bar->tabButton(1,QTabBar::RightSide));
    REQUIRE(!bar->tabButton(0,QTabBar::RightSide)&&secondMore&&secondMore->objectName()=="aftermarket-tab-more");
    REQUIRE(secondMore->menu()==titles.moreButton(b)->menu());
    REQUIRE(bar->currentIndex()==1);
    const auto inactiveGeometry=bar->tabRect(0),activeGeometry=bar->tabRect(1);
    REQUIRE(inactiveGeometry.width()<=32);
    QEvent leave(QEvent::HoverLeave);QApplication::sendEvent(bar,&leave);settle();
    const auto resting=secondMore->grab().toImage();
    REQUIRE(titles.setHoverRevealOverflow(true));settle();
    const auto activeRest=secondMore->grab().toImage();
    REQUIRE(secondMore->grab().toImage()!=resting&&!bar->tabButton(0,QTabBar::RightSide));
    REQUIRE(bar->tabRect(0)==inactiveGeometry&&bar->tabRect(1)==activeGeometry);
    REQUIRE(titles.setHoverRevealOverflow(false));settle();
    REQUIRE(secondMore->grab().toImage()==resting);
    REQUIRE(titles.setHoverRevealOverflow(true));settle();
    REQUIRE(secondMore->grab().toImage()==activeRest);
    QHoverEvent inactiveHover(QEvent::HoverMove,inactiveGeometry.center(),bar->mapToGlobal(inactiveGeometry.center()),QPointF(-1,-1));
    QApplication::sendEvent(bar,&inactiveHover);settle();
    REQUIRE(!bar->tabButton(0,QTabBar::RightSide));
    REQUIRE(secondMore->grab().toImage()==activeRest);
    QHoverEvent activeHover(QEvent::HoverMove,activeGeometry.center(),bar->mapToGlobal(activeGeometry.center()),QPointF(-1,-1));
    QApplication::sendEvent(bar,&activeHover);settle();
    REQUIRE(secondMore->grab().toImage()!=activeRest);
    REQUIRE(bar->tabRect(0)==inactiveGeometry&&bar->tabRect(1)==activeGeometry);
    QApplication::sendEvent(bar,&leave);settle();
    REQUIRE(secondMore->grab().toImage()==activeRest);
    const int previous=bar->currentIndex();
    bool correctMenu=false;
    QTimer::singleShot(0,&window,[&]{
        auto *popup=qobject_cast<QMenu*>(QApplication::activePopupWidget());
        correctMenu=popup&&popup==titles.moreButton(b)->menu()&&popup->findChild<QAction*>("aftermarket-dock-popout-action");
        if(popup)popup->hide();
    });
    secondMore->showMenu();settle();
    REQUIRE(correctMenu&&bar->currentIndex()==previous);
    bar->setCurrentIndex(0);settle();
    auto *firstMore=qobject_cast<QToolButton*>(bar->tabButton(0,QTabBar::RightSide));
    REQUIRE(firstMore&&firstMore->menu()==titles.moreButton(a)->menu()&&!bar->tabButton(1,QTabBar::RightSide));
    bar->setCurrentIndex(1);settle();

    REQUIRE(!bar->tabIcon(0).isNull()&&!bar->tabIcon(1).isNull());
    REQUIRE(bar->iconSize()==QSize(14,14));
    const auto sceneIcon=bar->tabIcon(0).pixmap(QSize(14,14)).toImage();
    const auto sourceIcon=bar->tabIcon(1).pixmap(QSize(14,14)).toImage();
    REQUIRE(sceneIcon!=sourceIcon);
    const auto key=bar->tabIcon(0).cacheKey();
    titles.refresh();settle();
    REQUIRE(bar->tabIcon(0).cacheKey()==key);
    auto colors=bar->palette();colors.setColor(QPalette::WindowText,QColor("#b24c26"));
    bar->setPalette(colors);settle();
    REQUIRE(bar->tabIcon(0).pixmap(QSize(14,14)).toImage()!=sceneIcon);
    // The selected label's stylesheet ink is not the generic WindowText
    // role. Qt's tab paint uses Normal icon mode even for selected tabs.
    window.setStyleSheet(window.styleSheet()+" QTabBar::tab:selected {color:#e6ab44;}");
    settle();
    auto hasInk=[](const QIcon &icon,const QColor &expected){
       const auto im=icon.pixmap(14,14).toImage();
       int hits=0;for(int y=0;y<im.height();++y)for(int x=0;x<im.width();++x){
          const auto c=im.pixelColor(x,y);
          if(c.alpha()>220&&qAbs(c.red()-expected.red())<=3&&qAbs(c.green()-expected.green())<=3&&qAbs(c.blue()-expected.blue())<=3)++hits;
       }
       return hits>0;
    };
    REQUIRE(hasInk(bar->tabIcon(1),QColor("#e6ab44")));
    REQUIRE(hasInk(bar->tabIcon(0),bar->palette().color(QPalette::WindowText)));
    bar->setCurrentIndex(0);settle();
    REQUIRE(hasInk(bar->tabIcon(0),QColor("#e6ab44")));
    REQUIRE(hasInk(bar->tabIcon(1),bar->palette().color(QPalette::WindowText)));
    bar->setCurrentIndex(1);settle();
    window.setStyleSheet(window.styleSheet()+" QTabBar::tab:selected:hover {color:#167aaa;} QTabBar::tab:selected:pressed {color:#db723c;} QTabBar::tab:selected:hover:pressed {color:#db723c;}");
    settle();
    const QPoint hit=bar->tabRect(1).center();
    QHoverEvent hoverInk(QEvent::HoverMove,hit,bar->mapToGlobal(hit),QPointF(-1,-1));
    QApplication::sendEvent(bar,&hoverInk);settle();
    REQUIRE(hasInk(bar->tabIcon(1),QColor("#167aaa")));
    QMouseEvent pressInk(QEvent::MouseButtonPress,hit,bar->mapToGlobal(hit),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(bar,&pressInk);settle();
    REQUIRE(hasInk(bar->tabIcon(1),QColor("#db723c")));
    QMouseEvent releaseInk(QEvent::MouseButtonRelease,hit,bar->mapToGlobal(hit),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(bar,&releaseInk);settle();
    REQUIRE(hasInk(bar->tabIcon(1),QColor("#167aaa")));
    QApplication::sendEvent(bar,&leave);settle();
    REQUIRE(hasInk(bar->tabIcon(1),QColor("#e6ab44")));

    bar->moveTab(0,1);settle();
    REQUIRE(bar->tabText(1)=="Scenes");
    REQUIRE(!bar->tabButton(1,QTabBar::RightSide));
    REQUIRE(qobject_cast<QToolButton*>(bar->tabButton(0,QTabBar::RightSide))->menu()==titles.moreButton(b)->menu());
    REQUIRE(!bar->tabIcon(1).isNull());
    bar->moveTab(1,0);settle();

    REQUIRE(bar->font().pixelSize()==b->font().pixelSize());
    REQUIRE(bar->font().bold());
    window.setStyleSheet("QDockWidget { font-size: 19px; } QDockWidget::title { font-size: 19px; font-weight: bold; } QTabBar { font-size: 10px; }");
    settle();
    REQUIRE(bar->font().pixelSize()==19);
    REQUIRE(bar->font().bold());
    REQUIRE(window.tabPosition(Qt::LeftDockWidgetArea)==QTabWidget::North);
    REQUIRE(a->titleBarWidget()&&b->titleBarWidget()&&b->titleBarWidget()->height()==0);
    REQUIRE(b->widget()->geometry().top()==0);
    REQUIRE(bar->tabText(0)=="Scenes"&&bar->tabText(1)=="Sources");
    REQUIRE(b->features()==features);
    REQUIRE(bar->mapToGlobal(bar->rect().bottomLeft()).y()<b->widget()->mapToGlobal(QPoint()).y());
    bar->setCurrentIndex(0);settle();REQUIRE(a->widget()->geometry().top()==0);
    REQUIRE(bar->tabRect(0).width()>bar->tabRect(1).width());
    REQUIRE(bar->tabText(1)=="Sources"&&bar->tabToolTip(1)=="Sources");
    b->setWindowTitle("Renamed Sources");settle();
    const int inactiveWidth=bar->tabRect(1).width();
    window.resize(960,600);settle();
    REQUIRE(bar->tabRect(1).width()==inactiveWidth&&bar->tabToolTip(1)=="Renamed Sources");
    bar->setCurrentIndex(1);settle();
    REQUIRE(bar->tabRect(1).width()>bar->tabRect(0).width());
    bar->setCurrentIndex(0);settle();
    QContextMenuEvent event(QContextMenuEvent::Mouse,bar->tabRect(0).center(),bar->mapToGlobal(bar->tabRect(0).center()));
    QApplication::sendEvent(bar,&event);settle();
    auto *menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
    REQUIRE(menu&&menu->findChild<QAction*>("aftermarket-dock-popout-action"));
    auto *toggle=menu->findChild<QAction*>("aftermarket-tabs-in-titlebar");
    REQUIRE(toggle&&toggle->isChecked());
    toggle->trigger();menu->hide();settle();
    REQUIRE(!a->titleBarWidget()&&!b->titleBarWidget());
    REQUIRE(!bar->property("aftermarket-title-tabs").toBool()&&bar->font().pixelSize()==nativeBarFont.pixelSize());
    REQUIRE(bar->tabIcon(0).isNull()&&bar->tabIcon(1).isNull());
    REQUIRE(!bar->tabButton(0,QTabBar::RightSide)&&!bar->tabButton(1,QTabBar::RightSide));
    REQUIRE(titles.originalTitle(a)=="Scenes"&&titles.originalTitle(b)=="Renamed Sources");
    REQUIRE(window.tabPosition(Qt::LeftDockWidgetArea)==original);
    REQUIRE(!QSettings(tmp.filePath("tabs.ini"),QSettings::IniFormat).value("title/tabsInTitlebar").toBool());
    auto *nativeMenu=titles.moreButton(a)->menu();
    nativeMenu->popup(a->mapToGlobal(QPoint(10,10)));settle();
    toggle=nativeMenu->findChild<QAction*>("aftermarket-tabs-in-titlebar");
    REQUIRE(toggle&&!toggle->isChecked());toggle->trigger();nativeMenu->hide();settle();
    REQUIRE(a->titleBarWidget()&&b->titleBarWidget());
    REQUIRE(QSettings(tmp.filePath("tabs.ini"),QSettings::IniFormat).value("title/tabsInTitlebar").toBool());
    b->setFloating(true);settle();
    REQUIRE(!b->titleBarWidget()&&!a->titleBarWidget());
    b->setFloating(false);window.tabifyDockWidget(a,b);b->raise();settle();
    REQUIRE(b->titleBarWidget()&&b->widget()->geometry().top()==0);
   }
   settle();REQUIRE(!a->titleBarWidget()&&!b->titleBarWidget());
   REQUIRE(window.tabPosition(Qt::LeftDockWidgetArea)==original);
   REQUIRE(window.tabifiedDockWidgets(a).contains(b));
 }
 std::cout<<"native OBS dock title icons verified\n";
 return 0;
}

#include "dock-title-icons-test.moc"
