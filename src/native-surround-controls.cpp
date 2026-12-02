#include "native-surround-controls.h"
#include <obs.h>
#include <QMenu>
#include <QAction>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QMouseEvent>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>
#include <QHideEvent>
#include <array>
#include <cmath>
#include <memory>
#include <cstring>
#include <algorithm>
namespace augment {
namespace {
using Source=std::unique_ptr<obs_source_t,decltype(&obs_source_release)>;
using Data=std::unique_ptr<obs_data_t,decltype(&obs_data_release)>;
constexpr const char* gains[]={"gain_fl","gain_fr","gain_c","gain_lfe","gain_rl","gain_rr","gain_sl","gain_sr"};
constexpr const char* peaks[]={"peak_fl","peak_fr","peak_c","peak_lfe","peak_rl","peak_rr","peak_sl","peak_sr"};
constexpr const char* labels[]={"FL","FR","C","LFE","RL","RR","SL","SR"};
unsigned surroundChannels(){
    obs_audio_info a{};if(!obs_get_audio_info(&a))return 0;
    return a.speakers==SPEAKERS_5POINT1?6:a.speakers==SPEAKERS_7POINT1?8:0;
}
Source owner(const QString& id){
    Source s(obs_get_source_by_uuid(id.toUtf8().constData()),obs_source_release);
    if(s&&(obs_source_removed(s.get())||obs_source_get_type(s.get())==OBS_SOURCE_TYPE_FILTER||!(obs_source_get_output_flags(s.get())&OBS_SOURCE_AUDIO)))s.reset();
    return s;
}
bool usable(obs_source_t* f){
    return f&&!obs_source_removed(f)&&!std::strcmp(obs_source_get_unversioned_id(f),"hyperdsp_surround_filter");
}
Source resolve(const QString& parent,const QString& id){
    auto p=owner(parent);Source result(nullptr,obs_source_release);if(!p)return result;
    struct Match{const QString& id;Source& result;} match{id,result};
    obs_source_enum_filters(p.get(),[](obs_source_t*,obs_source_t* f,void* data){
        auto& m=*static_cast<Match*>(data);
        if(usable(f)&&QString::fromUtf8(obs_source_get_uuid(f))==m.id)m.result.reset(obs_source_get_ref(f));
    },&match);
    return result;
}
double bounded(double v,double lo,double hi){return std::isfinite(v)?std::clamp(v,lo,hi):0;}
class Pad final:public QWidget {
    QPointF value_,draft_;
    bool dragging_=false,signal_=false;
    unsigned channels_=0;
    std::array<float,8> levels_{};
    QRectF area()const{
        const double extent=std::max(1.,std::min(width(),height())*.49);
        return {width()*.5-extent*.5,height()*.5-extent*.5,extent,extent};
    }
    QPointF mapped(QPointF pos)const{
        auto a=area();return {bounded(2*(pos.x()-a.center().x())/a.width(),-1,1),bounded(-2*(pos.y()-a.center().y())/a.height(),-1,1)};
    }
public:
    std::function<void(QPointF)> commit;
    explicit Pad(QWidget* p):QWidget(p){setMinimumSize(230,205);setObjectName("aftermarket-surround-pad");setToolTip("Drag to position stereo ambience; release to commit. Numeric controls support keyboard input.");}
    bool dragging()const{return dragging_;}
    void sync(QPointF v,unsigned n,bool signal,const std::array<float,8>& levels){
        value_=v;channels_=n;signal_=signal;levels_=levels;update();
    }
    void cancel(){dragging_=false;update();}
protected:
    void hideEvent(QHideEvent* e)override{cancel();QWidget::hideEvent(e);}
    void mousePressEvent(QMouseEvent* e)override{if(isEnabled()&&e->button()==Qt::LeftButton){dragging_=true;draft_=mapped(e->position());update();e->accept();}else QWidget::mousePressEvent(e);}
    void mouseMoveEvent(QMouseEvent* e)override{if(dragging_){draft_=mapped(e->position());update();e->accept();}else QWidget::mouseMoveEvent(e);}
    void mouseReleaseEvent(QMouseEvent* e)override{
        if(dragging_&&e->button()==Qt::LeftButton){draft_=mapped(e->position());dragging_=false;if(isEnabled()&&commit)commit(draft_);update();e->accept();}
        else QWidget::mouseReleaseEvent(e);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        auto pal=palette();QColor ink=pal.color(QPalette::Text),accent=pal.color(QPalette::Highlight),line=ink;line.setAlpha(50);
        auto a=area();const auto c=a.center();const double r=std::min(width(),height())*.37;
        p.setPen(QPen(line,1));p.setBrush(Qt::NoBrush);p.drawEllipse(c,r,r);p.drawEllipse(c,r*.65,r*.65);p.drawRoundedRect(a,6,6);
        p.drawLine(QPointF(a.left(),c.y()),QPointF(a.right(),c.y()));p.drawLine(QPointF(c.x(),a.top()),QPointF(c.x(),a.bottom()));
        static constexpr std::array<std::array<double,2>,8> positions={{{-.74,-.74},{.74,-.74},{0,-1},{0,1.02},{-.74,.74},{.74,.74},{-1,0},{1,0}}};
        for(unsigned i=0;i<channels_;++i){
            QPointF pt=c+QPointF(positions[i][0]*r,positions[i][1]*r);
            QRectF badge(pt.x()-17,pt.y()-11,34,22);
            QColor fill=pal.color(QPalette::Base);if(signal_){fill=accent;fill.setAlpha(int(40+180*std::clamp(levels_[i],0.f,1.f)));}
            p.setBrush(fill);p.setPen(QPen(signal_&&levels_[i]>=1?QColor(210,75,75):line,1));p.drawRoundedRect(badge,5,5);
            p.setPen(ink);p.drawText(badge,Qt::AlignCenter,QString::fromUtf8(labels[i]));
        }
        auto v=dragging_?draft_:value_;
        QPointF pt=c+QPointF(v.x()*a.width()/2,-v.y()*a.height()/2);
        p.setPen(QPen(accent,1));p.drawLine(c,pt);p.setBrush(isEnabled()?accent:line);p.drawEllipse(pt,7,7);
    }
};
class Panel final:public QDialog {
    QString owner_,filter_;
    std::function<void()> persist_;
    Pad* pad_;
    QComboBox* mode_;
    QDoubleSpinBox *x_,*y_,*trim_;
    std::array<QDoubleSpinBox*,8> gain_{};
    std::array<QLabel*,8> meter_{},speakerLabel_{};
    QLabel* status_;
    bool syncing_=false;
    QDoubleSpinBox* spin(const QString& id,double lo,double hi,double step,const QString& suffix={}){
        auto* v=new QDoubleSpinBox(this);v->setObjectName("aftermarket-surround-"+id);v->setRange(lo,hi);v->setSingleStep(step);v->setDecimals(step<.1?2:1);v->setSuffix(suffix);v->setKeyboardTracking(false);return v;
    }
    void write(const std::function<void(obs_data_t*)>& edit,int requiredMode=-1){
        if(syncing_||!surroundChannels())return;
        auto f=resolve(owner_,filter_);if(!f||!obs_source_enabled(f.get())){refresh();return;}
        Data current(obs_source_get_settings(f.get()),obs_data_release);
        if(!current||(requiredMode>=0&&obs_data_get_int(current.get(),"mode")!=requiredMode)||(requiredMode==-2&&obs_data_get_int(current.get(),"mode")==0)){refresh();return;}
        Data d(obs_data_create(),obs_data_release);edit(d.get());obs_source_update(f.get(),d.get());
        if(persist_)persist_();refresh();
    }
    void pan(QPointF value){
        write([&](obs_data_t* d){obs_data_set_double(d,"pan_x",bounded(value.x(),-1,1));obs_data_set_double(d,"pan_y",bounded(value.y(),-1,1));},2);
    }
public:
    Panel(QString parent,QString filter,QWidget* window,std::function<void()> persist):QDialog(window),owner_(std::move(parent)),filter_(std::move(filter)),persist_(std::move(persist)){
        setObjectName("aftermarket-surround-controls");setWindowTitle("Spatial audio · HyperDSP");setAttribute(Qt::WA_DeleteOnClose);
        auto* l=new QVBoxLayout(this);status_=new QLabel(this);status_->setObjectName("aftermarket-surround-status");status_->setWordWrap(true);l->addWidget(status_);
        mode_=new QComboBox(this);mode_->setObjectName("aftermarket-surround-mode");
        mode_->addItem("Bypass",0);mode_->addItem("Stereo-safe (replace surround from FL/FR)",1);mode_->addItem("Immersive (replace surround from FL/FR)",2);mode_->addItem("Direct speaker trim",3);l->addWidget(mode_);
        pad_=new Pad(this);l->addWidget(pad_,1);pad_->commit=[this](QPointF v){pan(v);};
        auto* coords=new QGridLayout;
        x_=spin("x",-1,1,.01);y_=spin("y",-1,1,.01);trim_=spin("output_db",-60,12,.1," dB");
        coords->addWidget(new QLabel("Left / right",this),0,0);coords->addWidget(x_,0,1);coords->addWidget(new QLabel("Rear / front",this),0,2);coords->addWidget(y_,0,3);
        coords->addWidget(new QLabel("Output trim",this),1,0);coords->addWidget(trim_,1,1);auto* reset=new QPushButton("Center",this);reset->setAutoDefault(false);coords->addWidget(reset,1,2,1,2);l->addLayout(coords);
        auto* grid=new QGridLayout;
        for(unsigned i=0;i<8;++i){
            gain_[i]=spin(QString::fromUtf8(gains[i]),-60,12,.1," dB");
            meter_[i]=new QLabel("—",this);meter_[i]->setObjectName("aftermarket-surround-meter-"+QString::fromUtf8(labels[i]));meter_[i]->setMinimumWidth(55);
            speakerLabel_[i]=new QLabel(labels[i],this);grid->addWidget(speakerLabel_[i],i%4,(i/4)*3);
            grid->addWidget(gain_[i],i%4,(i/4)*3+1);grid->addWidget(meter_[i],i%4,(i/4)*3+2);
            connect(gain_[i],&QDoubleSpinBox::editingFinished,this,[this,i]{write([&](obs_data_t* d){obs_data_set_double(d,gains[i],gain_[i]->value());},-2);});
        }
        l->addLayout(grid);
        connect(mode_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){write([&](obs_data_t* d){obs_data_set_int(d,"mode",mode_->currentData().toInt());});});
        connect(x_,&QDoubleSpinBox::editingFinished,this,[this]{write([&](obs_data_t* d){obs_data_set_double(d,"pan_x",x_->value());},2);});
        connect(y_,&QDoubleSpinBox::editingFinished,this,[this]{write([&](obs_data_t* d){obs_data_set_double(d,"pan_y",y_->value());},2);});
        connect(trim_,&QDoubleSpinBox::editingFinished,this,[this]{write([&](obs_data_t* d){obs_data_set_double(d,"output_db",trim_->value());},-2);});
        connect(reset,&QPushButton::clicked,this,[this]{pan({0,0});});
        auto* timer=new QTimer(this);timer->setInterval(120);connect(timer,&QTimer::timeout,this,[this]{if(isVisible())refresh();});timer->start();
        resize(475,470);refresh();
    }
    void refresh(){
        syncing_=true;auto f=resolve(owner_,filter_);const unsigned n=surroundChannels();Data s(f?obs_source_get_settings(f.get()):nullptr,obs_data_release);
        bool available=f&&s&&n&&obs_source_enabled(f.get());
        const int m=s?int(obs_data_get_int(s.get(),"mode")):0;
        {QSignalBlocker b(mode_);mode_->setCurrentIndex(mode_->findData(m));}
        mode_->setEnabled(available);bool active=available&&m>0&&m<=3,spatial=active&&m==2;
        pad_->setEnabled(spatial);if(!spatial)pad_->cancel();x_->setEnabled(spatial);y_->setEnabled(spatial);trim_->setEnabled(active);
        auto sync=[&](QDoubleSpinBox* v,const char* key){if(s&&!v->hasFocus()){QSignalBlocker b(v);v->setValue(bounded(obs_data_get_double(s.get(),key),v->minimum(),v->maximum()));}};
        sync(x_,"pan_x");sync(y_,"pan_y");sync(trim_,"output_db");
        std::array<float,8> levels{};bool fresh=false;
        if(active){
            calldata_t d;calldata_init(&d);
            fresh=proc_handler_call(obs_source_get_proc_handler(f.get()),"hyperdsp_surround_status_v1",&d)&&calldata_bool(&d,"available")&&calldata_int(&d,"channels")==n;
            if(fresh)for(unsigned i=0;i<n;++i)levels[i]=float(bounded(calldata_float(&d,peaks[i]),0,64));
            calldata_free(&d);
        }
        for(unsigned i=0;i<8;++i){
            const bool shown=i<6||n==8;gain_[i]->setVisible(shown);meter_[i]->setVisible(shown);speakerLabel_[i]->setVisible(shown);
            gain_[i]->setEnabled(active&&i<n);sync(gain_[i],gains[i]);
            meter_[i]->setText(fresh&&i<n?QString::number(20*std::log10(std::max(1e-6f,levels[i])),'f',1)+(levels[i]>=1?" !":""):"—");
        }
        pad_->sync({s?bounded(obs_data_get_double(s.get(),"pan_x"),-1,1):0,s?bounded(obs_data_get_double(s.get(),"pan_y"),-1,1):0},n,fresh,levels);
        status_->setText(!f?"Filter removed or detached.":!n?"Select 5.1 or 7.1 in OBS audio settings.":!obs_source_enabled(f.get())?"Filter disabled in OBS.":QString::fromUtf8(obs_source_get_name(f.get()))+" · "+(n==6?"5.1":"7.1")+(fresh?" · recent sample peaks (dBFS)":" · no fresh surround signal"));
        syncing_=false;
    }
};
}
NativeSurroundControls::~NativeSurroundControls(){delete dialog_.data();}
void NativeSurroundControls::populate(QMenu* menu,const QString& parentUuid,QWidget* window,std::function<void()> persist){
    if(!menu)return;auto p=owner(parentUuid);if(!p)return;
    QList<QPair<QString,QString>> filters;
    obs_source_enum_filters(p.get(),[](obs_source_t*,obs_source_t* f,void* data){
        if(usable(f))static_cast<QList<QPair<QString,QString>>*>(data)->append({QString::fromUtf8(obs_source_get_uuid(f)),QString::fromUtf8(obs_source_get_name(f))});
    },&filters);
    if(filters.isEmpty())return;
    auto* sub=menu->addMenu("Spatial audio");sub->setObjectName("aftermarket-surround-menu");
    for(auto& item:filters){
        auto* a=sub->addAction(item.second);QPointer<QWidget> safe(window);const auto id=item.first;
        connect(a,&QAction::triggered,this,[this,parentUuid,id,safe,persist]{
            if(!resolve(parentUuid,id))return;
            if(dialog_&&owner_==parentUuid&&filter_==id){dialog_->show();dialog_->raise();dialog_->activateWindow();return;}
            delete dialog_.data();owner_=parentUuid;filter_=id;
            dialog_=new Panel(parentUuid,id,safe.data(),persist);dialog_->show();
        });
    }
}
}
