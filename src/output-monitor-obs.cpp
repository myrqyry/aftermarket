#include "output-monitor-obs.h"
#include "output-monitor.h"
#include <obs.h>
#include <QDialog>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QElapsedTimer>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QVariantList>
#include <QSet>
#include <algorithm>
#include <memory>
namespace augment {
namespace {
QString utf(const char *s){return s?QString::fromUtf8(s):QString{};}
class Graph final:public QStyledItemDelegate{
public:using QStyledItemDelegate::QStyledItemDelegate;
 void paint(QPainter *p,const QStyleOptionViewItem &option,const QModelIndex &index)const override{
  QStyledItemDelegate::paint(p,option,index);
  const auto data=index.data(Qt::UserRole).toList();if(data.size()<2)return;
  double peak=1;for(const auto &v:data)peak=std::max(peak,v.toDouble());
  auto r=option.rect.adjusted(5,4,-5,-4);QPolygonF points;
  for(int i=0;i<data.size();++i)points<<QPointF(r.left()+double(i)*r.width()/59.,r.bottom()-r.height()*data[i].toDouble()/peak);
  p->save();p->setClipRect(option.rect);p->setRenderHint(QPainter::Antialiasing);p->setPen(QPen(option.palette.color(QPalette::Highlight),1.5));p->drawPolyline(points);p->restore();
 }
};
class Monitor final:public QDialog{
 QTableWidget *table;QLabel *status;QTimer timer;QElapsedTimer clock;OutputHistory history;
 // Retain weak handles across samples so address reuse cannot join two lifetimes.
 QHash<QString,obs_weak_output_t*> handles;
 void releaseHandles(){for(auto *weak:handles)obs_weak_output_release(weak);handles.clear();}
 void poll(){
  QHash<video_t*,QString> canvases;
  obs_enum_canvases([](void *p,obs_canvas_t *c){
   if(!obs_canvas_removed(c))if(auto *video=obs_canvas_get_video(c))
    static_cast<QHash<video_t*,QString>*>(p)->insert(video,obs_canvas_get_flags(c)&MAIN?QString("Main"):utf(obs_canvas_get_name(c)));
   return true;
  },&canvases);
  struct Context{QHash<video_t*,QString>*canvases;QList<OutputSample> rows;QHash<QString,obs_weak_output_t*> handles;}ctx{&canvases,{},{}};
  obs_enum_outputs([](void *p,obs_output_t *output){
   auto &c=*static_cast<Context*>(p);if(c.rows.size()>=128)return false;
   if(!obs_output_active(output)&&!obs_output_reconnecting(output))return true;
   auto *weak=obs_output_get_weak_output(output);if(!weak)return true;
   OutputSample s;s.identity=QString::number(quintptr(weak),16);s.name=utf(obs_output_get_name(output));
   if(c.handles.contains(s.identity)){obs_weak_output_release(weak);return true;}
   c.handles.insert(s.identity,weak);
   s.bytes=obs_output_get_total_bytes(output);s.frames=uint64_t(std::max(0,obs_output_get_total_frames(output)));
   s.dropped=uint64_t(std::max(0,obs_output_get_frames_dropped(output)));s.delay=obs_output_get_active_delay(output);
   s.reconnecting=obs_output_reconnecting(output);
   QStringList encoders,dimensions,canvasNames;
   for(size_t i=0;i<MAX_OUTPUT_VIDEO_ENCODERS;++i){
    auto *e=obs_output_get_video_encoder2(output,i);if(!e)continue;
    encoders<<utf(obs_encoder_get_name(e))+" ("+utf(obs_encoder_get_codec(e))+")";
    dimensions<<QString("%1 × %2").arg(obs_encoder_get_width(e)).arg(obs_encoder_get_height(e));
    if(auto *v=obs_encoder_parent_video(e)){const auto name=c.canvases->value(v);if(!name.isEmpty()&&!canvasNames.contains(name))canvasNames<<name;}
   }
   if(canvasNames.isEmpty()){const auto name=c.canvases->value(obs_output_video(output));if(!name.isEmpty())canvasNames<<name;}
   s.canvas=canvasNames.join(", ");s.encoder=encoders.join(", ");s.resolution=dimensions.join(", ");c.rows.append(s);return true;
  },&ctx);
  auto rows=history.update(ctx.rows,clock.elapsed());releaseHandles();handles=std::move(ctx.handles);
  status->setText(rows.isEmpty()?"No active or reconnecting outputs.":"Actual output counters · last 60 valid rate samples");
  table->setRowCount(rows.size());
  for(int i=0;i<rows.size();++i){const auto &r=rows[i];
   auto rate=[](std::optional<double> v){return v?QString::number(*v,'f',1):QString("—");};
   QStringList fields{r.name,r.canvas,r.encoder,r.resolution,r.reconnecting?"Reconnecting":"Active",rate(r.kbps),rate(r.fps),QString::number(r.dropped),r.newDrops?QString::number(*r.newDrops):QString("—"),QString::number(r.delay),QString{}};
   for(int j=0;j<fields.size();++j){auto *item=table->item(i,j);if(!item){item=new QTableWidgetItem;table->setItem(i,j,item);}item->setText(fields[j]);}
   QVariantList values;for(auto v:r.bitrateHistory)values.append(v);table->item(i,10)->setData(Qt::UserRole,values);
  }
 }
public:
 explicit Monitor(QWidget *parent):QDialog(parent){
  setObjectName("aftermarket-output-monitor");setWindowTitle("Production output monitor");setAttribute(Qt::WA_DeleteOnClose);resize(1080,300);
  auto *l=new QVBoxLayout(this);status=new QLabel(this);l->addWidget(status);
  table=new QTableWidget(0,11,this);table->setHorizontalHeaderLabels({"Output","Canvas","Video encoder(s)","Resolution","State","kb/s","Output FPS","Dropped total","New drops","Delay (s)","Bitrate history"});
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setItemDelegateForColumn(10,new Graph(table));table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  table->horizontalHeader()->setSectionResizeMode(10,QHeaderView::Stretch);l->addWidget(table);
  clock.start();timer.setInterval(1000);connect(&timer,&QTimer::timeout,this,[this]{if(isVisible())poll();});timer.start();poll();
 }
 ~Monitor()override{timer.stop();releaseHandles();}
};
}
void showOutputMonitor(QWidget *parent){
 if(!parent)return;
 if(auto *existing=parent->findChild<QDialog*>("aftermarket-output-monitor")){existing->show();existing->raise();return;}
 (new Monitor(parent))->show();
}
}
