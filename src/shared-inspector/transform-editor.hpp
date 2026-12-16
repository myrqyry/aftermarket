#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// Shared inspector transform form, extracted from Unscene. Host owns identity, presets and undo.
#include <obs.h>
#include <QWidget>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QPainter>
#include <QMouseEvent>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QTimer>
#include <QEvent>
#include <QStyleOptionSpinBox>
#include <QStyle>
#include <QJsonDocument>
#include <QJsonArray>
#include <optional>
#include <functional>
#include <utility>
#include <cmath>
namespace loam_inspector {
struct TransformState {
 obs_transform_info info{};
 obs_sceneitem_crop crop{};
 TransformState(){info.scale.x=info.scale.y=1;info.alignment=OBS_ALIGN_LEFT|OBS_ALIGN_TOP;}
 QByteArray encode()const{
  return QJsonDocument(QJsonArray{info.pos.x,info.pos.y,info.scale.x,info.scale.y,info.rot,int(info.alignment),int(info.bounds_type),int(info.bounds_alignment),info.bounds.x,info.bounds.y,info.crop_to_bounds,crop.left,crop.top,crop.right,crop.bottom}).toJson(QJsonDocument::Compact);
 }
 static std::optional<TransformState> decode(const QByteArray&bytes){
  auto doc=QJsonDocument::fromJson(bytes);if(!doc.isArray())return {};
  auto a=doc.array();if(a.size()!=15||!a[10].isBool())return {};
  for(int i=0;i<a.size();++i)if(i!=10&&(!a[i].isDouble()||!std::isfinite(a[i].toDouble())||qAbs(a[i].toDouble())>1e8))return {};
  for(int i:{5,6,7,11,12,13,14})if(a[i].toDouble()!=a[i].toInt())return {};
  auto validAlign=[](int x){return x==0||x==1||x==2||x==4||x==8||x==5||x==6||x==9||x==10;};
  if(!validAlign(a[5].toInt())||!validAlign(a[7].toInt())||a[6].toInt()<0||a[6].toInt()>OBS_BOUNDS_MAX_ONLY||a[8].toDouble()<0||a[9].toDouble()<0)return {};
  for(int i=11;i<15;++i)if(a[i].toInt()<0)return {};
  TransformState t;auto&v=t.info;
  v.pos.x=a[0].toDouble();v.pos.y=a[1].toDouble();v.scale.x=a[2].toDouble();v.scale.y=a[3].toDouble();v.rot=a[4].toDouble();
  v.alignment=a[5].toInt();v.bounds_type=static_cast<obs_bounds_type>(a[6].toInt());v.bounds_alignment=a[7].toInt();v.bounds.x=a[8].toDouble();v.bounds.y=a[9].toDouble();v.crop_to_bounds=a[10].toBool();
  t.crop.left=a[11].toInt();t.crop.top=a[12].toInt();t.crop.right=a[13].toInt();t.crop.bottom=a[14].toInt();return t;
 }
 static TransformState read(obs_sceneitem_t*i){TransformState t;obs_sceneitem_get_info2(i,&t.info);obs_sceneitem_get_crop(i,&t.crop);return t;}
 void apply(obs_sceneitem_t*i)const{obs_sceneitem_defer_update_begin(i);obs_sceneitem_set_info2(i,&info);obs_sceneitem_set_crop(i,&crop);obs_sceneitem_defer_update_end(i);}
};
// Keep the full numeric range and precision without letting the longest
// possible number dictate the minimum width of the entire dock.
template<class Spin> class InspectorNumber:public Spin{
public:
 explicit InspectorNumber(QWidget*p):Spin(p){this->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);}
 QSize minimumSizeHint()const override{
  QStyleOptionSpinBox opt;this->initStyleOption(&opt);
  const auto fm=this->fontMetrics();
  return this->style()->sizeFromContents(QStyle::CT_SpinBox,&opt,QSize(fm.horizontalAdvance("-0.0"),fm.height()),this);
 }
 QSize sizeHint()const override{return minimumSizeHint();}
};
class InspectorDouble:public InspectorNumber<QDoubleSpinBox>{
public:using InspectorNumber::InspectorNumber;
protected:
 QString textFromValue(double value)const override{
  // Only presentation changes: value(), draft precision and input range
  // stay identical to the previous six-decimal editor.
  auto text=QDoubleSpinBox::textFromValue(value);
  const auto decimal=locale().decimalPoint(),zero=locale().zeroDigit();
  if(text.contains(decimal)){while(text.endsWith(zero))text.chop(zero.size());if(text.endsWith(decimal))text.chop(decimal.size());}
  return text;
 }
};
// A single word must not force the form wider than its viewport. Preserve
// the full label and allow the layout to give it a narrower width.
class InspectorLabel : public QLabel {
public:
 explicit InspectorLabel(const QString&text,QWidget*parent):QLabel(text,parent){setWordWrap(true);setToolTip(text);setAccessibleName(text);setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);}
 QSize minimumSizeHint()const override{return QSize(fontMetrics().maxWidth(),fontMetrics().height());}
 int heightForWidth(int width)const override{
  return fontMetrics().boundingRect(QRect(0,0,qMax(1,width),QWIDGETSIZE_MAX),Qt::TextWrapAnywhere,text()).height();
 }
protected:
 void paintEvent(QPaintEvent*)override{
  QPainter p(this);style()->drawItemText(&p,rect(),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextWrapAnywhere,palette(),isEnabled(),text(),QPalette::WindowText);
 }
 void mouseReleaseEvent(QMouseEvent*event)override{
  if(auto*button=qobject_cast<QCheckBox*>(buddy());button&&button->isEnabled()&&event->button()==Qt::LeftButton&&rect().contains(event->position().toPoint())){button->click();event->accept();return;}
  QLabel::mouseReleaseEvent(event);
 }
};
// The checkbox indicator remains native; its caption is separately wrapped
// so a large native font cannot impose a single-line minimum on the form.
class InspectorCheckBox : public QCheckBox {
public:
 explicit InspectorCheckBox(QWidget*parent):QCheckBox(parent){setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);}
};
class TransformEditor : public QWidget {
 QWidget *form;
 QScrollArea *scroll;
 QWidget *viewport=nullptr;
 QList<QBoxLayout*> numericPairs;
 bool reflowPending=false;
 QDoubleSpinBox *posX,*posY,*scaleX,*scaleY,*rot,*boundsX,*boundsY;
 QSpinBox *left,*top,*right,*bottom;
 QComboBox *align,*boundsType,*boundsAlign;
 QCheckBox *cropBounds;
 TransformState base,displayBase,exactDraft;
 bool loading=false,locked=false,valid=false;
 void controls(const TransformState&t){
  loading=true;
  posX->setValue(t.info.pos.x);posY->setValue(t.info.pos.y);scaleX->setValue(t.info.scale.x);scaleY->setValue(t.info.scale.y);rot->setValue(t.info.rot);
  align->setCurrentIndex(align->findData(int(t.info.alignment)));boundsType->setCurrentIndex(boundsType->findData(int(t.info.bounds_type)));boundsAlign->setCurrentIndex(boundsAlign->findData(int(t.info.bounds_alignment)));
  boundsX->setValue(t.info.bounds.x);boundsY->setValue(t.info.bounds.y);cropBounds->setChecked(t.info.crop_to_bounds);left->setValue(t.crop.left);top->setValue(t.crop.top);right->setValue(t.crop.right);bottom->setValue(t.crop.bottom);
  loading=false;updateActions();
 }
 void updateActions(){
  if(loading)return;
  auto*f=static_cast<QFormLayout*>(form->layout());
  const bool bounded=boundsType->currentData().toInt()!=OBS_BOUNDS_NONE;
  for(auto*w:{boundsX->parentWidget(),static_cast<QWidget*>(boundsAlign),static_cast<QWidget*>(cropBounds)})
   if(f->isRowVisible(w)!=bounded)f->setRowVisible(w,bounded);
  form->setEnabled(valid&&!locked);
  if(onChanged)onChanged();
 }
 QDoubleSpinBox*number(const QString&name,double minimum=-1e8){
  auto*b=new InspectorDouble(form);b->setObjectName(name);b->setDecimals(6);b->setRange(minimum,1e8);b->setKeyboardTracking(true);connect(b,&QDoubleSpinBox::valueChanged,this,[this]{updateActions();});return b;
 }
 QSpinBox*crop(){auto*b=new InspectorNumber<QSpinBox>(form);b->setRange(0,100000000);b->setKeyboardTracking(true);connect(b,&QSpinBox::valueChanged,this,[this]{updateActions();});return b;}
 static void compactCombo(QComboBox*b){
  b->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);b->setMinimumContentsLength(4);b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
  auto update=[b]{b->setToolTip(b->currentText());};QObject::connect(b,&QComboBox::currentTextChanged,b,update);update();
 }
 static void describe(QWidget*w,const QString&name){w->setAccessibleName(name);w->setToolTip(name);}
 QComboBox*alignment(){
  auto*b=new QComboBox(form);
  for(auto p:QList<QPair<QString,int>>{{"Top left",5},{"Top",4},{"Top right",6},{"Left",1},{"Center",0},{"Right",2},{"Bottom left",9},{"Bottom",8},{"Bottom right",10}})b->addItem(p.first,p.second);
  compactCombo(b);connect(b,&QComboBox::currentIndexChanged,this,[this]{updateActions();});return b;
 }
 QWidget*pair(QWidget*a,QWidget*b){
  auto*w=new QWidget;auto*l=new QHBoxLayout(w);l->setContentsMargins(0,0,0,0);l->setSpacing(3);l->addWidget(a,1);l->addWidget(b,1);numericPairs.append(l);return w;
 }
 void reflow(){
  auto*f=static_cast<QFormLayout*>(form->layout());
  const int available=scroll->viewport()->width()-f->contentsMargins().left()-f->contentsMargins().right();
  if(available<=0)return;
  // Switch paired controls to a vertical layout if the real native font
  // and style make a horizontal pair wider than the entire viewport.
  for(auto*l:numericPairs){
   const int need=l->itemAt(0)->minimumSize().width()+l->spacing()+l->itemAt(1)->minimumSize().width();
   const auto direction=need>available?QBoxLayout::TopToBottom:QBoxLayout::LeftToRight;
   if(l->direction()!=direction)l->setDirection(direction);
  }
 }
 void scheduleReflow(){
  if(reflowPending)return;
  reflowPending=true;
  QTimer::singleShot(0,this,[this]{reflowPending=false;reflow();});
 }
protected:
 bool eventFilter(QObject*object,QEvent*event)override{
  if((object==viewport&&event->type()==QEvent::Resize)||
     (object==form&&(event->type()==QEvent::FontChange||event->type()==QEvent::StyleChange||event->type()==QEvent::LayoutRequest)))scheduleReflow();
  return QWidget::eventFilter(object,event);
 }

public:
 std::function<void()> onChanged;
 explicit TransformEditor(QWidget*parent=nullptr):QWidget(parent){
  auto*tl=new QVBoxLayout(this);tl->setContentsMargins(0,0,0,0);
  auto*area=scroll=new QScrollArea(this);area->setObjectName("transformScroll");area->setWidgetResizable(true);area->setFrameShape(QFrame::NoFrame);form=new QWidget;auto*f=new QFormLayout(form);f->setContentsMargins(2,2,2,2);f->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);f->setRowWrapPolicy(QFormLayout::WrapLongRows);
  posX=number("positionX");posY=number("positionY");scaleX=number("scaleX");scaleY=number("scaleY");rot=number("rotation");
  boundsX=number("boundsX",0);boundsY=number("boundsY",0);left=crop();top=crop();right=crop();bottom=crop();align=alignment();boundsAlign=alignment();
  boundsType=new QComboBox(form);boundsType->setObjectName("boundsType");for(auto s:{"None","Stretch","Scale inner","Scale outer","Scale to width","Scale to height","Maximum size"})boundsType->addItem(s,boundsType->count());
  connect(boundsType,&QComboBox::currentIndexChanged,this,[this]{updateActions();});cropBounds=new InspectorCheckBox(form);connect(cropBounds,&QCheckBox::toggled,this,[this]{updateActions();});
  compactCombo(boundsType);
  describe(posX,"Position X");describe(posY,"Position Y");describe(scaleX,"Scale X");describe(scaleY,"Scale Y");
  describe(rot,"Rotation in degrees");describe(align,"Item alignment");describe(boundsType,"Bounding box type");
  describe(boundsX,"Bounds width");describe(boundsY,"Bounds height");describe(boundsAlign,"Bounds alignment");describe(cropBounds,"Crop to bounds");
  describe(left,"Crop left");describe(top,"Crop top");describe(right,"Crop right");describe(bottom,"Crop bottom");
  auto add=[&](const QString&text,QWidget*field){auto*label=new InspectorLabel(text,form);label->setBuddy(field);f->addRow(label,field);};
  add("Position X/Y",pair(posX,posY));add("Scale X/Y",pair(scaleX,scaleY));add("Rotation",rot);add("Alignment",align);add("Bounds",boundsType);add("Size W/H",pair(boundsX,boundsY));add("Bounds align",boundsAlign);add("Crop to bounds",cropBounds);add("Crop L/T",pair(left,top));add("Crop R/B",pair(right,bottom));
  area->setWidget(form);area->setMinimumHeight(84);tl->addWidget(area,1);
  viewport=area->viewport();form->installEventFilter(this);viewport->installEventFilter(this);
  updateActions();
 }
 TransformState original()const{return base;}
 TransformState rawDraft()const{
  TransformState t=base;auto&v=t.info;v.pos.x=posX->value();v.pos.y=posY->value();v.scale.x=scaleX->value();v.scale.y=scaleY->value();v.rot=rot->value();
  v.alignment=align->currentData().toInt();v.bounds_type=static_cast<obs_bounds_type>(boundsType->currentData().toInt());v.bounds_alignment=boundsAlign->currentData().toInt();v.bounds.x=boundsX->value();v.bounds.y=boundsY->value();v.crop_to_bounds=cropBounds->isChecked();t.crop.left=left->value();t.crop.top=top->value();t.crop.right=right->value();t.crop.bottom=bottom->value();return t;
 }
 TransformState draft()const{
  auto raw=QJsonDocument::fromJson(rawDraft().encode()).array();
  auto display=QJsonDocument::fromJson(displayBase.encode()).array();
  auto exact=QJsonDocument::fromJson(exactDraft.encode()).array();
  for(int i=0;i<raw.size();++i)if(raw[i]==display[i])raw[i]=exact[i];
  return TransformState::decode(QJsonDocument(raw).toJson(QJsonDocument::Compact)).value_or(rawDraft());
 }
 bool dirty()const{return valid&&draft().encode()!=base.encode();}
 void load(const TransformState&t,bool isLocked){
  valid=true;locked=isLocked;auto notify=std::move(onChanged);controls(t);base=t;exactDraft=t;displayBase=rawDraft();onChanged=std::move(notify);updateActions();
 }
 void setDraft(const TransformState&t){auto notify=std::move(onChanged);controls(t);exactDraft=t;displayBase=rawDraft();onChanged=std::move(notify);updateActions();}
 void setLocked(bool value){if(locked!=value){locked=value;updateActions();}}
 void invalidate(){valid=false;updateActions();}
 bool available()const{return valid&&!locked;}
};
} // namespace loam_inspector
