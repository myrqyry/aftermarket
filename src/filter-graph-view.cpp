#include "filter-graph-view.h"
#include "inspector-edits.h"
#include "compact-action-button.h"
#include <obs-frontend-api.h>
#include <obs.hpp>
#include <graphics/graphics.h>
#include <graphics/vec4.h>
#include <QShowEvent>
#include <QImage>
#include <QPixmap>
#include <atomic>
#include <QContextMenuEvent>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QMenu>
#include <QGraphicsScene>
#include <QGraphicsProxyWidget>
#include <QStyleOptionGraphicsItem>

#include <QGraphicsPathItem>
#include <QGraphicsEllipseItem>
#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QHideEvent>
#include <QJsonDocument>
#include <QJsonArray>
#include <QGraphicsRectItem>
#include <QColorDialog>
#include <QInputDialog>
#include <QFileDialog>
#include <QFontDialog>
#include <QFileInfo>
#include <QDir>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QCheckBox>
#include <QSpinBox>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QComboBox>
#include <QStandardItemModel>
#include <QApplication>
#include <QTimer>
#include <QStyle>
#include <QEvent>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <cmath>
#include <algorithm>
namespace augment {
namespace {
constexpr qreal regularCardWidth=278,compactCardWidth=220,margin=18,gap=38;
// Below roughly 90% fit scale, narrow hosts reflow to compact-width cards
// instead of shrinking the regular layout further.
constexpr qreal compactWidthThreshold=(regularCardWidth+2*margin)*.9;
constexpr int propertyGap=5,compactLabelWidth=76,minSliderWidth=80,minNumericWidth=88;
QLabel* plain(const QString&value,QWidget*parent){
 auto*w=new QLabel(value,parent);w->setTextFormat(Qt::PlainText);w->setWordWrap(true);return w;
}
QString controlName(const QString&id,const QString&key){return "aftermarket-graph-"+id+"-"+key;}
bool modalValue(const FilterGraphProperty &p){
 return p.kind==OBS_PROPERTY_COLOR||p.kind==OBS_PROPERTY_COLOR_ALPHA||
        p.kind==OBS_PROPERTY_PATH||p.kind==OBS_PROPERTY_FONT||
        (p.kind==OBS_PROPERTY_TEXT&&p.multiline);
}
// All rendered value controls have a same-schema synchronization path.
bool inlineValue(const FilterGraphProperty &p){
 return p.kind==OBS_PROPERTY_BOOL||p.kind==OBS_PROPERTY_INT||p.kind==OBS_PROPERTY_FLOAT||
        p.kind==OBS_PROPERTY_LIST||p.kind==OBS_PROPERTY_TEXT||p.kind==OBS_PROPERTY_BUTTON||modalValue(p);
}
QColor graphColor(const QVariant &value,bool alpha){
 struct vec4 components;
 vec4_from_rgba(&components,uint32_t(value.toLongLong()));
 auto channel=[](float v){return std::clamp(int(std::lround(v*255.f)),0,255);};
 return QColor(channel(components.x),channel(components.y),channel(components.z),alpha?channel(components.w):255);
}
QVariant graphPackedColor(const QColor &color,bool alpha){
 struct vec4 components;
 vec4_set(&components,float(color.redF()),float(color.greenF()),float(color.blueF()),alpha?float(color.alphaF()):1.f);
 return QVariant::fromValue<qlonglong>(qlonglong(vec4_to_rgba(&components)));
}
QFont graphFont(const QVariant &value){
 const auto m=value.toMap();QFont font;
 if(!m.value("face").toString().isEmpty())font.setFamily(m.value("face").toString());
 font.setStyleName(m.value("style").toString());if(m.value("size").toInt()>0)font.setPointSize(m.value("size").toInt());
 const int flags=m.value("flags").toInt();
 font.setBold(flags&OBS_FONT_BOLD);font.setItalic(flags&OBS_FONT_ITALIC);font.setUnderline(flags&OBS_FONT_UNDERLINE);font.setStrikeOut(flags&OBS_FONT_STRIKEOUT);
 return font;
}
void syncModalButton(QPushButton *button,const FilterGraphProperty &p){
 if(p.kind==OBS_PROPERTY_COLOR||p.kind==OBS_PROPERTY_COLOR_ALPHA){
  const bool alpha=p.kind==OBS_PROPERTY_COLOR_ALPHA;
  const auto color=graphColor(p.value,alpha);
  button->setText(color.name(alpha?QColor::HexArgb:QColor::HexRgb).toUpper());
  QPixmap chip(18,18);chip.fill(Qt::transparent);
  {QPainter paint(&chip);for(int y=0;y<18;y+=6)for(int x=0;x<18;x+=6)paint.fillRect(x,y,6,6,((x+y)/6)%2?Qt::gray:Qt::white);paint.fillRect(chip.rect(),color);}
  button->setIcon(QIcon(chip));
 }else if(p.kind==OBS_PROPERTY_PATH){
  const auto current=p.value.toString();
  button->setText(current.isEmpty()?"Browse…":QFileInfo(current).fileName());
 }else if(p.kind==OBS_PROPERTY_FONT){
  const auto font=graphFont(p.value);
  button->setText(p.value.toMap().isEmpty()?"Choose font…":QString("%1 %2").arg(font.family()).arg(font.pointSize()));
 }else if(p.kind==OBS_PROPERTY_TEXT&&p.multiline){
  const auto current=p.value.toString().simplified();
  auto preview=current.left(28);if(current.size()>28)preview+="…";
  button->setText(preview.isEmpty()?"Edit text…":preview);
 }
}
QString compactPropertyValue(const FilterGraphProperty &p){
 if(!p.enabled)return {};
 switch(p.kind){
 case OBS_PROPERTY_BOOL:return p.value.toBool()?"On":"Off";
 case OBS_PROPERTY_INT:return QString::number(p.value.toInt())+p.suffix;
 case OBS_PROPERTY_FLOAT:return QString::number(p.value.toDouble(),'g',4)+p.suffix;
 case OBS_PROPERTY_LIST:for(const auto&choice:p.choices)if(choice.value==p.value)return choice.label;return {};
 case OBS_PROPERTY_TEXT:return p.multiline?QString{}:p.value.toString().simplified().left(18);
 default:return {};
 }
}
QString settingsSummary(const FilterGraphSettings &model){
 QStringList parts;int count=0;
 for(const auto&p:model.properties){
  if(count>=3)break;
  const auto value=compactPropertyValue(p);if(value.isEmpty())continue;
  auto label=p.label.simplified();if(label.isEmpty())label=p.key;
  if(label.size()>18)label=label.left(17)+"…";
  auto text=value;if(text.size()>22)text=text.left(21)+"…";
  parts.append(label+": "+text);++count;
 }
 if(parts.isEmpty()&&!model.properties.isEmpty())return QString("%1 settings").arg(model.properties.size());
 return parts.join(" · ");
}
bool sameSchema(const FilterGraphProperty &a,const FilterGraphProperty &b){
 if(a.key!=b.key||a.label!=b.label||a.group!=b.group||a.tooltip!=b.tooltip||
    a.suffix!=b.suffix||a.kind!=b.kind||a.pathType!=b.pathType||a.pathFilter!=b.pathFilter||
    a.pathDefault!=b.pathDefault||a.multiline!=b.multiline||a.slider!=b.slider||a.enabled!=b.enabled||
    a.min!=b.min||a.max!=b.max||a.step!=b.step||a.choices.size()!=b.choices.size())return false;
 for(int i=0;i<a.choices.size();++i){
  const auto &x=a.choices[i],&y=b.choices[i];
  if(x.label!=y.label||x.value!=y.value||x.enabled!=y.enabled)return false;
 }
 return true;
}
// Bound native step mapping to Qt's integer slider and practical pixel precision.
int sliderSteps(const FilterGraphProperty &p){
 if(!p.slider||p.step<=0||p.max<=p.min)return 0;
 const double count=(p.max-p.min)/p.step;
 if(!std::isfinite(count)||count>1000000)return 0;
 return std::max(1,int(std::ceil(count-1e-8)));
}
int sliderIndex(const FilterGraphProperty &p,double value){
 const int steps=sliderSteps(p);
 if(!std::isfinite(value)||steps<=0)return 0;
 if(value>=p.max)return steps;
 return int(std::clamp(std::round((value-p.min)/p.step),0.,double(steps)));
}
QVariant sliderValue(const FilterGraphProperty &p,int position){
 const double value=std::clamp(p.min+position*p.step,p.min,p.max);
 return p.kind==OBS_PROPERTY_INT?QVariant(int(std::llround(value))):QVariant(value);
}
QSlider* linkedSlider(QWidget*field){
 if(!field||!field->parentWidget())return nullptr;
 const auto name=field->property("amGraphSliderName").toString();
 return name.isEmpty()?nullptr:field->parentWidget()->findChild<QSlider*>(name);
}
bool matchesInlineWidget(QWidget *field,const FilterGraphProperty &p){
 if(!field||bool(linkedSlider(field))!=bool(sliderSteps(p)))return false;
 if(modalValue(p)||p.kind==OBS_PROPERTY_BUTTON)return qobject_cast<QPushButton*>(field)!=nullptr;
 switch(p.kind){
 case OBS_PROPERTY_BOOL:return qobject_cast<QCheckBox*>(field)!=nullptr;
 case OBS_PROPERTY_INT:return qobject_cast<QSpinBox*>(field)!=nullptr;
 case OBS_PROPERTY_FLOAT:return qobject_cast<QDoubleSpinBox*>(field)!=nullptr;
 case OBS_PROPERTY_LIST:return qobject_cast<QComboBox*>(field)!=nullptr;
 case OBS_PROPERTY_TEXT:return !p.multiline&&qobject_cast<QLineEdit*>(field)!=nullptr;
 default:return false;
 }
}
void rememberValue(QWidget *field,const QVariant &value){
 // Store the displayed value: native settings may exceed the spinbox's
 // precision or range, and an untouched editor must not write it back.
 QVariant displayed=value;
 if(auto*c=qobject_cast<QSpinBox*>(field))displayed=c->value();
 else if(auto*c=qobject_cast<QDoubleSpinBox*>(field))displayed=c->value();
 else if(auto*c=qobject_cast<QLineEdit*>(field))displayed=c->text();
 field->setProperty("aftermarket-graph-value",displayed);
}
void syncInlineWidget(QWidget *field,const FilterGraphProperty &p){
 const QSignalBlocker block(field);
 if(modalValue(p)){
  if(field->property("aftermarket-graph-value")!=p.value)syncModalButton(static_cast<QPushButton*>(field),p);
 }
 else if(auto*c=qobject_cast<QCheckBox*>(field)){if(c->isChecked()!=p.value.toBool())c->setChecked(p.value.toBool());}
 else if(auto*c=qobject_cast<QSpinBox*>(field)){if(c->value()!=p.value.toInt())c->setValue(p.value.toInt());}
 else if(auto*c=qobject_cast<QDoubleSpinBox*>(field)){if(c->value()!=p.value.toDouble())c->setValue(p.value.toDouble());}
 else if(auto*c=qobject_cast<QComboBox*>(field)){const auto index=c->findData(p.value);if(c->currentIndex()!=index)c->setCurrentIndex(index);}
 else if(auto*c=qobject_cast<QLineEdit*>(field)){if(c->text()!=p.value.toString())c->setText(p.value.toString());}
 rememberValue(field,p.value);
 if(auto*slider=linkedSlider(field)){const QSignalBlocker sb(slider);slider->setValue(sliderIndex(p,field->property("aftermarket-graph-value").toDouble()));}
}
QColor mix(const QColor&a,const QColor&b,qreal amount){
 return QColor::fromRgbF(a.redF()*(1-amount)+b.redF()*amount,
  a.greenF()*(1-amount)+b.greenF()*amount,a.blueF()*(1-amount)+b.blueF()*amount);
}
QColor socketColor(const QPalette&palette,uint32_t media){
 // Media hues stay distinguishable even when Highlight and Link coincide.
 const bool light=palette.color(QPalette::Window).lightness()>140;
 if(media==OBS_SOURCE_VIDEO)return QColor::fromHslF(.54,.65,light?.36:.65);
 if(media==OBS_SOURCE_AUDIO)return QColor::fromHslF(.105,.76,light?.34:.67);
 if(media==FilterGraphControlSignal)return QColor::fromHslF(.76,.60,light?.40:.73);
 return palette.color(QPalette::Text);
}
class NodeCard final:public QFrame {
public:
 explicit NodeCard(qreal width,uint32_t media=0,bool enabled=true):media_(media){
  setObjectName("aftermarket-graph-node");
  setProperty("amGraphSelected",false);setProperty("amGraphBypassed",!enabled);
  setFrameShape(QFrame::NoFrame);setAutoFillBackground(false);
  setAttribute(Qt::WA_TranslucentBackground);setAttribute(Qt::WA_NoSystemBackground);
  setFixedWidth(int(width));
 }
 void setAccent(const QColor&color){setProperty("amGraphColor",color);update();}
 void select(bool value){
  if(property("amGraphSelected").toBool()==value)return;
  setProperty("amGraphSelected",value);update();
 }
protected:
 void paintEvent(QPaintEvent*)override{
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
  const auto pal=palette();
  // Lift cards away from the canvas in both dark and light palettes,
  // without replacing custom accents or compromising control text.
  const auto canvas=mix(pal.color(QPalette::Window),pal.color(QPalette::Base),.35);
  const auto ink=pal.color(QPalette::Text);
  const auto base=mix(canvas,ink,.16);
  const auto edge=mix(base,ink,.38);
  const bool selected=property("amGraphSelected").toBool(),bypassed=property("amGraphBypassed").toBool();
  const auto custom=property("amGraphColor").value<QColor>();
  const QColor accent=custom.isValid()?custom:socketColor(pal,media_&OBS_SOURCE_VIDEO?OBS_SOURCE_VIDEO:media_&OBS_SOURCE_AUDIO?OBS_SOURCE_AUDIO:0);
  const QColor header=mix(base,accent,custom.isValid()?(bypassed?.25:.48):(bypassed?.20:.36));
  QRectF bounds=QRectF(rect()).adjusted(.8,.8,-.8,-.8);
  QPainterPath shape;shape.addRoundedRect(bounds,9,9);
  p.fillPath(shape,base);p.save();p.setClipPath(shape);
  auto*bar=findChild<QWidget*>("aftermarket-graph-node-header",Qt::FindDirectChildrenOnly);
  if(bar){
   const qreal bottom=bar->geometry().bottom()+2;
   p.fillRect(QRectF(0,0,width(),bottom),header);
   p.fillRect(QRectF(0,0,4,bottom),accent);
   p.setPen(QPen(mix(header,ink,.28),1.5));p.drawLine(QPointF(0,bottom),QPointF(width(),bottom));
  }
  p.restore();
  p.setPen(QPen(selected?pal.color(QPalette::Highlight):edge,selected?2.5:1.6));p.setBrush(Qt::NoBrush);p.drawPath(shape);
 }
private:
 uint32_t media_;
};
NodeCard* card(qreal width,uint32_t media=0,bool enabled=true){return new NodeCard(width,media,enabled);}
// Draw small control glyphs as paths, not theme raster assets. The original
// Qt controls still own input, focus, size hints and native subcontrol geometry.
void graphChevron(QPainter&p,QRectF r,Qt::ArrowType direction,const QColor&color){
 if(r.isEmpty())return;
 p.save();p.setRenderHint(QPainter::Antialiasing);
 p.translate(r.center());if(direction==Qt::UpArrow)p.rotate(180);
 else if(direction==Qt::RightArrow)p.rotate(-90);else if(direction==Qt::LeftArrow)p.rotate(90);
 const qreal half=std::clamp(std::min(r.width(),r.height())*.28,2.,4.);
 QPainterPath path;path.moveTo(-half,-half*.5);path.lineTo(0,half*.5);path.lineTo(half,-half*.5);
 p.setPen(QPen(color,1.35,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);p.drawPath(path);p.restore();
}
QColor glyphColor(const QWidget*w,bool enabled){
 return w->palette().color(enabled&&w->isEnabled()?QPalette::Active:QPalette::Disabled,QPalette::Text);
}
template<class Base> class GraphSpin final:public Base{
public:
 explicit GraphSpin(QWidget*w):Base(w){}
protected:
 void paintEvent(QPaintEvent*e)override{
  Base::paintEvent(e);
  QStyleOptionSpinBox option;this->initStyleOption(&option);
  if(option.buttonSymbols==QAbstractSpinBox::NoButtons)return;
  QPainter p(this);
  for(auto up:{true,false}){
   auto sub=up?QStyle::SC_SpinBoxUp:QStyle::SC_SpinBoxDown;
   auto rect=this->style()->subControlRect(QStyle::CC_SpinBox,&option,sub,this);
   graphChevron(p,rect,up?Qt::UpArrow:Qt::DownArrow,glyphColor(this,option.stepEnabled.testFlag(up?QAbstractSpinBox::StepUpEnabled:QAbstractSpinBox::StepDownEnabled)));
  }
 }
};
class GraphCombo final:public QComboBox{
public: using QComboBox::QComboBox;
protected:
 void paintEvent(QPaintEvent*e)override{
  QComboBox::paintEvent(e);QStyleOptionComboBox option;initStyleOption(&option);
  QPainter p(this);graphChevron(p,style()->subControlRect(QStyle::CC_ComboBox,&option,QStyle::SC_ComboBoxArrow,this),Qt::DownArrow,glyphColor(this,true));
 }
};
class GraphCheck final:public QCheckBox{
public: explicit GraphCheck(QWidget*w):QCheckBox(w){
 setStyleSheet("QCheckBox::indicator { image: none; background: transparent; border: none; width: 14px; height: 14px; }");
 }
protected:
 void paintEvent(QPaintEvent*e)override{
  QCheckBox::paintEvent(e);QStyleOptionButton option;initStyleOption(&option);
  const auto r=QRectF(style()->subElementRect(QStyle::SE_CheckBoxIndicator,&option,this)).adjusted(1.5,1.5,-1.5,-1.5);
  if(r.isEmpty())return;
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
  const auto color=glyphColor(this,true);
  const auto edge=mix(palette().color(QPalette::Window),color,.65);
  p.setPen(QPen(edge,1.1));p.setBrush(Qt::NoBrush);p.drawRoundedRect(r,2.2,2.2);
  if(checkState()!=Qt::Unchecked){
   QPainterPath path;const qreal x=r.left(),y=r.top(),w=r.width(),h=r.height();
   if(checkState()==Qt::PartiallyChecked){path.moveTo(x+w*.22,y+h*.5);path.lineTo(x+w*.78,y+h*.5);}
   else{path.moveTo(x+w*.20,y+h*.51);path.lineTo(x+w*.43,y+h*.73);path.lineTo(x+w*.80,y+h*.28);}
   p.setPen(QPen(color,1.45,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.drawPath(path);
  }
 }
};
class GraphFold final:public QToolButton{
public: using QToolButton::QToolButton;
protected:
 void paintEvent(QPaintEvent*)override{
  QStyleOptionToolButton option;initStyleOption(&option);
  const auto direction=option.arrowType;option.arrowType=Qt::NoArrow;option.features.setFlag(QStyleOptionToolButton::Arrow,false);
  QPainter p(this);style()->drawComplexControl(QStyle::CC_ToolButton,&option,&p,this);
  graphChevron(p,rect(),direction,glyphColor(this,true));
 }
};
QGraphicsProxyWidget* addNodeProxy(QGraphicsScene*scene,QWidget*w){
 auto*proxy=scene->addWidget(w);
 proxy->setCacheMode(QGraphicsItem::NoCache);
 proxy->setFlag(QGraphicsItem::ItemUsesExtendedStyleOption);
 return proxy;
}
QWidget* nodeHeader(QWidget*w,QVBoxLayout*root){
 auto*header=new QWidget(w);header->setObjectName("aftermarket-graph-node-header");
 header->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);header->setMinimumHeight(28);
 root->addWidget(header);return header;
}
void titleStyle(QPushButton*title,const QPalette&pal){
 title->setAutoDefault(false);
 auto font=title->font();font.setBold(true);title->setFont(font);
 title->setStyleSheet(QString("QPushButton { background: transparent; border: none; color: %1; text-align: left; padding: 3px 2px; min-height: 18px; } QPushButton:hover { color: %2; } QPushButton:focus { border: 1px solid %2; border-radius: 4px; }").arg(pal.color(QPalette::WindowText).name(),pal.color(QPalette::Highlight).name()));
}
QWidget* ioRow(QWidget*w,uint32_t media,bool input,bool output){
 auto*row=new QWidget(w);row->setObjectName("aftermarket-graph-io-"+QString::number(media));
 auto*l=new QHBoxLayout(row);l->setContentsMargins(3,0,3,0);l->setSpacing(2);
 const QString label=media==OBS_SOURCE_VIDEO?"Video":media==OBS_SOURCE_AUDIO?"Audio":"Chain";
 auto make=[&](QString text){auto*labelWidget=plain(text,row);auto font=labelWidget->font();if(font.pointSizeF()>8)font.setPointSizeF(font.pointSizeF()-.5);labelWidget->setFont(font);labelWidget->setForegroundRole(QPalette::WindowText);return labelWidget;};
 if(input)l->addWidget(make(label+" in"));l->addStretch();if(output)l->addWidget(make(label+" out"));return row;
}
void applyCardPalette(QWidget*w,const QPalette&pal){
 w->setPalette(pal);
 // OBS themes can supply explicit QSS text colors; keep these painted
 // surfaces and their labels on the same palette even during live changes.
 w->setStyleSheet(QString("QLabel { color: %1; background: transparent; } QCheckBox { color: %1; }").arg(pal.color(QPalette::WindowText).name()));
}
void addIoRows(QWidget*w,QVBoxLayout*l,uint32_t media,bool input,bool output,bool horizontal){
 if(!horizontal)return;
 if(media&OBS_SOURCE_VIDEO)l->addWidget(ioRow(w,OBS_SOURCE_VIDEO,input,output));
 if(media&OBS_SOURCE_AUDIO)l->addWidget(ioRow(w,OBS_SOURCE_AUDIO,input,output));
 if(!(media&(OBS_SOURCE_VIDEO|OBS_SOURCE_AUDIO)))l->addWidget(ioRow(w,0,input,output));
}
QPen linkPen(QColor color,bool dashed=false,qreal width=2.4){
 QPen p(color,width,dashed?Qt::DashLine:Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);return p;
}
QPainterPath linkCurve(QPointF a,QPointF b,QPointF out,QPointF in){
 const qreal extent=std::clamp(QLineF(a,b).length()*.42,24.0,120.0);
 QPainterPath path(a);path.cubicTo(a+out*extent,b+in*extent,b);return path;
}
}
// Draw only bounded graph geometry; never render proxy widgets or OBS frames.
class FilterGraphView::MiniMap final:public QWidget {
public:
 explicit MiniMap(FilterGraphView*view):QWidget(view->viewport()),view_(view){
  setObjectName("aftermarket-graph-minimap");setAccessibleName("Graph minimap");
  setToolTip("Click or drag to navigate the graph");setCursor(Qt::OpenHandCursor);
  setFocusPolicy(Qt::NoFocus);setFixedSize(166,112);hide();
 }
protected:
 void paintEvent(QPaintEvent*)override{
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
  const auto pal=view_->palette();const auto bg=mix(pal.color(QPalette::Window),pal.color(QPalette::Base),.2);
  const auto fg=pal.color(QPalette::WindowText),accent=pal.color(QPalette::Highlight);
  p.setPen(QPen(mix(bg,fg,.24),1));p.setBrush(bg);p.drawRoundedRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5),8,8);
  p.setPen(fg);p.drawText(QRectF(8,3,width()-16,18),Qt::AlignVCenter|Qt::AlignLeft,
   QString("Overview · %1%").arg(qRound(view_->transform().m11()*100)));
  const auto scene=view_->scene()->sceneRect(),area=mapArea();
  if(scene.isEmpty()||area.isEmpty())return;
  p.save();p.setClipRect(area);
  p.fillRect(area,mix(bg,pal.color(QPalette::Base),.6));
  auto draw=[&](const QRectF&r,QColor color){
   auto miniature=project(r,scene,area);
   if(miniature.width()<1)miniature.setWidth(1);
   if(miniature.height()<1)miniature.setHeight(1);
   p.setPen(Qt::NoPen);p.setBrush(color);p.drawRoundedRect(miniature,1,1);
  };
  for(const auto&r:view_->anchors_)draw(r,mix(bg,fg,.35));
  for(const auto&id:{QString("@source"),QString("@output")})if(view_->bounds_.contains(id))draw(view_->bounds_.value(id),mix(bg,fg,.35));
  for(const auto&r:view_->rows_)if(view_->bounds_.contains(r.id)){
   auto c=r.id==view_->selected_?accent:socketColor(pal,r.media&OBS_SOURCE_VIDEO?OBS_SOURCE_VIDEO:r.media&OBS_SOURCE_AUDIO?OBS_SOURCE_AUDIO:0);
   if(r.id!=view_->selected_&&view_->nodeColors_.contains(r.id))c=view_->nodeColors_.value(r.id);
   if(!r.enabled)c=mix(bg,c,.45);
   draw(view_->bounds_.value(r.id),c);
  }
  const auto visible=view_->mapToScene(view_->viewport()->rect()).boundingRect().intersected(scene);
  if(!visible.isEmpty()){
   auto outline=project(visible,scene,area);auto tint=accent;tint.setAlpha(36);
   p.setPen(QPen(accent,1.5));p.setBrush(tint);p.drawRect(outline.adjusted(.5,.5,-.5,-.5));
  }
  p.restore();
 }
 void mousePressEvent(QMouseEvent*e)override{
  if(e->button()!=Qt::LeftButton){e->ignore();return;}
  if(!mapArea().contains(e->position())){e->accept();return;}
  dragging_=true;setCursor(Qt::ClosedHandCursor);navigate(e->position());e->accept();
 }
 void mouseMoveEvent(QMouseEvent*e)override{if(dragging_){navigate(e->position());e->accept();}else e->ignore();}
 void mouseReleaseEvent(QMouseEvent*e)override{if(e->button()==Qt::LeftButton&&dragging_){navigate(e->position());dragging_=false;setCursor(Qt::OpenHandCursor);e->accept();}else e->ignore();}
 void hideEvent(QHideEvent*e)override{dragging_=false;setCursor(Qt::OpenHandCursor);QWidget::hideEvent(e);}
private:
 FilterGraphView*view_;bool dragging_=false;
 QRectF mapArea()const{
  const auto s=view_->scene()->sceneRect();
  const QRectF available(8,24,width()-16,height()-32);
  if(s.isEmpty()||available.isEmpty())return {};
  const auto scale=std::min(available.width()/s.width(),available.height()/s.height());
  const QSizeF size(s.width()*scale,s.height()*scale);
  return QRectF(available.center()-QPointF(size.width()/2,size.height()/2),size);
 }
 static QRectF project(const QRectF&r,const QRectF&scene,const QRectF&area){
  const auto scale=area.width()/scene.width();
  return QRectF(area.topLeft()+(r.topLeft()-scene.topLeft())*scale,r.size()*scale);
 }
 void navigate(QPointF p){
  const auto s=view_->scene()->sceneRect(),a=mapArea();if(a.isEmpty()||s.isEmpty())return;
  const qreal x=std::clamp((p.x()-a.left())/a.width(),0.0,1.0);
  const qreal y=std::clamp((p.y()-a.top())/a.height(),0.0,1.0);
  view_->cancelDrag();view_->autoFit_=false;
  view_->centerOn(s.left()+x*s.width(),s.top()+y*s.height());update();
 }
};
void FilterGraphView::toggleMinimap(){minimapEnabled_=!minimapEnabled_;updateMinimap();if(minimapChanged)minimapChanged(minimapEnabled_);}
void FilterGraphView::updateMinimap(){
 if(zoomChanged)zoomChanged(transform().m11());
 if(!minimap_)return;
 const bool show=minimapEnabled_&&!owner_.isEmpty()&&viewport()->width()>=460&&viewport()->height()>=250;
 minimap_->move(std::max(0,viewport()->width()-minimap_->width()-10),std::max(0,viewport()->height()-minimap_->height()-10));
 minimap_->setVisible(show);if(show){minimap_->raise();minimap_->update();}
}
// Optional source-local, post-filter monitor. No additional showing/active
// reference, no capture on audio-only sources or while OBS outputs run.
// Reuse one small graphics workspace; GUI polling owns all resource lifetime.
class FilterGraphView::OutputPreview {
public:
 explicit OutputPreview(FilterGraphView *view):view_(view){
  timer_.setInterval(250);
  QObject::connect(&timer_,&QTimer::timeout,view_,[this]{tick();});
  obs_frontend_add_event_callback(frontend,this);
 }
 ~OutputPreview(){
  obs_frontend_remove_event_callback(frontend,this);stop();
 }
 bool enabled=false,nativeHost=false;
 QPointer<QLabel> label;
 QPointer<QWidget> native,originalParent;
 QPointer<QBoxLayout> originalLayout;
 QSize originalMin,originalMax;
 int originalIndex=-1,originalStretch=0;
 Qt::Alignment originalAlignment;
 bool originalHidden=false,originalTransparent=false,mounted=false;
 void setNative(QWidget *display){
  stop();nativeHost=true;native=display;
  if(!native)return;
  originalParent=native->parentWidget();
  originalLayout=originalParent?qobject_cast<QBoxLayout*>(originalParent->layout()):nullptr;
  originalIndex=originalLayout?originalLayout->indexOf(native):-1;
  if(originalIndex<0){native=nullptr;return;}
  originalMin=native->minimumSize();originalMax=native->maximumSize();
  originalStretch=originalLayout->stretch(originalIndex);
  originalAlignment=originalLayout->itemAt(originalIndex)->alignment();
  originalHidden=native->isHidden();
  enabled=true;
  originalTransparent=native->testAttribute(Qt::WA_TransparentForMouseEvents);
 }
 void mount(){
  if(mounted||!native||!originalLayout||!originalParent)return;
  native->hide();originalLayout->removeWidget(native);
  native->setParent(view_->viewport());
  native->setMinimumSize(0,0);native->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
  native->setAttribute(Qt::WA_TransparentForMouseEvents,true);
  mounted=true;
 }
 void restore(){
  if(!mounted)return;
  mounted=false;
  if(!native)return;
  native->hide();
  if(originalParent&&originalLayout){
   native->setParent(originalParent);
   native->setMinimumSize(originalMin);native->setMaximumSize(originalMax);
   native->setAttribute(Qt::WA_TransparentForMouseEvents,originalTransparent);
   originalLayout->insertWidget(qBound(0,originalIndex,originalLayout->count()),native,originalStretch,originalAlignment);
   native->setVisible(!originalHidden);
  }
 }
 void start(){
  if(!enabled||!label||!view_->isVisible())return;
  if(nativeHost){if(!native)return;mount();timer_.setInterval(16);syncNative();}
  else timer_.setInterval(250);
  if(!timer_.isActive())timer_.start();
 }
 void suspend(){
  if(!enabled)return;
  quiet_.restart();
  if(mounted&&native)native->hide();
 }
 bool interacting()const{
  return view_->middlePanning_||!view_->dragId_.isEmpty()||!view_->wireTag_.isEmpty()||
         (quiet_.isValid()&&quiet_.elapsed()<180);
 }
 void syncNative(){
  if(!mounted||!native)return;
  if(!enabled||!label||!view_->isVisible()||view_->rebuilding_||exiting_.load()){
   native->hide();return;
  }
  auto *proxy=label->window()->graphicsProxyWidget();
  if(!proxy){native->hide();return;}
  auto rect=view_->mapFromScene(proxy->mapToScene(proxy->subWidgetRect(label))).boundingRect().adjusted(1,1,-1,-1);
  // A native surface cannot be painted or clipped by the scene. Hide
  // when clipped, too small, or under the minimap instead of covering UI.
  if(rect.width()<24||rect.height()<14||!view_->viewport()->rect().contains(rect)||
     (view_->minimap_&&view_->minimap_->isVisible()&&view_->minimap_->geometry().intersects(rect))||
     interacting()){
   native->hide();return;
  }
  if(native->geometry()!=rect)native->setGeometry(rect);
  if(native->isHidden()){native->show();native->raise();}
 }
 void stop(){
  timer_.stop();quiet_.invalidate();restore();
  if(render_||stage_){
   obs_enter_graphics();
   if(stage_)gs_stagesurface_destroy(stage_);
   if(render_)gs_texrender_destroy(render_);
   obs_leave_graphics();
   stage_=nullptr;render_=nullptr;stageSize_={};
  }
 }
private:
 FilterGraphView *view_;
 QTimer timer_;
 QElapsedTimer quiet_;
 gs_texrender_t *render_=nullptr;
 gs_stagesurf_t *stage_=nullptr;
 QSize stageSize_;
 std::atomic<unsigned> transitions_{0};
 std::atomic<bool> exiting_{false};
 static void frontend(enum obs_frontend_event event,void *opaque){
  auto &self=*static_cast<OutputPreview*>(opaque);
  switch(event){
   case OBS_FRONTEND_EVENT_STREAMING_STARTING:case OBS_FRONTEND_EVENT_STREAMING_STOPPING:self.transitions_.fetch_or(1);break;
   case OBS_FRONTEND_EVENT_STREAMING_STARTED:case OBS_FRONTEND_EVENT_STREAMING_STOPPED:self.transitions_.fetch_and(~1u);break;
   case OBS_FRONTEND_EVENT_RECORDING_STARTING:case OBS_FRONTEND_EVENT_RECORDING_STOPPING:self.transitions_.fetch_or(2);break;
   case OBS_FRONTEND_EVENT_RECORDING_STARTED:case OBS_FRONTEND_EVENT_RECORDING_STOPPED:self.transitions_.fetch_and(~2u);break;
   case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STARTING:case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STOPPING:self.transitions_.fetch_or(4);break;
   case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STARTED:case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STOPPED:self.transitions_.fetch_and(~4u);break;
   case OBS_FRONTEND_EVENT_EXIT:self.exiting_.store(true);break;
   default:break;
  }
 }
 void status(const QString &message){if(label&&label->text()!=message)label->setText(message);}
 void tick(){
  if(nativeHost){syncNative();return;}
  if(!enabled||!label||!view_->isVisible()||exiting_.load())return;
  if(transitions_.load()||obs_frontend_streaming_active()||obs_frontend_recording_active()||
     obs_frontend_replay_buffer_active()||obs_frontend_virtualcam_active()){
   status("Preview paused · OBS output active");return;
  }
  if(view_->rebuilding_||interacting())return;
  auto *proxy=label->window()->graphicsProxyWidget();
  if(!proxy||!view_->viewport()->rect().intersects(view_->mapFromScene(proxy->mapToScene(proxy->subWidgetRect(label))).boundingRect()))return;
  OBSSourceAutoRelease source=obs_get_source_by_uuid(view_->owner_.toUtf8().constData());
  if(!source||obs_source_removed(source)||!obs_source_showing(source)||!(obs_source_get_output_flags(source)&OBS_SOURCE_VIDEO)){
   status("Source not showing");return;
  }
  const auto sw=obs_source_get_width(source),sh=obs_source_get_height(source);
  if(!sw||!sh||sw>32768||sh>32768){status("Video unavailable");return;}
  const QSize size=QSize(int(sw),int(sh)).scaled(QSize(256,144),Qt::KeepAspectRatio).expandedTo(QSize(1,1));
  QImage image;
  obs_enter_graphics();
  if(!render_)render_=gs_texrender_create(GS_RGBA,GS_ZS_NONE);
  if(stage_&&stageSize_!=size){gs_stagesurface_destroy(stage_);stage_=nullptr;}
  if(!stage_){stage_=gs_stagesurface_create(size.width(),size.height(),GS_RGBA);stageSize_=size;}
  if(render_&&stage_){
   gs_texrender_reset(render_);
   if(gs_texrender_begin(render_,size.width(),size.height())){
    gs_blend_state_push();gs_blend_function(GS_BLEND_ONE,GS_BLEND_ZERO);
    gs_projection_push();gs_matrix_push();gs_matrix_identity();
    vec4 clear;vec4_zero(&clear);gs_clear(GS_CLEAR_COLOR,&clear,0,0);
    gs_ortho(0,float(sw),0,float(sh),-100,100);
    obs_source_video_render(source);
    gs_matrix_pop();gs_projection_pop();gs_blend_state_pop();gs_texrender_end(render_);
    if(auto *texture=gs_texrender_get_texture(render_)){
     gs_stage_texture(stage_,texture);
     uint8_t *data=nullptr;uint32_t stride=0;
     if(gs_stagesurface_map(stage_,&data,&stride)){
      if(data&&stride>=unsigned(size.width()*4))
       image=QImage(data,size.width(),size.height(),int(stride),QImage::Format_RGBA8888).copy();
      gs_stagesurface_unmap(stage_);
     }
    }
   }
  }
  obs_leave_graphics();
  if(image.isNull()){status("Video unavailable");return;}
  label->setPixmap(QPixmap::fromImage(image));
 }
};
FilterGraphView::FilterGraphView(QWidget*parent,QString layoutFile):QGraphicsView(parent),layouts_(std::move(layoutFile)){
 outputPreview_=std::make_unique<OutputPreview>(this);
 setObjectName("aftermarket-filter-graph");setAccessibleName("Native OBS filter graph");
 setScene(new QGraphicsScene(this));setRenderHints(QPainter::Antialiasing|QPainter::TextAntialiasing|QPainter::SmoothPixmapTransform);
 setDragMode(QGraphicsView::NoDrag);setTransformationAnchor(AnchorUnderMouse);
 setResizeAnchor(AnchorViewCenter);setAlignment(Qt::AlignHCenter|Qt::AlignTop);
 setMinimumSize(100,120);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
 minimap_=new MiniMap(this);
 connect(horizontalScrollBar(),&QScrollBar::valueChanged,this,[this]{if(outputPreview_)outputPreview_->suspend();updateMinimap();});
 connect(verticalScrollBar(),&QScrollBar::valueChanged,this,[this]{if(outputPreview_)outputPreview_->suspend();updateMinimap();});
 setToolTip("Drag matching ports to insert filters. Drag empty canvas or middle-drag anywhere to pan; middle-click a node header to fold; wheel to zoom. Double-click a node in overview to focus it.");
}
FilterGraphView::~FilterGraphView(){
 rebuilding_=true;outputPreview_.reset();delete minimap_;minimap_=nullptr;scene()->clear();
}
bool FilterGraphView::showsSettings(const QString&id,int count)const{
 return overview_?overviewExpanded_.contains(id):!collapsed_.contains(id)&&(count<=12||expanded_.contains(id));
}
bool FilterGraphView::allSettings(const QString&id)const{
 return overview_?overviewExpanded_.contains(id):expanded_.contains(id);
}
void FilterGraphView::setNodeExpanded(const QString&id,bool checked){
 if(!cards_.contains(id))return;
 if(overview_){if(checked)overviewExpanded_.insert(id);else overviewExpanded_.remove(id);}
 else if(checked){collapsed_.remove(id);expanded_.insert(id);}else{collapsed_.insert(id);expanded_.remove(id);}
 queueRebuild({id});
}
void FilterGraphView::setNativeOutputPreview(QWidget *display){outputPreview_->setNative(display);}
void FilterGraphView::setOutputPreview(bool enabled){
 if(outputPreview_->enabled==enabled)return;
 outputPreview_->enabled=enabled;
 if(!enabled)outputPreview_->stop();
 // Defer deleting the endpoint that emitted the clicked signal.
 QTimer::singleShot(0,this,[this]{rebuild(true);});
}
void FilterGraphView::setOverview(bool enabled){
 if(overview_==enabled)return;
 overview_=enabled;overviewExpanded_.clear();rebuild();
 if(enabled)fitAll();else fitWidth();
}
void FilterGraphView::setChain(const QString&owner,const QString&name,const QList<FilterGraphRow>&rows,const QString&selection,uint32_t sourceMedia){
 const bool changed=owner_!=owner;
 if(changed){collapsed_.clear();expanded_.clear();overviewExpanded_.clear();resetCanvasExtent();}
 if(changed||name_!=name||rows_!=rows||sourceMedia_!=sourceMedia){
  const bool retain=!changed&&sourceMedia_==sourceMedia&&!queued_;
  QSet<QString> discard;
  if(retain){
   QHash<QString,FilterGraphRow> next;
   for(const auto &row:rows)next.insert(row.id,row);
   for(const auto &row:rows_){
    const auto it=next.constFind(row.id);
    const bool oldShow=showsSettings(row.id,rows_.size());
    const bool newShow=showsSettings(row.id,rows.size());
    // Auxiliary cards depend on the chain/source inventory, not just UUID.
    if(it==next.cend()||!(it.value()==row)||oldShow!=newShow||filterGraphAuxSupported(row.type))
     discard.insert(row.id);
   }
  }
  owner_=owner;name_=name;rows_=rows;selected_=selection;sourceMedia_=sourceMedia;
  if(changed)loadLayout();rebuild(retain,discard);
  if(changed){horizontalScrollBar()->setValue(horizontalScrollBar()->minimum());verticalScrollBar()->setValue(verticalScrollBar()->minimum());}
 }
 else setSelected(selection);
}
void FilterGraphView::setSelected(const QString&id){
 selected_=id;
 for(auto it=cards_.begin();it!=cards_.end();++it){
  auto*p=it.value()->findChild<QPushButton*>(controlName(it.key(),"select"));
  if(p&&p->isChecked()!=(it.key()==id))p->setChecked(it.key()==id);
  static_cast<NodeCard*>(it.value())->select(it.key()==id);
 }
 if(minimap_&&minimap_->isVisible())minimap_->update();
}
void FilterGraphView::queueRebuild(const QSet<QString>&discard){
 // An explicit full reload supersedes any coalesced card invalidations.
 if(discard.isEmpty()){queuedFull_=true;queuedDiscard_.clear();}
 else if(!queuedFull_)queuedDiscard_.unite(discard);
 if(queued_)return;
 queued_=true;
 QTimer::singleShot(0,this,[this]{
  const auto discard=queuedDiscard_;
  const bool full=queuedFull_;
  queued_=false;queuedFull_=false;queuedDiscard_.clear();
  if(isVisible())rebuild(!full,discard);
 });
}
void FilterGraphView::refreshSettings(){
 if(!isVisible()||!wireTag_.isEmpty()||!dragId_.isEmpty())return;
 // Never replace a focused editor underneath a keyboard edit. The
 // snapshot guard rejects a stale commit and then reloads the node.
 if(auto*focus=scene()->focusItem()){
  if(auto*proxy=qgraphicsitem_cast<QGraphicsProxyWidget*>(focus)){
   if(auto*w=proxy->widget()->focusWidget())
    if(qobject_cast<QLineEdit*>(w)||qobject_cast<QAbstractSpinBox*>(w)||qobject_cast<QComboBox*>(w))return;
  }
 }
 if(!auxRefresh_.isValid()||auxRefresh_.elapsed()>=1500){
  auxRefresh_.restart();
  const auto colors=readNodeColors();if(colors!=nodeColors_){nodeColors_=colors;for(auto it=cards_.begin();it!=cards_.end();++it)static_cast<NodeCard*>(it.value())->setAccent(colors.value(it.key()));updateMinimap();}
  QSet<QString> invalid;
  for(const auto&r:rows_)if(filterGraphAuxSupported(r.type)){
   if(readFilterGraphAux(owner_,r.id)!=auxiliary_.value(r.id))invalid.insert(r.id);
  }
  if(!invalid.isEmpty()){syncSettings({},invalid);return;}
 }
 if(!filterGraphRevisionsMatch(owner_,revisions_))syncSettings();
}
void FilterGraphView::queueSettingsSync(const QString &id){
 const auto owner=owner_;
 QTimer::singleShot(0,this,[this,owner,id]{
  if(owner_==owner&&isVisible()&&!queued_)syncSettings(id);
 });
}
void FilterGraphView::syncSettings(const QString &force,const QSet<QString>&auxChanged){
 if(rebuilding_||queued_||!isVisible())return;
 if(!wireTag_.isEmpty()||!dragId_.isEmpty()){if(!force.isEmpty())queueRebuild();return;}
 QHash<QString,FilterGraphSettings> changed;
 QSet<QString> replaceForms,replaceCards;
 QHash<QString,QList<FilterGraphAuxSlot>> changedAux;
 // Validate all affected snapshots before updating any visible controls.
 for(const auto &row:rows_){
  const auto &id=row.id;
  if(!revisions_.contains(id))continue;
  const auto current=filterGraphRevision(owner_,id);
  if(current==revisions_.value(id)&&id!=force&&!auxChanged.contains(id))continue;
  if(current.isEmpty()||!cards_.contains(id)){queueRebuild();return;}
  const bool auxiliary=filterGraphAuxSupported(row.type),hasForm=models_.contains(id);
  FilterGraphSettings model;
  if(auxiliary){
   auto snapshot=readFilterGraphSnapshot(owner_,id,hasForm,true);
   if(snapshot.settings.revision.isEmpty()||snapshot.settings.revision!=current){replaceCards.insert(id);continue;}
   if(snapshot.auxiliary!=auxiliary_.value(id)){
    auto *group=cards_[id]->findChild<QWidget*>(controlName(id,"aux-rows"));
    if(!group||!group->parentWidget()||!group->parentWidget()->layout()){replaceCards.insert(id);continue;}
    changedAux.insert(id,std::move(snapshot.auxiliary));
   }
   model=std::move(snapshot.settings);
   if(!hasForm){changed.insert(id,std::move(model));continue;}
  }else{
   if(!hasForm){queueRebuild();return;}
   model=readFilterGraphSettings(owner_,id);
   if(model.revision.isEmpty()||model.revision!=current){queueRebuild();return;}
  }
  const auto &old=models_[id];
  const int limit=allSettings(id)?128:12;
  bool replace=model.more!=old.more||model.properties.size()!=old.properties.size();
  for(int i=0;!replace&&i<model.properties.size();++i){
   const auto &p=model.properties[i],&prior=old.properties[i];
   if(!sameSchema(p,prior)){replace=true;break;}
   if(i>=limit)continue;
   if(!inlineValue(p)){
    if(p.value!=prior.value)replace=true;
    continue;
   }
   auto *field=cards_[id]->findChild<QWidget*>(controlName(id,"property-"+p.key));
   if(!matchesInlineWidget(field,p))replace=true;
  }
  if(replace){
   auto *form=cards_[id]->findChild<QWidget*>(controlName(id,"form"));
   if(!form||!form->parentWidget()||!form->parentWidget()->layout()){queueRebuild();return;}
   replaceForms.insert(id);
  }
  changed.insert(id,std::move(model));
 }
 const QScopedValueRollback<bool> building(rebuilding_,true);
 for(auto it=changed.cbegin();it!=changed.cend();++it){
  const auto id=it.key();
  const auto &model=it.value();
  if(changedAux.contains(id)){
   auto *w=cards_[id];
   auto *old=w->findChild<QWidget*>(controlName(id,"aux-rows"));
   auto *parent=old->parentWidget();
   auto *replacement=makeAuxRows(parent,id,changedAux.value(id));
   auto *item=parent->layout()->replaceWidget(old,replacement);
   if(!item){delete replacement;queueRebuild({id});return;}
   delete item;delete old;
   replacement->setVisible(!changedAux.value(id).isEmpty());
   auxiliary_.insert(id,changedAux.value(id));
   parent->layout()->invalidate();parent->layout()->activate();
   w->layout()->invalidate();w->layout()->activate();w->adjustSize();
   if(auto *proxy=w->graphicsProxyWidget())proxy->resize(w->size());
  }
  if(!models_.contains(id)){revisions_.insert(id,model.revision);continue;}
  if(replaceForms.contains(id)){
   auto *w=cards_[id];
   auto *old=w->findChild<QWidget*>(controlName(id,"form"));
   auto *parent=old->parentWidget();
   auto *replacement=makePropertyForm(parent,id,model);
   auto *item=parent->layout()->replaceWidget(old,replacement);
   if(!item){delete replacement;queueRebuild();return;}
   delete item;delete old;
   replacement->show();
   parent->layout()->invalidate();parent->layout()->activate();
   w->layout()->invalidate();w->layout()->activate();w->adjustSize();
   if(auto *proxy=w->graphicsProxyWidget())proxy->resize(w->size());
  }else{
  const int limit=std::min(int(model.properties.size()),allSettings(id)?128:12);
  for(int i=0;i<limit;++i){
   const auto &p=model.properties[i];
   if(inlineValue(p))syncInlineWidget(cards_[id]->findChild<QWidget*>(controlName(id,"property-"+p.key)),p);
  }
  }
  revisions_.insert(id,model.revision);models_.insert(id,model);
 }
 if(!replaceForms.isEmpty()||!replaceCards.isEmpty()||!changedAux.isEmpty())rebuild(true,replaceCards);
}
QWidget *FilterGraphView::makePropertyForm(QWidget *parent,const QString &id,const FilterGraphSettings &model){
 const auto owner=owner_;
 const auto colors=palette();
 auto *w=new QWidget(parent);
 auto *l=new QVBoxLayout(w);l->setContentsMargins(0,0,0,0);l->setSpacing(4);
    QString group;int displayed=0;const int maxRows=allSettings(id)?128:12;
    const int propertyWidth=std::max(120,int(cardWidth_)-20);
    const int displayLimit=std::min(int(model.properties.size()),maxRows);
    const bool bounded=displayLimit>12;
    const int widthBudget=bounded?std::max(1,propertyWidth-style()->pixelMetric(QStyle::PM_ScrollBarExtent,nullptr,this)-2):propertyWidth;
    auto apply=[this,owner,id](QString key,QVariant value,const QByteArray &expected){
     if(rebuilding_||owner_!=owner||!edit)return;
     edit(owner,id,key,value,expected);
     queueSettingsSync(id);
    };
    auto commit=[this,id,apply](QString key,QVariant value){
     apply(key,value,revisions_.value(id));
    };
    // A modal editor keeps the revision at OPEN, not the one current when
    // the dialog is accepted. External edits while it is open remain stale.
    auto dialogCommit=[this,id,apply]{
     const auto expected=revisions_.value(id);
     return [apply,expected](QString key,QVariant value){apply(key,value,expected);};
    };
    auto*form=new QVBoxLayout;form->setContentsMargins(0,0,0,0);form->setSpacing(4);
    for(const auto&p:model.properties){
     if(displayed++>=maxRows)break;
     if(group!=p.group){group=p.group;if(!group.isEmpty()){
      if(form->count())form->addSpacing(3);
      auto*g=plain(group,w);auto f=g->font();f.setBold(true);g->setFont(f);form->addWidget(g);
     }}
     QWidget*field=nullptr;
     if(p.kind==OBS_PROPERTY_BUTTON){
      auto *c=new QPushButton(p.label,w);c->setAutoDefault(false);field=c;
      connect(c,&QPushButton::clicked,this,[this,owner,id,key=p.key]{
       if(rebuilding_||owner_!=owner||!actionButton)return;
       QPointer<FilterGraphView> guard(this);
       const auto invoke=actionButton;
       const auto expected=revisions_.value(id);
       invoke(owner,id,key,expected);
       // A native action may open a modal UI or close the host. Do not
       // destroy the emitting control synchronously or use a dead view.
       if(guard&&guard->owner_==owner)guard->queueRebuild({id});
      });
     }else if(p.kind==OBS_PROPERTY_BOOL){
      auto*c=new GraphCheck(w);c->setChecked(p.value.toBool());field=c;
      connect(c,&QCheckBox::toggled,this,[commit,k=p.key](bool v){commit(k,v);});
     }else if(p.kind==OBS_PROPERTY_INT){
      auto*c=new GraphSpin<QSpinBox>(w);c->setRange(int(p.min),int(p.max));c->setSingleStep(int(p.step));c->setSuffix(p.suffix);c->setValue(p.value.toInt());c->setKeyboardTracking(false);field=c;
      connect(c,&QSpinBox::editingFinished,this,[commit,c,k=p.key]{if(c->value()!=c->property("aftermarket-graph-value").toDouble())commit(k,c->value());});
     }else if(p.kind==OBS_PROPERTY_FLOAT){
      auto*c=new GraphSpin<QDoubleSpinBox>(w);int decimals=0;double step=p.step;
      while(decimals<8&&std::abs(step-std::round(step))>1e-7){step*=10;decimals++;}
      c->setDecimals(std::max(3,decimals));c->setRange(p.min,p.max);c->setSingleStep(p.step);c->setSuffix(p.suffix);c->setValue(p.value.toDouble());c->setKeyboardTracking(false);field=c;
      connect(c,&QDoubleSpinBox::editingFinished,this,[commit,c,k=p.key]{if(c->value()!=c->property("aftermarket-graph-value").toDouble())commit(k,c->value());});
     }else if(p.kind==OBS_PROPERTY_COLOR||p.kind==OBS_PROPERTY_COLOR_ALPHA){
      const bool alpha=p.kind==OBS_PROPERTY_COLOR_ALPHA;
      auto*c=new QPushButton(w);field=c;syncModalButton(c,p);
      connect(c,&QPushButton::clicked,this,[this,dialogCommit,c,k=p.key,alpha]{
       const auto current=graphColor(c->property("aftermarket-graph-value"),alpha);
       const auto commit=dialogCommit();
       auto*dialog=new QColorDialog(this);
       dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setOption(QColorDialog::DontUseNativeDialog);
       dialog->setOption(QColorDialog::ShowAlphaChannel,alpha);
       // Qt discards initial alpha if the color is set before enabling it.
       dialog->setCurrentColor(current);
       dialog->setWindowTitle("Filter color");
       connect(dialog,&QColorDialog::colorSelected,this,[commit,k,alpha](const QColor&color){
        commit(k,graphPackedColor(color,alpha));
       });
       dialog->open();
      });
     }else if(p.kind==OBS_PROPERTY_PATH){
      auto*c=new QPushButton(w);c->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);field=c;syncModalButton(c,p);
      connect(c,&QPushButton::clicked,this,[this,dialogCommit,c,k=p.key,label=p.label,type=p.pathType,filter=p.pathFilter,start=p.pathDefault]{
       const auto current=c->property("aftermarket-graph-value").toString();
       const auto commit=dialogCommit();
       auto*dialog=new QFileDialog(this,label);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setOption(QFileDialog::DontUseNativeDialog);
       if(type==OBS_PATH_DIRECTORY){dialog->setFileMode(QFileDialog::Directory);dialog->setOption(QFileDialog::ShowDirsOnly);}
       else if(type==OBS_PATH_FILE_SAVE){dialog->setAcceptMode(QFileDialog::AcceptSave);dialog->setFileMode(QFileDialog::AnyFile);}
       else dialog->setFileMode(QFileDialog::ExistingFile);
       if(!filter.isEmpty())dialog->setNameFilter(filter);
       const auto initial=current.isEmpty()?start:current;
       if(!initial.isEmpty()){QFileInfo f(initial);if(f.isDir())dialog->setDirectory(initial);else{dialog->setDirectory(f.absolutePath());dialog->selectFile(f.fileName());}}
       connect(dialog,&QFileDialog::fileSelected,this,[commit,k,current](const QString&v){if(!v.isEmpty()&&v!=current)commit(k,v);});
       dialog->open();
      });
     }else if(p.kind==OBS_PROPERTY_FONT){
      auto*c=new QPushButton(w);c->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);field=c;syncModalButton(c,p);
      connect(c,&QPushButton::clicked,this,[this,dialogCommit,c,k=p.key]{
       const auto font=graphFont(c->property("aftermarket-graph-value"));
       const auto commit=dialogCommit();
       auto*dialog=new QFontDialog(font,this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setOption(QFontDialog::DontUseNativeDialog);
       connect(dialog,&QFontDialog::fontSelected,this,[commit,k](const QFont&f){
        int flags=(f.bold()?OBS_FONT_BOLD:0)|(f.italic()?OBS_FONT_ITALIC:0)|(f.underline()?OBS_FONT_UNDERLINE:0)|(f.strikeOut()?OBS_FONT_STRIKEOUT:0);
        commit(k,QVariantMap{{"face",f.family()},{"style",f.styleName()},{"size",f.pointSize()},{"flags",flags}});
       });dialog->open();
      });
     }else if(p.kind==OBS_PROPERTY_TEXT&&p.multiline){
      auto*c=new QPushButton(w);c->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);field=c;syncModalButton(c,p);
      connect(c,&QPushButton::clicked,this,[this,dialogCommit,c,k=p.key,label=p.label]{
       const auto current=c->property("aftermarket-graph-value").toString();
       const auto commit=dialogCommit();
       auto*dialog=new QInputDialog(this);dialog->setAttribute(Qt::WA_DeleteOnClose);
       dialog->setWindowTitle("Filter text");dialog->setLabelText("<span>"+label.toHtmlEscaped()+"</span>");
       dialog->setInputMode(QInputDialog::TextInput);dialog->setOption(QInputDialog::UsePlainTextEditForTextInput);
       dialog->setTextValue(current);dialog->resize(460,260);
       connect(dialog,&QInputDialog::textValueSelected,this,[commit,k,current](const QString&v){if(v!=current)commit(k,v);});
       dialog->open();
      });
     }else if(p.kind==OBS_PROPERTY_TEXT){
      auto*c=new QLineEdit(p.value.toString(),w);field=c;
      connect(c,&QLineEdit::editingFinished,this,[commit,c,k=p.key]{if(c->text()!=c->property("aftermarket-graph-value").toString())commit(k,c->text());});
     }else if(p.kind==OBS_PROPERTY_LIST){
      auto*c=new GraphCombo(w);c->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);c->setMinimumContentsLength(6);
      for(auto&choice:p.choices){c->addItem(choice.label,choice.value);if(!choice.enabled)if(auto*m=qobject_cast<QStandardItemModel*>(c->model()))m->item(c->count()-1)->setEnabled(false);}
      c->setCurrentIndex(c->findData(p.value));field=c;
      connect(c,qOverload<int>(&QComboBox::activated),this,[commit,c,k=p.key](int i){if(i>=0)commit(k,c->itemData(i));});
     }
     if(!field)continue;
     rememberValue(field,p.value);
     field->setMinimumWidth(0);
     if(!qobject_cast<QCheckBox*>(field)){
      const auto fg=colors.color(QPalette::Text).name(),bg=colors.color(QPalette::Window).name();
      const auto border=mix(colors.color(QPalette::Window),colors.color(QPalette::Text),.18).name();
      field->setStyleSheet(QString("QAbstractSpinBox, QLineEdit, QComboBox, QPushButton { color: %1; background: %2; border: 1px solid %3; border-radius: 6px; padding: 2px 6px; min-height: 18px; } QAbstractSpinBox QLineEdit { color: %1; background: transparent; border: none; padding: 0px; } QAbstractSpinBox:focus, QLineEdit:focus, QComboBox:focus, QPushButton:focus { border-color: %4; } QPushButton:hover { border-color: %4; } QPushButton:pressed { background: palette(midlight); } QAbstractSpinBox:disabled, QLineEdit:disabled, QComboBox:disabled, QPushButton:disabled { color: %5; } QSpinBox::up-arrow, QSpinBox::down-arrow, QDoubleSpinBox::up-arrow, QDoubleSpinBox::down-arrow, QComboBox::down-arrow { image: none; }").arg(fg,bg,border,colors.color(QPalette::Highlight).name(),colors.color(QPalette::Disabled,QPalette::Text).name()));
     }
     field->setObjectName(controlName(id,"property-"+p.key));field->setAccessibleName(p.label);field->setEnabled(p.enabled);field->setToolTip(p.tooltip);
     if(auto *button=qobject_cast<QPushButton*>(field))button->setAutoDefault(false);
     if(p.kind==OBS_PROPERTY_BUTTON){form->addWidget(field);}
     else if(auto*check=qobject_cast<QCheckBox*>(field)){
      check->setText(p.label);form->addWidget(check);
     }else{
      auto*caption=plain(p.label,w);caption->setObjectName(controlName(id,"label-"+p.key));caption->setBuddy(field);caption->setToolTip(p.tooltip.isEmpty()?p.label:p.label+"\n"+p.tooltip);
      const int measuredLabel=caption->fontMetrics().horizontalAdvance(p.label)+4;
      const bool singleLine=!p.label.contains('\n');
      const int labelWidth=std::max(compactLabelWidth,measuredLabel);
      const int steps=sliderSteps(p);
      if(steps){
       auto*slider=new QSlider(Qt::Horizontal,w);
       slider->setObjectName(controlName(id,"slider-"+p.key));
       slider->setAccessibleName(p.label+" slider");slider->setToolTip(p.tooltip);
       slider->setEnabled(p.enabled);slider->setRange(0,steps);slider->setSingleStep(1);slider->setPageStep(std::max(1,steps/10));
       slider->setValue(sliderIndex(p,p.value.toDouble()));
       field->setProperty("amGraphSliderName",slider->objectName());
       auto setSpin=[field](const QVariant&value){
        const QSignalBlocker block(field);
        if(auto*c=qobject_cast<QSpinBox*>(field))c->setValue(value.toInt());
        else if(auto*c=qobject_cast<QDoubleSpinBox*>(field))c->setValue(value.toDouble());
       };
       auto syncSlider=[slider,p](double value){const QSignalBlocker block(slider);slider->setValue(sliderIndex(p,value));};
       if(auto*c=qobject_cast<QSpinBox*>(field))connect(c,qOverload<int>(&QSpinBox::valueChanged),slider,syncSlider);
       else if(auto*c=qobject_cast<QDoubleSpinBox*>(field))connect(c,qOverload<double>(&QDoubleSpinBox::valueChanged),slider,syncSlider);
       connect(slider,&QSlider::sliderPressed,this,[this,slider,id]{slider->setProperty("amGraphPressRevision",revisions_.value(id));});
       connect(slider,&QSlider::valueChanged,this,[slider,field,p,commit,setSpin](int index){
        const auto value=sliderValue(p,index);setSpin(value);
        if(!slider->isSliderDown()&&value!=field->property("aftermarket-graph-value"))commit(p.key,value);
       });
       connect(slider,&QSlider::sliderReleased,this,[slider,field,p,apply,setSpin]{
        const auto value=sliderValue(p,slider->sliderPosition());setSpin(value);
        if(value!=field->property("aftermarket-graph-value"))apply(p.key,value,slider->property("amGraphPressRevision").toByteArray());
       });
       // Pack a label, track and precise number onto one row only if all
       // three fit; long labels and wide numeric ranges get their own line.
       field->ensurePolished();
       const int numberWidth=std::max({minNumericWidth,field->sizeHint().width(),field->minimumSizeHint().width()});
       const int trackWidth=std::max(minSliderWidth,slider->minimumSizeHint().width());
       const bool inlineLabel=singleLine&&labelWidth<=100&&
        labelWidth+trackWidth+numberWidth+2*propertyGap<=widthBudget;
       const bool inlineNumber=trackWidth+numberWidth+propertyGap<=widthBudget;
       auto*line=new QHBoxLayout;line->setContentsMargins(0,0,0,0);line->setSpacing(propertyGap);
       slider->setMinimumWidth(trackWidth);
       if(inlineLabel){caption->setFixedWidth(labelWidth);caption->setWordWrap(false);line->addWidget(caption);}
       line->addWidget(slider,1);
       if(inlineNumber){field->setFixedWidth(numberWidth);line->addWidget(field);}
       if(inlineLabel)form->addLayout(line);
       else{
        auto*pair=new QVBoxLayout;pair->setContentsMargins(0,0,0,0);pair->setSpacing(1);
        pair->addWidget(caption);pair->addLayout(line);
        if(!inlineNumber)pair->addWidget(field);
        form->addLayout(pair);
       }
      }else{
       field->ensurePolished();
       const bool compact=singleLine&&!p.multiline&&p.kind!=OBS_PROPERTY_PATH&&p.kind!=OBS_PROPERTY_FONT&&
        labelWidth<=100&&std::max(field->sizeHint().width(),field->minimumSizeHint().width())+labelWidth+propertyGap<=widthBudget;
       if(compact){
        auto*pair=new QHBoxLayout;pair->setContentsMargins(0,0,0,0);pair->setSpacing(propertyGap);
        caption->setFixedWidth(labelWidth);caption->setWordWrap(false);pair->addWidget(caption);pair->addWidget(field,1);form->addLayout(pair);
       }else{
        auto*pair=new QVBoxLayout;pair->setContentsMargins(0,0,0,0);pair->setSpacing(1);
        pair->addWidget(caption);pair->addWidget(field);form->addLayout(pair);
       }
      }
     }
    }
    l->addLayout(form);
    if(model.properties.size()>maxRows){
     auto*more=new QPushButton(QString("Show all %1 inline settings").arg(model.properties.size()),w);more->setAutoDefault(false);l->addWidget(more);
     connect(more,&QPushButton::clicked,this,[this,id]{if(overview_)overviewExpanded_.insert(id);else expanded_.insert(id);queueRebuild({id});});
    }
    if(model.more||model.properties.isEmpty())l->addWidget(plain("Additional settings in native Filters…",w));
    if(!bounded){w->setObjectName(controlName(id,"form"));return w;}
    auto *outer=new QWidget(parent);
    outer->setObjectName(controlName(id,"form"));
    auto *outerLayout=new QVBoxLayout(outer);outerLayout->setContentsMargins(0,0,0,0);outerLayout->setSpacing(0);
    auto *scroll=new QScrollArea(outer);
    scroll->setObjectName(controlName(id,"form-scroll"));
    scroll->setProperty("amGraphFormScroll",true);
    scroll->setAccessibleName("Scrollable filter settings");
    scroll->setToolTip("Scroll to reach every inline filter setting");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->setStyleSheet("QScrollArea { background: transparent; border: 0; padding: 0; margin: 0; }");
    scroll->viewport()->setAutoFillBackground(false);
    w->setAutoFillBackground(false);
    const int line=std::max(16,fontMetrics().lineSpacing());
    scroll->setFixedHeight(std::max(240,line*18));
    scroll->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    scroll->verticalScrollBar()->setSingleStep(std::max(18,line));
    scroll->setWidget(w);
    outerLayout->addWidget(scroll);
    return outer;
}
QWidget *FilterGraphView::makeAuxRows(QWidget *parent,const QString &id,const QList<FilterGraphAuxSlot>&available){
 const auto owner=owner_;
 auto *group=new QWidget(parent);group->setObjectName(controlName(id,"aux-rows"));
 auto *l=new QVBoxLayout(group);l->setContentsMargins(0,0,0,0);l->setSpacing(4);
    for(const auto&slot:available){
     QString binding=slot.mode==0?"None":slot.mode==1?"Image":slot.mode==3?"Spectrum":slot.mode==4?"Noise":"Unavailable source";
     if(slot.mode==2)for(const auto&src:slot.sources)if(src.id==slot.bound)binding=src.name;
     auto*line=new QWidget(group);line->setObjectName(controlName(id,"aux-"+QString::number(slot.index)));
     auto*row=new QHBoxLayout(line);row->setContentsMargins(4,0,0,0);row->setSpacing(3);
     auto*desc=plain(slot.label+" · "+binding,line);row->addWidget(desc,1);
     if(slot.mode==2){
      auto*clear=new CompactActionButton("×",line);clear->setAutoDefault(false);clear->setObjectName(controlName(id,"aux-clear-"+QString::number(slot.index)));clear->setToolTip(slot.removesRoute?"Remove this sidechain route (undo restores it)":slot.media==FilterGraphControlSignal?"Disconnect modulation signal":slot.media==OBS_SOURCE_AUDIO?"Disconnect sidechain source":"Disconnect texture source");clear->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Preferred);row->addWidget(clear);
      connect(clear,&QPushButton::clicked,this,[this,owner,id,i=slot.index]{if(owner_==owner&&bindAux){bindAux(owner,id,i,{},revisions_.value(id));queueSettingsSync(id);}});
     }
     l->addWidget(line);
    }
 return group;
}
void FilterGraphView::rebuild(bool retainCards,const QSet<QString>&discard){
 const QScopedValueRollback<bool> building(rebuilding_,true);
 const auto oldScroll=verticalScrollBar()->value(),oldX=horizontalScrollBar()->value();
 const auto oldCenter=mapToScene(viewport()->rect().center());
 cancelDrag();
 QHash<QString,QGraphicsItem*> reusableGeometry;
 if(retainCards){
  QSet<QGraphicsItem*> retained;
  QSet<QString> desired;
  for(const auto &row:rows_)desired.insert(row.id);
  for(auto it=cards_.begin();it!=cards_.end();){
   const auto id=it.key();
   auto *w=it.value();
   if(discard.contains(id)||!desired.contains(id)){
    revisions_.remove(id);models_.remove(id);auxiliary_.remove(id);
    it=cards_.erase(it);continue;
   }
   if(!w||!w->graphicsProxyWidget()){retainCards=false;break;}
   retained.insert(w->graphicsProxyWidget());++it;
  }
  if(retainCards){
   QList<QGraphicsItem*> obsolete;
   for(auto *item:scene()->items())if(!item->parentItem()&&!retained.contains(item)){
    const auto key=item->data(5).toString();
    if(!key.isEmpty()&&!reusableGeometry.contains(key))reusableGeometry.insert(key,item);
    else obsolete.append(item);
   }
   for(auto *item:obsolete)delete item;
  }
 }
 if(!retainCards){
  cards_.clear();revisions_.clear();models_.clear();scene()->clear();
  auxiliary_.clear();
 }
 nodeColors_=readNodeColors();
 bounds_.clear();anchors_.clear();ports_.clear();portItems_.clear();
 QMap<QString,FilterGraphAuxSource> external;
 QHash<QString,FilterGraphSnapshot> snapshots;
 auto showForm=[this](const QString&id){return showsSettings(id,rows_.size());};
 for(const auto&r:rows_)if(filterGraphAuxSupported(r.type)){
  FilterGraphSnapshot snapshot;
  const bool reuse=retainCards&&cards_.contains(r.id);
  if(reuse)snapshot.auxiliary=auxiliary_.value(r.id);
  else snapshot=readFilterGraphSnapshot(owner_,r.id,showForm(r.id),true);
  const auto &available=snapshot.auxiliary;
  if(!available.isEmpty()){
   if(!reuse)auxiliary_.insert(r.id,available);
   for(const auto&slot:available)for(const auto&src:slot.sources){
    const QString tag=src.id+(src.media==FilterGraphControlSignal?":control":src.media==OBS_SOURCE_AUDIO?":audio":"");
    if(external.size()<64||external.contains(tag))external.insert(tag,src);
   }
  }
  if(!reuse)snapshots.insert(r.id,std::move(snapshot));
 }
 // The prepass just refreshed auxiliary metadata; do not immediately
 // repeat its plugin callbacks on the next timer-driven refresh.
 if(!retainCards||!snapshots.isEmpty())auxRefresh_.restart();
 const qreal chainTop=horizontal_&&!external.isEmpty()?margin+100:margin;
 qreal y=margin,x=margin,maxHeight=0,maxRight=0,minLeft=0,minTop=0;
 auto colors=palette();
 const QColor outline=mix(colors.color(QPalette::Base),colors.color(QPalette::Text),.3);
 // Geometry keys are semantic identities, not positions. Retained items
 // are still scene-owned; unmatched old items are removed after reflow.
 auto pathItem=[&](const QString &key,const QPainterPath &path,const QPen &pen,const QBrush &brush=QBrush()){
  auto *old=reusableGeometry.take(key);
  auto *item=old?qgraphicsitem_cast<QGraphicsPathItem*>(old):nullptr;
  if(!item){delete old;item=scene()->addPath(path,pen,brush);item->setData(5,key);}
  else{item->setPath(path);item->setPen(pen);item->setBrush(brush);}
  return item;
 };
 auto ellipseItem=[&](const QString &key,const QRectF &rect,const QPen &pen,const QBrush &brush){
  auto *old=reusableGeometry.take(key);
  auto *item=old?qgraphicsitem_cast<QGraphicsEllipseItem*>(old):nullptr;
  if(!item){delete old;item=scene()->addEllipse(rect,pen,brush);item->setData(5,key);}
  else{item->setRect(rect);item->setPen(pen);item->setBrush(brush);}
  item->setOpacity(1.);
  return item;
 };
 auto lineItem=[&](const QString &key,const QLineF &line,const QPen &pen){
  auto *old=reusableGeometry.take(key);
  auto *item=old?qgraphicsitem_cast<QGraphicsLineItem*>(old):nullptr;
  if(!item){delete old;item=scene()->addLine(line,pen);item->setData(5,key);}
  else{item->setLine(line);item->setPen(pen);}
  return item;
 };
 QHash<uint32_t,QPointF> previous;
 QHash<uint32_t,QString> previousTag;
 auto add=[&](QWidget*w,bool input,bool output,bool enabled,const QString&id=QString{},uint32_t media=0){
  auto*proxy=w->graphicsProxyWidget();
  if(!proxy){applyCardPalette(w,palette());w->ensurePolished();w->adjustSize();proxy=addNodeProxy(scene(),w);}
  // Bypass changes presentation, not editability or native processing order.
  // Dim the complete proxy, including child widgets styled by OBS themes.
  proxy->setOpacity(enabled?1.0:.72);
  proxy->setData(6,id);
  const QPointF autoPos(horizontal_?x:margin,horizontal_?chainTop:y);
  proxy->setPos(freeLayout_&&!id.isEmpty()?positions_.value(id,autoPos):autoPos);
  const auto r=proxy->sceneBoundingRect();
  if(!id.isEmpty()){
   bounds_.insert(id,r);
  }
  if(!id.isEmpty()&&(!id.startsWith("@")||freeLayout_)){
   // Dedicated handle outside the property controls. Wires and node order
   // are only changed on a valid drop, not while hovering.
   QRectF handle(r.center().x()-23-(horizontal_?0:65),r.top()-8,46,12);
   QPainterPath gripPath;gripPath.addRoundedRect(handle,5,5);
   auto*grip=pathItem("grip:"+id,gripPath,QPen(outline),QBrush(mix(colors.color(QPalette::Base),colors.color(QPalette::Button),.55)));
   grip->setOpacity(enabled?1.0:.72);grip->setData(0,"am-drag:"+id);grip->setZValue(4);grip->setCursor(Qt::OpenHandCursor);
   grip->setToolTip(freeLayout_?"Drag to position this node (processing order unchanged)":"Drag to reorder this native filter");
   for(int j=-1;j<=1;j++){auto*line=lineItem("grip-line:"+id+":"+QString::number(j),QLineF(handle.center().x()+j*7,handle.center().y()-2,handle.center().x()+j*7,handle.center().y()+2),QPen(colors.color(QPalette::Text),1.4,Qt::SolidLine,Qt::RoundCap));line->setOpacity(enabled?1.0:.72);line->setZValue(5);line->setData(0,"am-drag:"+id);}
  }
  if(id.isEmpty())anchors_.append(r);
  const bool video=(media&OBS_SOURCE_VIDEO)!=0,audio=(media&OBS_SOURCE_AUDIO)!=0;
  QList<uint32_t> lanes;if(video)lanes.append(OBS_SOURCE_VIDEO);if(audio)lanes.append(OBS_SOURCE_AUDIO);
  if(lanes.isEmpty()&&(input||output))lanes.append(0);
  for(uint32_t lane:lanes){
   const bool extra=video&&audio&&lane==OBS_SOURCE_AUDIO;
   const qreal shift=extra?30:0;
   qreal socketY=r.top()+22+shift;
   if(horizontal_)if(auto*row=w->findChild<QWidget*>("aftermarket-graph-io-"+QString::number(lane)))socketY=r.top()+row->mapTo(w,QPoint(0,row->height()/2)).y();
   const QPointF top=horizontal_?QPointF(r.left(),socketY):QPointF(r.center().x()+shift,r.top()),
                 bottom=horizontal_?QPointF(r.right(),socketY):QPointF(r.center().x()+shift,r.bottom());
   const QColor color=socketColor(colors,lane);
   const QString kind=lane==OBS_SOURCE_AUDIO?"Audio":lane==OBS_SOURCE_VIDEO?"Video":"Native chain";
   auto portTag=[&](bool incoming){return (incoming?"am-in:":"am-out:")+(id.isEmpty()?(incoming?"@output":"@source"):id)+(extra?":audio":"");};
   if(input&&previous.contains(lane)){
    const auto from=previous.value(lane);const QPointF direction=horizontal_?QPointF(1,0):QPointF(0,1);
    const auto key="chain:"+previousTag.value(lane)+"->"+portTag(true)+":"+QString::number(lane);
    auto*item=pathItem(key,linkCurve(from,top,direction,-direction),linkPen(color,!enabled));item->setZValue(-1);
   }
   auto port=[&](QPointF p,bool incoming){
    const QString tag=portTag(incoming);
    ports_.insert(tag,p);
    auto*item=ellipseItem("port:"+tag,QRectF(p.x()-6,p.y()-6,12,12),QPen(outline,1.3),QBrush(color));
    portItems_.insert(tag,item);item->setData(0,tag);item->setData(1,lane);
    item->setData(2,id.isEmpty()?(incoming?"@output":"@source"):id);
    item->setData(3,color);item->setZValue(3);item->setCursor(Qt::CrossCursor);
    item->setToolTip(kind+(incoming?" input: drag to a compatible output":" output: drag to a compatible input"));
   };
   if(input)port(top,true);if(output){port(bottom,false);previous.insert(lane,bottom);previousTag.insert(lane,portTag(false));}
  }
  // Automatic slots do not drift as custom nodes are placed.
  y=autoPos.y()+r.height()+gap;x=autoPos.x()+r.width()+gap;
  maxHeight=std::max(maxHeight,r.bottom());maxRight=std::max(maxRight,r.right());
  minLeft=std::min(minLeft,r.left()-margin);minTop=std::min(minTop,r.top()-margin);
 };
 auto endpoint=[&](QString title,QString detail,bool input,bool output){
  auto*w=card(cardWidth_,sourceMedia_);auto*l=new QVBoxLayout(w);l->setContentsMargins(1,1,1,1);l->setSpacing(2);
  auto*header=nodeHeader(w,l);auto*head=new QHBoxLayout(header);head->setContentsMargins(10,4,10,4);
  auto*heading=plain(title,header);auto font=heading->font();font.setBold(true);heading->setFont(font);head->addWidget(heading);
  const bool videoOutput=input&&!output&&(sourceMedia_&OBS_SOURCE_VIDEO)&&(!outputPreview_->nativeHost||outputPreview_->native);
  if(videoOutput){
   auto *preview=new QToolButton(header);
   preview->setObjectName("aftermarket-graph-output-preview-toggle");
   preview->setStyleSheet("QToolButton { border: 1px solid palette(mid); border-radius: 5px; padding: 3px 7px; } QToolButton:hover { border-color: palette(highlight); } QToolButton:checked { background: palette(highlight); color: palette(highlighted-text); border-color: palette(highlight); } QToolButton:pressed { background: palette(midlight); }");
   preview->setText("Preview");preview->setCheckable(true);preview->setChecked(outputPreview_->enabled);
   preview->setToolTip(outputPreview_->nativeHost?"Show the native OBS filter preview":"Show filtered source video (4 fps, idle outputs only)");
   head->addWidget(preview);
   connect(preview,&QToolButton::toggled,this,[this](bool checked){setOutputPreview(checked);});
  }

  auto*body=new QWidget(w);auto*inner=new QVBoxLayout(body);inner->setContentsMargins(9,4,9,8);inner->setSpacing(3);
  if(!detail.isEmpty())inner->addWidget(plain(detail,body));
  addIoRows(body,inner,sourceMedia_,input,output,horizontal_);
  if(videoOutput&&outputPreview_->enabled){
   auto *monitor=new QLabel(outputPreview_->nativeHost?"Native preview · scroll into view":"Waiting for video",body);
   monitor->setObjectName("aftermarket-graph-output-preview");
   monitor->setAccessibleName("Filtered source output preview");
   monitor->setAlignment(Qt::AlignCenter);monitor->setWordWrap(true);
   monitor->setFixedSize(256,144);
   monitor->setStyleSheet("QLabel { background: #161616; color: #d0d0d0; border-radius: 3px; }");
   inner->addWidget(monitor,0,Qt::AlignHCenter);outputPreview_->label=monitor;
  }
  l->addWidget(body);
  const QString id=input?QString("@output"):output?QString("@source"):QString{};
  add(w,input,output,true,id,sourceMedia_);
 };
 if(owner_.isEmpty()){
  endpoint("Select one source",{},false,false);
 }else{
  endpoint(name_,"Source input",false,true);
  int rowPosition=0;
  for(const auto&r:rows_){
   ++rowPosition;
   const auto owner=owner_,id=r.id;
   const bool reuse=retainCards&&cards_.contains(id);
   auto*w=reuse?static_cast<NodeCard*>(cards_.value(id)):card(cardWidth_,r.media,r.enabled);
   if(!reuse){
   cards_.insert(id,w);w->select(selected_==id);w->setAccent(nodeColors_.value(id));
   auto*root=new QVBoxLayout(w);root->setContentsMargins(1,1,1,1);root->setSpacing(0);
   auto*bar=nodeHeader(w,root);auto*header=new QHBoxLayout(bar);header->setContentsMargins(7,3,7,3);header->setSpacing(3);
   auto*body=new QWidget(w);auto*l=new QVBoxLayout(body);l->setContentsMargins(9,5,9,6);l->setSpacing(3);root->addWidget(body,1);
   auto*title=new QPushButton(r.name,w);title->setObjectName(controlName(id,"select"));title->setCheckable(true);title->setChecked(selected_==id);
   titleStyle(title,colors);title->setToolTip(r.name+(freeLayout_?" · Drag to move freely":" · Drag to reorder native filters"));title->setCursor(Qt::OpenHandCursor);title->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);header->addWidget(title,1);
   connect(title,&QPushButton::clicked,this,[this,owner,id]{if(owner_==owner&&select){select(owner,id);setSelected(id);}});
   auto*on=new GraphCheck(w);on->setObjectName(controlName(id,"enabled"));on->setChecked(r.enabled);on->setAccessibleName("Enable "+r.name);on->setToolTip(r.enabled?"Bypass filter":"Enable filter");header->addWidget(on);
   connect(on,&QCheckBox::toggled,this,[this,owner,id](bool checked){if(owner_==owner&&bypass)bypass(owner,id,checked);});
   auto*fold=new GraphFold(w);fold->setObjectName(controlName(id,"fold"));fold->setAutoRaise(true);fold->setCheckable(true);
   fold->setStyleSheet("QToolButton, QToolButton:checked { background: transparent; border: none; padding: 1px; min-width: 16px; min-height: 16px; } QToolButton:hover { background: palette(midlight); border-radius: 4px; }");
   const bool show=showForm(id);
   fold->setChecked(show);fold->setArrowType(show?Qt::DownArrow:Qt::RightArrow);fold->setAccessibleName("Show filter settings");header->insertWidget(0,fold);
   connect(fold,&QToolButton::toggled,this,[this,id](bool checked){setNodeExpanded(id,checked);});
   addIoRows(body,l,r.media,true,true,horizontal_);
   const auto display=QString::fromUtf8(obs_source_get_display_name(r.type.toUtf8().constData()));
   auto meta=(display.isEmpty()?r.type:display)+((r.media&OBS_SOURCE_VIDEO)?" · Video":"")+((r.media&OBS_SOURCE_AUDIO)?" · Audio":"")+(r.asynchronous?" · Async":"")+(r.enabled?QString{}:" · Bypassed")+QString(" · Node %1 of %2").arg(rowPosition).arg(rows_.size());
   auto*type=plain(meta,w);type->setObjectName(controlName(id,"type"));type->setForegroundRole(QPalette::WindowText);type->setToolTip(r.type);auto tf=type->font();if(tf.pointSizeF()>8)tf.setPointSizeF(tf.pointSizeF()-1);type->setFont(tf);l->addWidget(type);
   if(filterGraphAuxSupported(r.type)){
    const auto &available=auxiliary_.value(id);
    revisions_.insert(id,snapshots.value(id).settings.revision);
    auto *group=makeAuxRows(body,id,available);
    l->addWidget(group);group->setVisible(!available.isEmpty());
   }
   if(show){
    auto model=snapshots.contains(id)?snapshots.take(id).settings:readFilterGraphSettings(owner,id);revisions_.insert(id,model.revision);
    models_.insert(id,model);
    l->addWidget(makePropertyForm(body,id,model));
   }else if(!filterGraphAuxSupported(r.type)&&rows_.size()<=64){
    auto model=readFilterGraphSettings(owner,id);
    if(!model.revision.isEmpty()){
     revisions_.insert(id,model.revision);models_.insert(id,model);
     const auto summary=settingsSummary(model);
     if(!summary.isEmpty()){
      auto*line=plain(summary,w);line->setObjectName(controlName(id,"summary"));line->setWordWrap(false);line->setForegroundRole(QPalette::WindowText);
      auto sf=line->font();if(sf.pointSizeF()>8)sf.setPointSizeF(sf.pointSizeF()-1);line->setFont(sf);
      line->setText(line->fontMetrics().elidedText(summary,Qt::ElideRight,std::max(60,int(cardWidth_)-24)));
      line->setToolTip(summary);line->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
      l->addWidget(line);
     }
    }
   }
   if(show){
   auto*native=new QPushButton("Native Filters…",w);native->setAutoDefault(false);native->setStyleSheet(QString("QPushButton { color: %1; background: transparent; border: 1px solid %2; border-radius: 6px; padding: 4px; } QPushButton:hover { border-color: %3; color: %3; }").arg(colors.color(QPalette::WindowText).name(),outline.name(),colors.color(QPalette::Highlight).name()));native->setToolTip("Open the authoritative OBS filter editor");l->addWidget(native);
   connect(native,&QPushButton::clicked,this,[this,owner,id]{if(owner_==owner&&openNative){if(select)select(owner,id);openNative(owner);}});
   }
   }else{
    w->select(selected_==id);w->setAccent(nodeColors_.value(id));
    if(auto *title=w->findChild<QPushButton*>(controlName(id,"select"))){
     const QSignalBlocker blocker(title);title->setChecked(selected_==id);
    }
   }
   add(w,true,true,r.enabled,id,r.media);
   const auto rect=bounds_.value(id);
   for(const auto&slot:auxiliary_.value(id)){
    auto*line=w->findChild<QWidget*>(controlName(id,"aux-"+QString::number(slot.index)));
    if(!line)continue;
    const QPointF point(horizontal_?rect.left():rect.right(),rect.top()+line->mapTo(w,QPoint(0,line->height()/2)).y());
    const QString tag="am-aux-in:"+id+":"+QString::number(slot.index);
    ports_.insert(tag,point);
    QColor color=socketColor(colors,slot.media);
    auto*item=ellipseItem("port:"+tag,QRectF(point.x()-6,point.y()-6,12,12),QPen(outline,1.3),QBrush(color));
    portItems_.insert(tag,item);item->setData(0,tag);item->setData(1,slot.media);item->setData(2,id);item->setData(3,color);item->setData(4,slot.index);
    item->setZValue(3);item->setCursor(Qt::CrossCursor);item->setToolTip(slot.label+(slot.media==FilterGraphControlSignal?" · Normalized bipolar control signal":slot.media==OBS_SOURCE_AUDIO?" · External audio peak input":" · External texture input"));
   }
  }
  endpoint("Output","Native OBS processing order",true,false);
  // External video sources are references, not nodes in the native filter order.
  const qreal shelfX=std::max(maxRight+gap,cardWidth_+2*margin+gap);
  int i=0;
  for(auto it=external.cbegin();it!=external.cend();++it,++i){
   auto*w=card(cardWidth_,it.value().media);w->setFixedWidth(200);applyCardPalette(w,palette());
   auto*l=new QVBoxLayout(w);l->setContentsMargins(1,1,1,1);l->setSpacing(2);
   const auto&src=it.value();auto*header=nodeHeader(w,l);auto*head=new QHBoxLayout(header);head->setContentsMargins(8,3,8,3);
   auto*title=plain(src.name,header);auto f=title->font();f.setBold(true);title->setFont(f);head->addWidget(title);
   auto*detail=plain(src.media==FilterGraphControlSignal?"Control · Low / mid / high":src.media==OBS_SOURCE_AUDIO?"External audio source":"External video source",w);detail->setContentsMargins(8,3,8,6);l->addWidget(detail);w->ensurePolished();w->adjustSize();
   auto*p=addNodeProxy(scene(),w);
   p->setPos(horizontal_?margin+i*238:shelfX,horizontal_?margin:margin+i*100);
   const auto rect=p->sceneBoundingRect();anchors_.append(rect);
   maxRight=std::max(maxRight,rect.right());maxHeight=std::max(maxHeight,rect.bottom());
   const QPointF point(horizontal_?rect.center().x():rect.left(),horizontal_?rect.bottom():rect.center().y());
   const QString tag="am-aux-out:"+it.key();ports_.insert(tag,point);
   QColor color=socketColor(colors,src.media);
   auto*item=ellipseItem("port:"+tag,QRectF(point.x()-6,point.y()-6,12,12),QPen(outline,1.3),QBrush(color));
   portItems_.insert(tag,item);item->setData(0,tag);item->setData(1,src.media);item->setData(2,src.id);item->setData(3,color);
   item->setZValue(3);item->setCursor(Qt::CrossCursor);item->setToolTip(src.media==FilterGraphControlSignal?"HyperDSP signed transient contours (−1 to +1)":src.media==OBS_SOURCE_AUDIO?"External sidechain peak output":"External texture source output");
  }
  for(auto it=auxiliary_.cbegin();it!=auxiliary_.cend();++it)for(const auto&slot:it.value()){
   const auto from="am-aux-out:"+slot.bound+(slot.media==FilterGraphControlSignal?":control":slot.media==OBS_SOURCE_AUDIO?":audio":""),to="am-aux-in:"+it.key()+":"+QString::number(slot.index);
   if(slot.mode!=2||!ports_.contains(from)||!ports_.contains(to))continue;
   auto a=ports_.value(from),b=ports_.value(to);
   auto*edge=pathItem("aux:"+from+"->"+to,linkCurve(a,b,horizontal_?QPointF(0,1):QPointF(-1,0),horizontal_?QPointF(-1,0):QPointF(1,0)),linkPen(socketColor(colors,slot.media),true));edge->setZValue(-1);
  }
 }
 for(auto *obsolete:reusableGeometry)delete obsolete;
 scene()->setSceneRect(QRectF(QPointF(minLeft,minTop),QPointF(std::max(maxRight+margin,cardWidth_+2*margin),std::max(maxHeight+margin,qreal(100)))));
 if(autoFit_)fitWidth();
 if(navigationExpanded_)centerCanvas(oldCenter);
 else{verticalScrollBar()->setValue(oldScroll);horizontalScrollBar()->setValue(oldX);}
 if(outputPreview_->label)outputPreview_->start();else outputPreview_->stop();
 updateMinimap();
}
void FilterGraphView::fitWidth(){
 if(outputPreview_)outputPreview_->suspend();
 autoFit_=true;resetCanvasExtent();resetTransform();
 const qreal width=(horizontal_||freeLayout_||!auxiliary_.isEmpty())?cardWidth_+2*margin:scene()->sceneRect().width();if(width>0){const qreal ratio=std::clamp((viewport()->width()-6.0)/width,0.5,1.0);scale(ratio,ratio);}
 updateMinimap();
}
void FilterGraphView::fitAll(){
 if(scene()->sceneRect().isEmpty())return;
 cancelDrag();outputPreview_->suspend();autoFit_=false;resetCanvasExtent();resetTransform();
 const QRectF r=scene()->sceneRect();
 const qreal ratio=std::clamp(std::min((viewport()->width()-12.0)/r.width(),(viewport()->height()-12.0)/r.height()),0.0001,1.0);
 scale(ratio,ratio);centerOn(r.center());updateMinimap();
}
void FilterGraphView::focusSelected(){focusNode(selected_);}
void FilterGraphView::focusNode(const QString&id){
 if(!bounds_.contains(id))return;
 cancelDrag();outputPreview_->suspend();autoFit_=false;resetCanvasExtent();resetTransform();
 const auto r=bounds_.value(id).adjusted(-10,-22,10,10);
 const qreal ratio=std::clamp((viewport()->width()-20.0)/r.width(),0.5,1.0);
 scale(ratio,ratio);
 // Include the grip above the card and some breathing room. When a
 // tall card just fits, centering its bare body can clip its header.
 // Use the navigation extent so scroll limits never defeat focus.
 QPointF center=r.center();
 if(r.height()*ratio>viewport()->height()-12)
  center.setY(r.top()+(viewport()->height()/2.-6.)/ratio);
 centerCanvas(center);
 updateMinimap();
}
bool FilterGraphView::placementClear(const QString&id,const QPointF&pos)const{
 if(!bounds_.contains(id))return false;
 const QRectF proposed=QRectF(pos,bounds_.value(id).size()).adjusted(-4,-10,4,4);
 for(auto it=bounds_.cbegin();it!=bounds_.cend();++it)
  if(it.key()!=id&&proposed.intersects(it.value().adjusted(-4,-10,4,4)))return false;
 for(const auto&r:anchors_)if(proposed.intersects(r.adjusted(-4,-4,4,4)))return false;
 return true;
}
void FilterGraphView::setHorizontal(bool horizontal){
 if(horizontal_==horizontal)return;horizontal_=horizontal;loadLayout();rebuild();fitWidth();
 horizontalScrollBar()->setValue(horizontalScrollBar()->minimum());verticalScrollBar()->setValue(verticalScrollBar()->minimum());
}
QHash<QString,QColor> FilterGraphView::readNodeColors()const{
 QHash<QString,QColor> result;if(owner_.isEmpty())return result;
 const auto doc=QJsonDocument::fromJson(layouts_.read("filter-graph:v1:colors",owner_)).object();
 if(doc.value("version").toInt()!=1)return result;
 const auto colors=doc.value("colors").toObject();if(colors.size()>256)return result;
 for(auto it=colors.begin();it!=colors.end();++it){
  const auto value=it.value().toString();const QColor color(value);
  if(value.size()==7&&value.startsWith('#')&&color.isValid())result.insert(it.key(),color);
 }
 return result;
}
void FilterGraphView::setNodeColor(const QString&owner,const QString&id,const QColor&color){
 if(owner_!=owner||!isVisible()||!cards_.contains(id)||rows_.size()>256)return;
 // Read the current store before editing: another graph host may have
 // changed another node color since this canvas was last rebuilt.
 auto next=readNodeColors();
 if(color.isValid())next.insert(id,color.toRgb());else next.remove(id);
 QJsonObject entries;for(const auto&r:rows_)if(next.contains(r.id))entries.insert(r.id,next.value(r.id).name());
 const auto type=QString("filter-graph:v1:colors");
 const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"colors",entries}}).toJson(QJsonDocument::Compact);
 if(!layouts_.save(type,owner_,bytes,layouts_.names(type).contains(owner_))){
  if(layoutFeedback)layoutFeedback("Could not save node color.");return;
 }
 nodeColors_=readNodeColors();
 for(auto it=cards_.begin();it!=cards_.end();++it)static_cast<NodeCard*>(it.value())->setAccent(nodeColors_.value(it.key()));
 updateMinimap();
 if(layoutFeedback)layoutFeedback(color.isValid()?"Node color saved; native settings unchanged.":"Default node color restored.");
}
QString FilterGraphView::layoutType()const{return horizontal_?"filter-graph:v1:horizontal":"filter-graph:v1:vertical";}
void FilterGraphView::loadLayout(){
 positions_.clear();if(owner_.isEmpty())return;
 const auto obj=QJsonDocument::fromJson(layouts_.read(layoutType(),owner_)).object();
 if(obj.value("version").toInt()!=1)return;
 const auto entries=obj.value("positions").toObject();if(entries.size()>258)return;
 for(auto it=entries.begin();it!=entries.end();++it){
  auto a=it.value().toArray();if(a.size()!=2||!a[0].isDouble()||!a[1].isDouble())continue;
  double x=a[0].toDouble(),y=a[1].toDouble();
  if(std::isfinite(x)&&std::isfinite(y)&&x>=-100000&&y>=-100000&&x<=100000&&y<=100000)
   positions_.insert(it.key(),QPointF(x,y));
 }
}
bool FilterGraphView::saveLayout(){
 if(owner_.isEmpty()||rows_.size()>256)return false;
 QJsonObject entries;
 // Endpoints have reserved IDs; all other positions must be live filters.
 QStringList ids{"@source","@output"};
 for(const auto&r:rows_)ids.append(r.id);
 QHash<QString,QPointF> live;
 for(const auto&id:ids)if(positions_.contains(id)){
  const auto p=positions_.value(id);entries.insert(id,QJsonArray{p.x(),p.y()});live.insert(id,p);
 }
 const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"positions",entries}}).toJson(QJsonDocument::Compact);
 const auto type=layoutType();
 if(!layouts_.save(type,owner_,bytes,layouts_.names(type).contains(owner_)))return false;
 positions_=std::move(live);return true;
}
void FilterGraphView::setFreeLayout(bool enabled){
 if(freeLayout_==enabled)return;freeLayout_=enabled;rebuild();fitWidth();
}
void FilterGraphView::resetLayout(){
 if(owner_.isEmpty())return;
 const auto old=positions_;positions_.clear();
 if(!saveLayout()){positions_=old;if(layoutFeedback)layoutFeedback("Could not save graph layout reset.");return;}
 rebuild();fitWidth();if(layoutFeedback)layoutFeedback("Automatic node layout restored.");
}
void FilterGraphView::tidyLayout(){
 if(!freeLayout_||owner_.isEmpty()||rows_.size()>256)return;
 cancelDrag();
 auto next=positions_;
 // Keep explicitly placed cards first, then automatic cards in native order.
 // Move only intersecting cards, perpendicular to the processing direction.
 QList<QRectF> occupied;
 for(const auto&r:anchors_)occupied.append(r.adjusted(-4,-4,4,4));
 QStringList ids,chain{"@source"};
 for(const auto&r:rows_)chain.append(r.id);
 chain.append("@output");
 for(const auto&id:chain)if(positions_.contains(id))ids.append(id);
 for(const auto&id:chain)if(!positions_.contains(id))ids.append(id);
 int moved=0;
 for(const auto&id:ids){
  if(!bounds_.contains(id))return;
  const auto original=bounds_.value(id);
  auto candidate=original;
  for(int pass=0;pass<=occupied.size();++pass){
   const auto padded=candidate.adjusted(-4,-10,4,4);
   qreal advance=horizontal_?candidate.top():candidate.left();
   for(const auto&r:occupied)if(r.intersects(padded))
    advance=std::max(advance,horizontal_?r.bottom()+gap:r.right()+gap);
   if(advance==(horizontal_?candidate.top():candidate.left()))break;
   if(horizontal_)candidate.moveTop(advance);else candidate.moveLeft(advance);
  }
  if(candidate.left()>100000||candidate.top()>100000){
   if(layoutFeedback)layoutFeedback("Not enough space to tidy this layout. Reset or move nodes manually.");return;
  }
  occupied.append(candidate.adjusted(-4,-10,4,4));
  if(candidate.topLeft()!=original.topLeft()){next.insert(id,candidate.topLeft());++moved;}
 }
 if(!moved){if(layoutFeedback)layoutFeedback("No overlapping nodes.");return;}
 const auto old=positions_;positions_=next;
 if(!saveLayout()){positions_=old;if(layoutFeedback)layoutFeedback("Could not save repaired layout.");return;}
 rebuild();if(layoutFeedback)layoutFeedback(QString("Moved %1 overlapping node(s); filter order unchanged.").arg(moved));
}
void FilterGraphView::zoomBy(double ratio){zoomAt(ratio,viewport()->rect().center());}
void FilterGraphView::actualSize(){if(transform().m11()>0)zoomBy(1./transform().m11());}
void FilterGraphView::zoomAt(double ratio,QPoint pos){
 if(middlePanning_||!dragId_.isEmpty()||!wireTag_.isEmpty()||!std::isfinite(ratio)||ratio<=0||transform().m11()<=0)return;
 outputPreview_->suspend();
 const auto anchor=mapToScene(pos);
 const auto target=std::clamp(transform().m11()*ratio,0.0001,2.0);autoFit_=false;
 const auto previousAnchor=transformationAnchor();
 setTransformationAnchor(NoAnchor);
 scale(target/transform().m11(),target/transform().m11());
 setTransformationAnchor(previousAnchor);
 centerCanvas(mapToScene(viewport()->rect().center())+anchor-mapToScene(pos));
 updateMinimap();
}
void FilterGraphView::resetCanvasExtent(){
 navigationExpanded_=false;QGraphicsView::setSceneRect(QRectF());
}
void FilterGraphView::centerCanvas(QPointF center){
 const auto content=scene()->sceneRect();
 if(content.isEmpty())return;
 center.setX(std::clamp(center.x(),content.left()-100000.,content.right()+100000.));
 center.setY(std::clamp(center.y(),content.top()-100000.,content.bottom()+100000.));
 const qreal z=std::max(transform().m11(),.0001);
 const QSizeF span((viewport()->width()+48.)/z,(viewport()->height()+48.)/z);
 const QRectF wanted(center-QPointF(span.width()/2,span.height()/2),span);
 // The view's navigation area is independent of the graph's real bounds.
 // Include space around the viewport even when every node already fits.
 navigationExpanded_=true;
 QGraphicsView::setSceneRect(content.united(wanted));
 centerOn(center);
 updateMinimap();
}
void FilterGraphView::wheelEvent(QWheelEvent*e){
 if(middlePanning_||!dragId_.isEmpty()||!wireTag_.isEmpty()){e->accept();return;}
 auto formScrollAt=[&](QPoint pos)->QScrollArea*{
  const auto scenePos=mapToScene(pos);
  for(auto *item:scene()->items()){
   auto *proxy=qgraphicsitem_cast<QGraphicsProxyWidget*>(item);
   if(!proxy||!proxy->widget())continue;
   const auto local=proxy->mapFromScene(scenePos);
   for(auto *scroll:proxy->widget()->findChildren<QScrollArea*>())
    if(scroll->property("amGraphFormScroll").toBool()&&proxy->subWidgetRect(scroll).contains(local))
     return scroll;
  }
  return static_cast<QScrollArea*>(nullptr);
 };
 if(auto *scroll=formScrollAt(e->position().toPoint())){
  auto *bar=scroll->verticalScrollBar();
  const int pixels=e->pixelDelta().y(),angle=e->angleDelta().y();
  const int delta=pixels!=0?pixels:angle;
  if(bar&&bar->maximum()>bar->minimum()&&delta!=0){
   const int step=bar->singleStep();
   const int multiple=std::max(1,std::abs(angle/120));
   const int change=pixels!=0?delta:(angle>0?1:-1)*multiple*3*step;
   bar->setValue(bar->value()-change);
   e->accept();return;
  }
 }
 const qreal steps=e->angleDelta().y()!=0?e->angleDelta().y()/120.:e->pixelDelta().y()/120.;
 if(steps==0){e->accept();return;}
 zoomAt(std::pow(1.15,std::clamp(steps,-20.,20.)),e->position().toPoint());
 e->accept();
}
void FilterGraphView::updateResponsiveWidth(){
 const qreal target=viewport()->width()<compactWidthThreshold?compactCardWidth:regularCardWidth;
 if(target==cardWidth_)return;
 cardWidth_=target;
 if(owner_.isEmpty())return;
 if(!isVisible()){widthDirty_=true;return;}
 widthDirty_=false;rebuild();if(autoFit_)fitWidth();
}
void FilterGraphView::resizeEvent(QResizeEvent*e){QGraphicsView::resizeEvent(e);updateResponsiveWidth();if(autoFit_)fitWidth();updateMinimap();}
void FilterGraphView::changeEvent(QEvent*e){QGraphicsView::changeEvent(e);if(e->type()==QEvent::PaletteChange||e->type()==QEvent::StyleChange)queueRebuild();}
QString FilterGraphView::portAt(QPoint pos)const{
 // A fixed screen-space hit radius remains reachable even when zoomed out.
 // At low magnification use a smaller screen-space radius so nearby
 // ports don't steal clicks from the node body. Exact ties are ambiguous.
 const int radius=qBound(4,qRound(26*transform().m11()),13);
 QString hit;int best=radius*radius;
 for(auto it=ports_.cbegin();it!=ports_.cend();++it){
  QPoint d=mapFromScene(it.value())-pos;int dist=d.x()*d.x()+d.y()*d.y();
  if(dist<best){best=dist;hit=it.key();}
  else if(dist==best)hit.clear();
 }
 return hit;
}
bool FilterGraphView::wireDestination(const QString&from,const QString&to,QString&id,int&destination)const{
 QString out=from,in=to;
 if(out.startsWith("am-in:"))std::swap(out,in);
 if(!out.startsWith("am-out:")||!in.startsWith("am-in:")||!ports_.contains(out)||!ports_.contains(in))return false;
 if(!portItems_.contains(out)||!portItems_.contains(in))return false;
 if(portItems_.value(out)->data(1).toUInt()!=portItems_.value(in)->data(1).toUInt())return false;
 out=portItems_.value(out)->data(2).toString();in=portItems_.value(in)->data(2).toString();
 if(out==in)return false;
 const int n=dragOrder_.size();
 if(n==0)return false;
 // A regular output is inserted immediately before the connected input.
 // Source output is an anchor: move the target to the start instead.
 if(out=="@source"){
  id=in;destination=0;
 }else{
  id=out;int target=in=="@output"?n:dragOrder_.indexOf(in);
  int original=dragOrder_.indexOf(id);
  if(target<0||original<0)return false;
  destination=target-(original<target?1:0);
 }
 const int original=dragOrder_.indexOf(id);
 if(original<0||destination<0||destination>=n||original==destination||rows_.size()!=n)return false;
 // Same guard as the authoritative host action, for immediate feedback.
 for(int i=std::min(original,destination);i<=std::max(original,destination);++i)
  if(rows_[i].asynchronous!=rows_[original].asynchronous)return false;
 return true;
}
bool FilterGraphView::auxDestination(const QString&from,const QString&to,QString&filter,int&slot,QString&source)const{
 QString out=from,in=to;if(out.startsWith("am-aux-in:"))std::swap(out,in);
 if(!out.startsWith("am-aux-out:")||!in.startsWith("am-aux-in:")||!portItems_.contains(out)||!portItems_.contains(in))return false;
 if(portItems_.value(out)->data(1).toUInt()!=portItems_.value(in)->data(1).toUInt())return false;
 source=portItems_.value(out)->data(2).toString();filter=portItems_.value(in)->data(2).toString();slot=portItems_.value(in)->data(4).toInt();
 for(const auto&entry:auxiliary_.value(filter))if(entry.index==slot){
  if(entry.mode==2&&entry.bound==source)return false;
  for(const auto&src:entry.sources)if(src.id==source)return true;
 }
 return false;
}
bool FilterGraphView::compatibleWire(const QString&from,const QString&to)const{
 QString id,source;int target=-1;
 return wireDestination(from,to,id,target)||auxDestination(from,to,id,target,source);
}
void FilterGraphView::updatePortHighlights(){
 for(auto it=portItems_.begin();it!=portItems_.end();++it){
  auto*item=it.value();QString id;int destination=-1;
  const bool active=wireTag_.isEmpty()||it.key()==wireTag_||compatibleWire(wireTag_,it.key());
  item->setOpacity(active?1.0:.32);
  item->setBrush(QBrush(active?item->data(3).value<QColor>():palette().color(QPalette::Mid)));
  item->setPen(QPen(active&&!wireTag_.isEmpty()?palette().color(QPalette::Text):mix(palette().color(QPalette::Base),palette().color(QPalette::Text),.3),active&&!wireTag_.isEmpty()?2:1.3));
 }
}
void FilterGraphView::hideEvent(QHideEvent*e){cancelDrag();outputPreview_->stop();QGraphicsView::hideEvent(e);}
void FilterGraphView::showEvent(QShowEvent*e){
 QGraphicsView::showEvent(e);
 updateResponsiveWidth();
 if(widthDirty_&&!owner_.isEmpty()){widthDirty_=false;rebuild();if(autoFit_)fitWidth();}
 outputPreview_->start();
}
void FilterGraphView::cancelDrag(){
 if(dragId_.isEmpty()&&wireTag_.isEmpty()&&!middlePanning_)return;
 if(outputPreview_)outputPreview_->suspend();
 middlePanning_=false;panButton_=Qt::NoButton;middleMoved_=false;middleHeader_.clear();
 placing_=false;wireTag_.clear();wireHover_.clear();dragId_.clear();dragOwner_.clear();dragOrder_.clear();dropIndex_=-1;updatePortHighlights();viewport()->unsetCursor();viewport()->update();
}
QString FilterGraphView::titleAt(QPoint pos)const{
 const auto p=mapToScene(pos);
 for(auto*item:items(pos))if(auto*proxy=qgraphicsitem_cast<QGraphicsProxyWidget*>(item)){
  auto*w=proxy->widget();if(!w)continue;
  const auto id=proxy->data(6).toString();
  if(id=="@source"||id=="@output"){
   if(!freeLayout_)return {};
   auto *header=w->findChild<QWidget*>("aftermarket-graph-node-header",Qt::FindDirectChildrenOnly);
   const auto local=proxy->mapFromScene(p);
   if(header&&proxy->subWidgetRect(header).contains(local)){
    // The Output preview toggle remains a real button at editable zoom.
    for(auto *button:header->findChildren<QAbstractButton*>())
     if(proxy->subWidgetRect(button).contains(local))return {};
    return id;
   }
   return {};
  }
  for(auto it=cards_.cbegin();it!=cards_.cend();++it)if(it.value()==w){
   auto*title=w->findChild<QPushButton*>(controlName(it.key(),"select"));
   if(title&&proxy->subWidgetRect(title).contains(proxy->mapFromScene(p)))return it.key();
   return {};
  }
 }
 return {};
}
QString FilterGraphView::headerAt(QPoint pos)const{
 const auto point=mapToScene(pos);
 for(auto*item:items(pos))if(auto*proxy=qgraphicsitem_cast<QGraphicsProxyWidget*>(item)){
  auto*w=proxy->widget();if(!w)continue;
  for(auto it=cards_.cbegin();it!=cards_.cend();++it)if(it.value()==w){
   auto*header=w->findChild<QWidget*>("aftermarket-graph-node-header",Qt::FindDirectChildrenOnly);
   if(header&&proxy->subWidgetRect(header).contains(proxy->mapFromScene(point)))return it.key();
   return {};
  }
 }
 return {};
}
QString FilterGraphView::nodeAt(QPoint pos)const{
 for(auto*item:items(pos))if(auto*proxy=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
  return proxy->data(6).toString();
 return {};
}
void FilterGraphView::beginNodeDrag(const QString&id,QMouseEvent*e){
 if(!bounds_.contains(id)||(id.startsWith("@")&&!freeLayout_)){e->accept();return;}
 if(!id.startsWith("@")){if(select)select(owner_,id);setSelected(id);}
 outputPreview_->suspend();
 dragId_=id;dragOwner_=owner_;dragStart_=e->position().toPoint();dragOrder_.clear();
 for(const auto&r:rows_)dragOrder_.append(r.id);
 dropIndex_=dragOrder_.indexOf(id);placing_=freeLayout_;
 if(placing_){placementOrigin_=bounds_.value(id).topLeft();placementPreview_=placementOrigin_;placementStart_=mapToScene(e->position().toPoint());}
 setFocus(Qt::MouseFocusReason);viewport()->setCursor(Qt::ClosedHandCursor);e->accept();
}
void FilterGraphView::beginPan(QMouseEvent*e){
 cancelDrag();outputPreview_->suspend();middlePanning_=true;panButton_=e->button();middleMoved_=false;
 middleStart_=panLast_=e->position().toPoint();
 middleHeader_=panButton_==Qt::MiddleButton?headerAt(middleStart_):QString{};
 setFocus(Qt::MouseFocusReason);viewport()->setCursor(Qt::ClosedHandCursor);e->accept();
}
void FilterGraphView::openFilterPicker(){
 if(!addFilter||owner_.isEmpty()||!isVisible())return;
 if(auto*old=findChild<QDialog*>("aftermarket-graph-filter-picker")){old->raise();old->activateWindow();return;}
 const auto owner=owner_;const auto types=inspectorFilterTypes(owner);
 if(types.isEmpty()){if(layoutFeedback)layoutFeedback("No compatible filter types available.");return;}
 auto*dialog=new QDialog(this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setObjectName("aftermarket-graph-filter-picker");
 dialog->setWindowTitle("Add filter node");dialog->resize(460,400);
 auto*root=new QVBoxLayout(dialog);
 auto*search=new QLineEdit(dialog);search->setObjectName("aftermarket-graph-filter-search");search->setPlaceholderText("Search filter names or IDs…");search->setClearButtonEnabled(true);root->addWidget(search);
 auto*results=new QListWidget(dialog);results->setObjectName("aftermarket-graph-filter-results");root->addWidget(results,1);
 auto*buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,dialog);auto*ok=buttons->button(QDialogButtonBox::Ok);ok->setText("Add node");root->addWidget(buttons);
 auto populate=[types,results,ok](const QString&query){
  results->clear();const auto terms=query.simplified().split(' ',Qt::SkipEmptyParts);
  auto sorted=types;std::sort(sorted.begin(),sorted.end(),[](const auto&a,const auto&b){return QString::localeAwareCompare(a.name,b.name)<0;});
  for(const auto&type:sorted){
   const auto hay=type.name+" "+type.id;
   if(std::any_of(terms.begin(),terms.end(),[&](const QString&term){return !hay.contains(term,Qt::CaseInsensitive);}))continue;
   auto*item=new QListWidgetItem(type.name,results);item->setData(Qt::UserRole,type.id);item->setToolTip(type.id);
  }
  if(results->count())results->setCurrentRow(0);
  ok->setEnabled(results->currentItem()!=nullptr);
 };
 connect(search,&QLineEdit::textChanged,dialog,populate);
 connect(results,&QListWidget::currentItemChanged,dialog,[ok](QListWidgetItem*item){ok->setEnabled(item!=nullptr);});
 auto accept=[dialog,results]{if(results->currentItem())dialog->accept();};
 connect(buttons,&QDialogButtonBox::accepted,dialog,accept);connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
 connect(search,&QLineEdit::returnPressed,dialog,accept);
 connect(results,&QListWidget::itemActivated,dialog,[accept](QListWidgetItem*){accept();});
 connect(dialog,&QDialog::accepted,this,[this,owner,results]{
  if(owner_==owner&&isVisible()&&addFilter&&results->currentItem())addFilter(owner,results->currentItem()->data(Qt::UserRole).toString());
 });
 populate({});dialog->open();search->setFocus(Qt::OtherFocusReason);
}
void FilterGraphView::contextMenuEvent(QContextMenuEvent*e){
 const auto pos=e->pos();
 const bool overview=transform().m11()<.5;
 const auto id=overview?nodeAt(pos):titleAt(pos);
 // Leave editors' standard context menus (copy/paste etc.) untouched.
 if(!overview&&id.isEmpty()&&!items(pos).isEmpty()){QGraphicsView::contextMenuEvent(e);return;}
 if(owner_.isEmpty()){e->ignore();return;}
 cancelDrag();auto*menu=new QMenu(this);menu->setAttribute(Qt::WA_DeleteOnClose);
 const auto owner=owner_;
 auto action=[&](QString text,QString key,auto callback){
  auto*a=menu->addAction(text);a->setObjectName("aftermarket-graph-menu-"+key);
  connect(a,&QAction::triggered,this,[this,owner,callback]{if(owner_==owner&&isVisible())callback();});return a;
 };
 if(addFilter)action("Add filter node…","add",[this]{openFilterPicker();});
 if(id.startsWith("@")){
  action("Focus node","focus",[this,id]{focusNode(id);});
 }else if(!id.isEmpty()){
  auto choose=[this,owner,id]{if(!bounds_.contains(id))return false;if(select)select(owner,id);setSelected(id);return true;};
  action("Focus node","focus",[this,choose]{if(choose())focusSelected();});
  action("Native Filters…","native",[this,choose,owner]{if(choose()&&openNative)openNative(owner);});
  action("Node color…","color",[this,choose,owner,id]{
   if(!choose())return;
   if(auto*existing=findChild<QColorDialog*>("aftermarket-graph-node-color")){existing->raise();return;}
   auto*picker=new QColorDialog(nodeColors_.value(id,palette().color(QPalette::Highlight)),this);
   picker->setObjectName("aftermarket-graph-node-color");picker->setWindowTitle("Node accent color");
   picker->setOption(QColorDialog::DontUseNativeDialog);picker->setAttribute(Qt::WA_DeleteOnClose);
   connect(picker,&QColorDialog::colorSelected,this,[this,owner,id](const QColor&color){setNodeColor(owner,id,color);});
   picker->open();
  });
  auto*reset=action("Reset node color","color-reset",[this,owner,id]{setNodeColor(owner,id,{});});reset->setEnabled(nodeColors_.contains(id));
  if(removeFilter)action("Remove node…","remove",[this,choose,owner,id]{if(choose())removeFilter(owner,id);});
  menu->addSeparator();
 }
 action("Fit entire graph","fit",[this]{fitAll();});
 if((sourceMedia_&OBS_SOURCE_VIDEO)&&(!outputPreview_->nativeHost||outputPreview_->native)){
  auto *preview=action("Show output preview","output-preview",[this]{setOutputPreview(!outputPreview_->enabled);});
  preview->setCheckable(true);preview->setChecked(outputPreview_->enabled);
 }
 auto*mapAction=action("Show minimap","map",[this]{toggleMinimap();});mapAction->setCheckable(true);mapAction->setChecked(minimapEnabled_);
 if(freeLayout_)action("Tidy overlapping nodes","tidy",[this]{tidyLayout();});
 menu->popup(e->globalPos());e->accept();
}
void FilterGraphView::mousePressEvent(QMouseEvent*e){
 if(e->button()==Qt::MiddleButton){
  beginPan(e);return;
 }
 if(e->button()==Qt::LeftButton){
  const auto port=portAt(e->position().toPoint());
  if(!port.isEmpty()){
   outputPreview_->suspend();
   wireTag_=port;wireHover_.clear();wireCursor_=ports_.value(port);
   dragOwner_=owner_;dragStart_=e->position().toPoint();dragOrder_.clear();
   for(const auto&r:rows_)dragOrder_.append(r.id);
   updatePortHighlights();setFocus(Qt::MouseFocusReason);viewport()->setCursor(Qt::CrossCursor);viewport()->update();e->accept();return;
  }
  for(auto*item:items(e->position().toPoint())){
   const auto tag=item->data(0).toString();if(!tag.startsWith("am-drag:"))continue;
   const auto id=tag.mid(8);if(!bounds_.contains(id))continue;
   beginNodeDrag(id,e);return;
  }
  const auto title=titleAt(e->position().toPoint());if(!title.isEmpty()){beginNodeDrag(title,e);return;}
  // Pan blank space explicitly, even when the graph fits the viewport.
  // Do not forward the gesture to a nearby embedded property editor.
  bool onCard=false;
  for(auto*item:items(e->position().toPoint()))if(qgraphicsitem_cast<QGraphicsProxyWidget*>(item)){onCard=true;break;}
  if(!onCard){beginPan(e);return;}
  // Below half size the whole card is a drag target. Never forward a
  // press to a tiny embedded editor; zoom/focus to edit its properties.
  if(transform().m11()<.5){
   const auto id=nodeAt(e->position().toPoint());
   if(!id.isEmpty())beginNodeDrag(id,e);
   else e->accept();
   return;
  }
 }
 QGraphicsView::mousePressEvent(e);
}
void FilterGraphView::mouseDoubleClickEvent(QMouseEvent*e){
 if(e->button()==Qt::LeftButton&&transform().m11()<.5){
  cancelDrag();
  const auto id=nodeAt(e->position().toPoint());
  if(bounds_.contains(id)){
   if(!id.startsWith("@")){if(select)select(owner_,id);setSelected(id);}
   focusNode(id);e->accept();return;
  }
  e->accept();return;
 }
 QGraphicsView::mouseDoubleClickEvent(e);
}
void FilterGraphView::mouseMoveEvent(QMouseEvent*e){
 if(middlePanning_){
  if(!(e->buttons()&panButton_)){cancelDrag();e->accept();return;}
  const QPoint p=e->position().toPoint();
  if(!middleMoved_&&(p-middleStart_).manhattanLength()<QApplication::startDragDistance()){e->accept();return;}
  middleMoved_=true;autoFit_=false;
  const QPoint delta=p-panLast_;panLast_=p;
  const auto center=viewport()->rect().center();
  centerCanvas(mapToScene(center-delta));
  e->accept();return;
 }
 if(!wireTag_.isEmpty()){
  wireCursor_=mapToScene(e->position().toPoint());wireHover_=portAt(e->position().toPoint());
  viewport()->update();e->accept();return;
 }
 if(dragId_.isEmpty()){if(transform().m11()<.5&&e->buttons()&Qt::LeftButton)e->accept();else QGraphicsView::mouseMoveEvent(e);return;}
 const auto p=mapToScene(e->position().toPoint());
 if(placing_){
  const auto target=placementOrigin_+p-placementStart_;
  placementPreview_=QPointF(std::clamp(target.x(),-100000.0,100000.0),std::clamp(target.y(),-100000.0,100000.0));
  viewport()->update();e->accept();return;
 }
 int index=0;
 for(const auto&r:rows_){
  if(r.id==dragId_)continue;
  auto c=bounds_.value(r.id).center();
  if((horizontal_?p.x():p.y())<(horizontal_?c.x():c.y()))break;
  ++index;
 }
 dropIndex_=index;viewport()->update();e->accept();
}
void FilterGraphView::mouseReleaseEvent(QMouseEvent*e){
 if(middlePanning_){
  if(e->button()==panButton_){
   const auto id=middleHeader_;
   const bool click=!middleMoved_&&(e->position().toPoint()-middleStart_).manhattanLength()<QApplication::startDragDistance()&&!id.isEmpty()&&headerAt(e->position().toPoint())==id;
   cancelDrag();
   if(click)setNodeExpanded(id,!showsSettings(id,rows_.size()));
  }
  e->accept();return;
 }
 if(!wireTag_.isEmpty()){
  QString id;int target=-1;
  const bool valid=e->button()==Qt::LeftButton&&viewport()->rect().contains(e->position().toPoint())&&
   wireDestination(wireTag_,portAt(e->position().toPoint()),id,target);
  QString auxFilter,auxSource;int auxSlot=-1;
  const bool auxValid=e->button()==Qt::LeftButton&&viewport()->rect().contains(e->position().toPoint())&&auxDestination(wireTag_,portAt(e->position().toPoint()),auxFilter,auxSlot,auxSource);
  const auto auxRevision=revisions_.value(auxFilter);
  const auto owner=dragOwner_;const auto expected=dragOrder_;
  cancelDrag();if(valid&&reorder)reorder(owner,id,expected,target);
  else if(auxValid&&bindAux){bindAux(owner,auxFilter,auxSlot,auxSource,auxRevision);queueSettingsSync(auxFilter);}
  e->accept();return;
 }
 if(dragId_.isEmpty()){if(transform().m11()<.5&&e->button()==Qt::LeftButton)e->accept();else QGraphicsView::mouseReleaseEvent(e);return;}
 const auto id=dragId_,owner=dragOwner_;const auto expected=dragOrder_;const int target=dropIndex_;
 if(placing_){
  const bool moved=(e->position().toPoint()-dragStart_).manhattanLength()>=QApplication::startDragDistance();
  const auto preview=placementPreview_;cancelDrag();
  if(e->button()==Qt::LeftButton&&moved&&owner_==owner&&viewport()->rect().contains(e->position().toPoint())){
   if(!placementClear(id,preview)){
    if(layoutFeedback)layoutFeedback("Node would overlap another node. Choose an empty position.");
    e->accept();return;
   }
   const auto old=positions_;positions_.insert(id,preview);
   if(!saveLayout()){positions_=old;if(layoutFeedback)layoutFeedback("Could not save graph layout.");}
   else {if(layoutFeedback)layoutFeedback("Node position saved; filter order unchanged.");queueRebuild();}
  }
  e->accept();return;
 }
 const bool moved=(e->position().toPoint()-dragStart_).manhattanLength()>=QApplication::startDragDistance();
 cancelDrag();
 if(e->button()==Qt::LeftButton&&moved&&viewport()->rect().contains(e->position().toPoint())&&target>=0&&target!=expected.indexOf(id)&&reorder)
  reorder(owner,id,expected,target);
 e->accept();
}
void FilterGraphView::keyPressEvent(QKeyEvent*e){
 if(e->key()==Qt::Key_Escape&&(!dragId_.isEmpty()||!wireTag_.isEmpty()||middlePanning_)){cancelDrag();e->accept();return;}
 QGraphicsView::keyPressEvent(e);
}
void FilterGraphView::drawForeground(QPainter*p,const QRectF&){
 if(!wireTag_.isEmpty()){
  const auto a=ports_.value(wireTag_);
  const auto b=ports_.value(wireHover_,wireCursor_);
  QString id;int target;
  const bool valid=compatibleWire(wireTag_,wireHover_);
  const QColor color=portItems_.contains(wireTag_)?portItems_.value(wireTag_)->data(3).value<QColor>():palette().color(QPalette::Text);
  QPen pen=linkPen(!wireHover_.isEmpty()&&!valid?palette().color(QPalette::Mid):color,!valid,2.6);
  pen.setCosmetic(true);p->setPen(pen);
  auto tangent=[this](const QString&tag){
   if(tag.startsWith("am-aux-out:"))return horizontal_?QPointF(0,1):QPointF(-1,0);
   if(tag.startsWith("am-aux-in:"))return horizontal_?QPointF(-1,0):QPointF(1,0);
   const qreal sign=tag.startsWith("am-in:")?-1:1;
   return horizontal_?QPointF(sign,0):QPointF(0,sign);
  };
  const auto direction=tangent(wireTag_);
  const auto path=linkCurve(a,b,direction,wireHover_.isEmpty()?-direction:tangent(wireHover_));
  p->drawPath(path);if(valid){p->setBrush(Qt::NoBrush);p->drawEllipse(b,8,8);}return;
 }
 if(placing_&&!dragId_.isEmpty()){
  const auto original=bounds_.value(dragId_);
  QRectF ghost(placementPreview_,original.size());
  const bool clear=placementClear(dragId_,placementPreview_);
  QColor accent=palette().color(clear?QPalette::Highlight:QPalette::Mid);
  QColor fill=accent;fill.setAlpha(40);
  QPen pen(accent,2,clear?Qt::DashLine:Qt::DotLine);pen.setCosmetic(true);
  p->setPen(pen);p->setBrush(fill);p->drawRoundedRect(ghost,5,5);
  p->setBrush(Qt::NoBrush);return;
 }
 if(dragId_.isEmpty()||dropIndex_<0)return;
 QList<QRectF> others;for(const auto&r:rows_)if(r.id!=dragId_)others.append(bounds_.value(r.id));
 if(others.isEmpty())return;
 const bool end=dropIndex_>=others.size();const auto r=end?others.last():others[dropIndex_];
 QPen pen(palette().color(QPalette::Highlight),3);pen.setCosmetic(true);p->setPen(pen);
 if(horizontal_){qreal x=end?r.right()+gap/2:r.left()-gap/2;p->drawLine(QPointF(x,r.top()),QPointF(x,r.bottom()));}
 else{qreal y=end?r.bottom()+gap/2:r.top()-gap/2;p->drawLine(QPointF(r.left(),y),QPointF(r.right(),y));}
}
void FilterGraphView::drawBackground(QPainter*p,const QRectF&r){
 const auto bg=mix(palette().color(QPalette::Window),palette().color(QPalette::Base),.35);
 p->fillRect(r,bg);QColor dot=mix(bg,palette().color(QPalette::Text),.18);
 QPen grid(dot,1.5,Qt::SolidLine,Qt::RoundCap);grid.setCosmetic(true);p->setPen(grid);
 const qreal step=22*std::pow(2.0,std::max(0.0,std::ceil(std::log2(0.5/std::max(transform().m11(),0.0001)))));
 for(qreal y=std::floor(r.top()/step)*step;y<=r.bottom();y+=step)
  for(qreal x=std::floor(r.left()/step)*step;x<=r.right();x+=step)p->drawPoint(QPointF(x,y));
}
}
