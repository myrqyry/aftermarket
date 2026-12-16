#include <QLabel>
#include "shared-inspector/transform-editor.hpp"
#include <QApplication>
#include <QScrollBar>
#include <QMouseEvent>
#define CHECK(x) do{if(!(x)){qCritical("failed: %s",#x);return 1;}}while(false)
int main(int argc,char**argv){
 QApplication app(argc,argv);
 loam_inspector::TransformEditor editor;
 loam_inspector::TransformState state;state.info.bounds_type=OBS_BOUNDS_SCALE_INNER;state.info.bounds.x=640;state.info.scale.y=0.000000123456f;
 editor.load(state,false);editor.resize(300,370);editor.show();
 auto*area=editor.findChild<QScrollArea*>("transformScroll");CHECK(area);
 auto*pos=editor.findChild<QDoubleSpinBox*>("positionX");CHECK(pos);
 auto font=editor.font();auto wide=font;wide.setPixelSize(30);editor.setFont(wide);
 for(int width:{300,250}){
  editor.setFixedWidth(width);for(int i=0;i<6;++i)app.processEvents();
  qInfo("width=%d minimum=%d viewport=%d",width,area->widget()->minimumSizeHint().width(),area->viewport()->width());
  CHECK(area->widget()->minimumSizeHint().width()<=area->viewport()->width());CHECK(area->horizontalScrollBar()->maximum()==0);
 }
 auto*form=static_cast<QFormLayout*>(area->widget()->layout());auto*labelItem=form->itemAt(7,QFormLayout::LabelRole);
 CHECK(labelItem);auto*label=qobject_cast<QLabel*>(labelItem->widget());auto*check=qobject_cast<QCheckBox*>(form->itemAt(7,QFormLayout::FieldRole)->widget());
 CHECK(label&&check&&label->buddy()==check&&check->accessibleName()=="Crop to bounds");
 CHECK(label->text()==check->accessibleName());
 const bool original=check->isChecked();QMouseEvent release(QEvent::MouseButtonRelease,QPointF(label->rect().center()),QPointF(label->mapToGlobal(label->rect().center())),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);QApplication::sendEvent(label,&release);CHECK(check->isChecked()!=original);check->setChecked(original);
 editor.setFixedWidth(300);editor.setFont(font);for(int i=0;i<6;++i)app.processEvents();
 CHECK(static_cast<QBoxLayout*>(pos->parentWidget()->layout())->direction()==QBoxLayout::LeftToRight);
 CHECK(!editor.dirty());pos->setValue(42);CHECK(editor.draft().info.pos.x==42&&editor.draft().info.scale.y==state.info.scale.y);
 auto preset=state;preset.info.scale.y=0;editor.setDraft(preset);CHECK(editor.dirty()&&editor.draft().encode()==preset.encode());
 editor.load(state,true);CHECK(!pos->isEnabled()&&!editor.dirty());return 0;
}
