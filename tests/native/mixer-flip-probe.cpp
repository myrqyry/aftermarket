#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QStackedWidget>
#include <QToolButton>
#include <QTimer>
#include <QPointer>
#include <QElapsedTimer>
#include <QEvent>
#include <QImage>
#include <QStyle>
#include <QVariantAnimation>
#include <QScrollArea>
#include <QScrollBar>
#include <QMouseEvent>
OBS_DECLARE_MODULE()
static QMainWindow *mainWindow=nullptr;
static QPointer<QStackedWidget> stack;
static QPointer<QToolButton> flip;
static QPointer<QWidget> original,alternate;
static void check(const char *label,bool pass){blog(pass?LOG_INFO:LOG_ERROR,"FLIPCHECK %s=%d",label,pass);}
class PaintCounter final:public QObject {
public:
 int paints=0,frontPaints=0,backPaints=0;
 bool eventFilter(QObject *obj,QEvent *e)override{
   if(e->type()==QEvent::Paint&&stack){
     if(auto *w=qobject_cast<QWidget*>(obj);w&&
        (w==stack||stack->isAncestorOf(w)))++paints;
     if(obj==original)++frontPaints;
     if(obj==alternate)++backPaints;
   }
   return false;
 }
};
static void switchPage(bool back,const char *label){
 PaintCounter counter;
 qApp->installEventFilter(&counter);
 QElapsedTimer t;t.start();flip->click();const auto elapsed=t.nsecsElapsed();
 qApp->removeEventFilter(&counter);
 blog(LOG_INFO,"FLIPMETRIC %s synchronous_paints=%d front=%d back=%d dispatch_us=%lld",label,counter.paints,counter.frontPaints,counter.backPaints,(long long)(elapsed/1000));
 check(label,counter.frontPaints<=1&&counter.backPaints<=1&&stack->currentWidget()==(back?alternate:original));
}
static const char *audioName(void*){return "AudioBus fixture";}
static void *audioCreate(obs_data_t*,obs_source_t *source){return source;}
static void audioDestroy(void*){}
static void narrowGraph(){
 auto *dock=mainWindow->findChild<QDockWidget*>("mixerDock");
 auto *canvas=alternate?alternate->findChild<QWidget*>("aftermarket-route-canvas"):nullptr;
 auto *scroll=alternate?alternate->findChild<QScrollArea*>():nullptr;
 check("narrow_graph_fits",canvas&&scroll&&scroll->horizontalScrollBar()->maximum()==0&&canvas->width()==scroll->viewport()->width());
 if(canvas&&scroll){
    blog(LOG_INFO,"FLIPDETAIL narrow dock=%d canvas=%d viewport=%d",dock->width(),canvas->width(),scroll->viewport()->width());
    canvas->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/audiobus-narrow.png");
    const auto before=canvas->grab().toImage();
    const QPoint pt(35,43);
    QMouseEvent hover(QEvent::MouseMove,pt,canvas->mapToGlobal(pt),Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(canvas,&hover);
    QTimer::singleShot(200,qApp,[canvas,before]{
        const auto after=canvas->grab().toImage();
        after.save(qEnvironmentVariable("PRESET_ROOT")+"/audiobus-hover.png");
        check("narrow_hover_feedback",after!=before&&canvas->toolTip().contains("Fixture"));
        mainWindow->close();
    });
 }else{check("narrow_hover_feedback",false);mainWindow->close();}
}
static void probe(){
 mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *dock=mainWindow->findChild<QDockWidget*>("mixerDock");
 stack=dock?dock->findChild<QStackedWidget*>("aftermarket-dock-pages"):nullptr;
 flip=dock?dock->findChild<QToolButton*>("aftermarket-audiobus-toggle"):nullptr;
 check("attached",stack&&flip&&stack->count()==2);
 if(!stack||!flip){mainWindow->close();return;}
 original=stack->widget(0);alternate=stack->widget(1);
 // Seed real native mixer channels before sampling either face. An empty
 // mixer can be a uniform theme-colored rectangle, indistinguishable
 // from the edge-on frame. The geometry assertion requires visible content.
   auto *ss=obs_frontend_get_current_scene();auto *scene=ss?obs_scene_from_source(ss):nullptr;
   if(scene)for(const char *label:{"Fixture voice","Fixture music"}){
       auto *source=obs_source_create("am_flip_audio",label,nullptr,nullptr);
       if(source){obs_scene_add(scene,source);obs_source_release(source);}
   }
   if(ss)obs_source_release(ss);
 dock->setFloating(false);dock->show();dock->raise();mainWindow->resizeDocks({dock},{370},Qt::Horizontal);
 QTimer::singleShot(1200,qApp,[]{
   if(!stack||!flip){mainWindow->close();return;}
   blog(LOG_INFO,"FLIPDETAIL visible=%d size=%dx%d dpr=%.2f style_animate=%d style=%s",stack->isVisible(),stack->width(),stack->height(),stack->devicePixelRatioF(),stack->style()->styleHint(QStyle::SH_Widget_Animate,nullptr,stack),stack->style()->metaObject()->className());
   for(auto *page:{original.data(),alternate.data()})if(page){
     QList<QWidget*> list{page};list.append(page->findChildren<QWidget*>());
     for(auto *w:list)if(w->testAttribute(Qt::WA_NativeWindow)||w->testAttribute(Qt::WA_PaintOnScreen)||w->inherits("QOpenGLWidget")||w->inherits("OBSQTDisplay"))
       blog(LOG_INFO,"FLIPDETAIL surface class=%s name=%s native=%d paintOnScreen=%d",w->metaObject()->className(),qPrintable(w->objectName()),w->testAttribute(Qt::WA_NativeWindow),w->testAttribute(Qt::WA_PaintOnScreen));
   }
   switchPage(true,"back_bounded_capture");
   auto *surface=stack->findChild<QWidget*>("aftermarket-view-flip");
   check("overlay",surface&&surface->parentWidget()==alternate&&!surface->testAttribute(Qt::WA_NativeWindow)&&surface->testAttribute(Qt::WA_TransparentForMouseEvents)&&!original->graphicsEffect()&&!alternate->graphicsEffect());
   // Inspect the painted frames on the real native mixer, at exact times.
   auto *anim=surface?surface->findChild<QVariantAnimation*>("aftermarket-view-flip-motion"):nullptr;
   bool geometry=false;
   if(anim){
     anim->pause();
     QList<QImage> frames;
     for(int ms:{0,70,105,140,209}){
       anim->setCurrentTime(ms);
       auto frame=surface->grab().toImage();
       frame.save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+QString("/flip-%1.png").arg(ms));
       frames.append(frame);
     }
     const auto mid=frames[2];
     const auto background=mid.pixelColor(0,0);
     int nonBackground=0;
     for(int y=0;y<mid.height();++y)for(int x=0;x<mid.width();++x)
       if(mid.pixelColor(x,y)!=background)++nonBackground;
     // Both real faces must contain visible information and contract
     // toward the midpoint rather than merely change brightness.
     auto extent=[&](const QImage &im){
       int left=im.width(),right=-1;
       for(int y=0;y<im.height();++y)for(int x=0;x<im.width();++x)
         if(im.pixelColor(x,y)!=background){left=qMin(left,x);right=qMax(right,x);}
       return qMax(0,right-left+1);
     };
     const int front=extent(frames[0]),turning=extent(frames[1]),
         emerging=extent(frames[3]),back=extent(frames[4]);
     blog(LOG_INFO,"FLIPDETAIL face extents front=%d turning=%d midpoint=%d emerging=%d back=%d",
          front,turning,nonBackground,emerging,back);
     geometry=nonBackground==0&&front>0&&turning>0&&turning<front&&
         emerging>0&&emerging<back&&frames[0]!=frames[4];
   }
   check("two_face_geometry",geometry);
   // The same overlay and immutable snapshots must survive reversal.
   QPointer<QWidget> previous=surface;
   QPointer<QVariantAnimation> previousAnimation=anim;
   const auto frameBefore=surface?surface->grab().toImage():QImage{};
   switchPage(false,"reverse_bounded_capture");
   check("reverse_same_frame",previous&&previousAnimation&&previous->parentWidget()==original&&
       previousAnimation->direction()==QAbstractAnimation::Backward&&previous->grab().toImage()==frameBefore);

   check("one_overlay",stack->findChildren<QWidget*>("aftermarket-view-flip").size()==1);
 });
 QTimer::singleShot(1900,qApp,[]{
   check("settled",stack&&stack->currentWidget()==original&&!stack->findChild<QWidget*>("aftermarket-view-flip"));
   check("identity",stack&&stack->widget(0)==original&&stack->widget(1)==alternate);

   flip->click();
   auto *dock=mainWindow->findChild<QDockWidget*>("mixerDock");
   dock->setFloating(true);dock->resize(190,410);
   QTimer::singleShot(1300,qApp,narrowGraph);
 });
}
static void frontend(enum obs_frontend_event e,void*){
 if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(4500,qApp,probe);
}
bool obs_module_load(void){
 obs_source_info info={};info.id="am_flip_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;
 info.get_name=audioName;info.create=audioCreate;info.destroy=audioDestroy;obs_register_source(&info);
 obs_frontend_add_event_callback(frontend,nullptr);return true;
}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
