#include "property-columns.h"
#include "property-sections.h"
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QApplication>
#include <QDialog>
#include <QScrollArea>
#include <QScrollBar>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSpinBox>
#include <QSlider>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QGroupBox>
#include <QGridLayout>
#include <QImage>
#include <QPointer>
#include <QPainter>
#include <iostream>
class OBSPropertiesView:public QScrollArea{
 Q_OBJECT
 public:using QScrollArea::QScrollArea;
};
class OBSBasicProperties:public QDialog{
 Q_OBJECT
 public:using QDialog::QDialog;
};
#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
int main(int argc,char **argv){
 QApplication app(argc,argv);app.setStyle("Fusion");
 OBSBasicProperties dialog;
 auto *outer=new QVBoxLayout(&dialog);
 auto *view=new OBSPropertiesView(&dialog);outer->addWidget(view);view->setWidgetResizable(true);
 auto *container=new QWidget;container->setObjectName("PropertiesContainer");
 auto *form=new QFormLayout(container);form->setVerticalSpacing(12);
 QList<QSpinBox*> spins;
 for(int i=0;i<6;++i){
  auto *spin=new QSpinBox;spin->setValue(i+11);spins.append(spin);
  auto *pair=new QHBoxLayout;pair->addWidget(new QSlider(Qt::Horizontal));pair->addWidget(spin);
  form->addRow(QString("Param %1").arg(i),pair);
 }
 auto *path=new QLineEdit("unchanged");form->addRow("File",path);
 auto *hidden=new QSpinBox;form->addRow("Hidden",hidden);form->setRowVisible(7,false);
 view->setWidget(container);
 augment::PropertyColumns columns;
 auto settle=[&]{for(int i=0;i<8;++i)app.processEvents();};
 auto dividers=[&](QWidget *w){return w->findChildren<QWidget*>("aftermarket-property-row-divider");};
 dialog.resize(470,480);dialog.show();settle();
 REQUIRE(form->rowCount()==8&&dividers(container).isEmpty());
 auto *firstLabel=qobject_cast<QLabel*>(form->itemAt(0,QFormLayout::LabelRole)->widget());
 REQUIRE(firstLabel&&firstLabel->geometry().bottom()<spins[0]->geometry().top());
 auto gap=[](QWidget*label,QWidget*control){return control->geometry().top()-label->geometry().bottom()-1;};
 auto *secondLabel=qobject_cast<QLabel*>(form->itemAt(1,QFormLayout::LabelRole)->widget());
 REQUIRE(secondLabel&&secondLabel->contentsMargins().top()>=3);
 REQUIRE(gap(firstLabel,spins[0])<=3);


 // Earlier Auto breakpoints: a compact native form should not wait for
 // 680/1020 usable pixels to use a second/third column.
 dialog.resize(620,480);settle();
 REQUIRE(spins[0]->y()==spins[1]->y()&&spins[0]->x()<spins[1]->x());
 REQUIRE(firstLabel->geometry().bottom()<spins[0]->geometry().top());
 REQUIRE(gap(firstLabel,spins[0])<=3);


 REQUIRE(spins[2]->y()>spins[0]->y());
 REQUIRE(dividers(container).size()==2);
 auto *packedGrid=container->findChild<QGridLayout*>("aftermarket-property-columns");
 REQUIRE(packedGrid&&packedGrid->cellRect(2,0).height()>=4);
 for(auto *line:dividers(container)){
  REQUIRE(line->height()==1&&line->isVisible()&&line->focusPolicy()==Qt::NoFocus);
  REQUIRE(line->testAttribute(Qt::WA_TransparentForMouseEvents));
  REQUIRE(line->width()>container->width()/2);
 }
 auto *line=dividers(container).first();
 auto sample=[&](QColor ink){
  auto pal=container->palette();pal.setColor(QPalette::WindowText,ink);container->setPalette(pal);settle();
  QImage image(line->size(),QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
  QPainter painter(&image);line->render(&painter,QPoint(),QRegion(),QWidget::DrawChildren);painter.end();
  return image.pixelColor(line->width()/2,0);
 };
 const auto originalPalette=container->palette();
 auto lightInk=sample(Qt::white),darkInk=sample(Qt::black);
 REQUIRE(lightInk.alpha()>=20&&lightInk.alpha()<=45&&darkInk.alpha()==lightInk.alpha());
 REQUIRE(lightInk.red()>220&&darkInk.red()<30);
 container->setPalette(originalPalette);settle();
 REQUIRE(view->horizontalScrollBar()->maximum()==0);
 // Showing a scrollbar or changing a native field's size hint is not a
 // window resize. Keep the original grid rather than re-packing settings.
 QPointer<QGridLayout> stableGrid=packedGrid;
 view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);settle();
 REQUIRE(stableGrid&&stableGrid==container->findChild<QGridLayout*>("aftermarket-property-columns"));
 spins[0]->setRange(0,10000000);spins[0]->setValue(1000000);settle();
 REQUIRE(stableGrid&&stableGrid==container->findChild<QGridLayout*>("aftermarket-property-columns"));
 view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);settle();
 REQUIRE(stableGrid);spins[0]->setRange(0,99);spins[0]->setValue(11);
 dialog.resize(910,480);settle();
 REQUIRE(spins[0]->y()==spins[1]->y()&&spins[1]->y()==spins[2]->y());
 REQUIRE(spins[0]->x()<spins[1]->x()&&spins[1]->x()<spins[2]->x());
 REQUIRE(spins[3]->y()>spins[0]->y()&&dividers(container).size()==1);
 REQUIRE(view->horizontalScrollBar()->maximum()==0);
 dialog.resize(620,480);settle();
 REQUIRE(spins[2]->y()>spins[0]->y()&&spins[0]->y()==spins[1]->y());
 dialog.resize(470,480);settle();
 REQUIRE(form->rowCount()==8&&spins[0]->y()<spins[1]->y()&&dividers(container).isEmpty());
 dialog.resize(1050,480);settle();
 REQUIRE(spins[0]->y()==spins[1]->y()&&spins[0]->x()<spins[1]->x());
 REQUIRE(path->y()>spins[5]->y()&&hidden->isHidden());
 REQUIRE(spins[0]->value()==11&&spins[5]->value()==16);
 int changes=0;QObject::connect(spins[0],&QSpinBox::valueChanged,[&]{++changes;});spins[0]->setValue(42);
 REQUIRE(changes==1);
 columns.setMode(1);settle();
 REQUIRE(form->rowCount()==8&&spins[0]->y()<spins[1]->y()&&spins[0]->value()==42);
 REQUIRE(form->rowWrapPolicy()!=QFormLayout::WrapAllRows);
 REQUIRE(form->verticalSpacing()==12);
 REQUIRE(secondLabel->contentsMargins().top()==0);
 REQUIRE(firstLabel->geometry().top()<=spins[0]->geometry().bottom()&&firstLabel->geometry().bottom()>=spins[0]->geometry().top());

 REQUIRE(hidden->isHidden());
 columns.setMode(2);settle();REQUIRE(spins[0]->y()==spins[1]->y());
 dialog.resize(450,480);settle();REQUIRE(form->rowCount()==8);
 dialog.resize(1050,480);settle();REQUIRE(spins[0]->y()==spins[1]->y());
 auto *replacement=new QWidget;replacement->setObjectName("PropertiesContainer");
 auto *next=new QFormLayout(replacement);
 auto *a=new QSpinBox;auto *b=new QSpinBox;next->addRow("A",a);next->addRow("B",b);
 view->setWidget(replacement);settle();REQUIRE(a->y()==b->y());
 columns.setMode(1);settle();REQUIRE(next->rowCount()==2&&a->y()<b->y());
 auto *colors=new QWidget;colors->setObjectName("PropertiesContainer");
 auto *colorForm=new QFormLayout(colors);
 QList<QPushButton*> buttons;
 for(int i=0;i<2;++i){
  auto *layout=new QHBoxLayout;
  auto *swatch=new QLabel("#ff0055");swatch->setFrameStyle(QFrame::Sunken|QFrame::Panel);swatch->setStyleSheet("background-color :#ff0055; color: #ffffff;");
  auto *button=new QPushButton("Select color");buttons.append(button);
  layout->addWidget(swatch);layout->addWidget(button);
  colorForm->addRow("Tint",layout);
 }
 auto *firstGroup=new QGroupBox("Group A");
 auto *secondGroup=new QGroupBox("Group B");
 for(auto *group:{firstGroup,secondGroup}){
  auto *native=new QFormLayout(group);native->addRow("Amount",new QSpinBox);
  colorForm->addRow(group);
 }
 augment::PropertySections sections;sections.setEnabled(true);
 view->setWidget(colors);columns.setMode(2);settle();
 REQUIRE(buttons[0]->y()==buttons[1]->y()&&buttons[0]->x()<buttons[1]->x());
 REQUIRE(firstGroup->y()==secondGroup->y()&&firstGroup->x()<secondGroup->x());
 auto *toggle=firstGroup->findChild<QToolButton*>("aftermarket-group-toggle");REQUIRE(toggle);
 toggle->click();settle();REQUIRE(sections.collapsed(firstGroup));
 columns.setMode(1);settle();REQUIRE(colorForm->rowCount()==4&&sections.collapsed(firstGroup));
 REQUIRE(firstGroup->y()<secondGroup->y());
 toggle->click();settle();REQUIRE(!sections.collapsed(firstGroup));

 // A full-width section must get its own responsive layout; use
 // available group width, not the outer viewport for nested sections.
 auto *groupContainer=new QWidget;groupContainer->setObjectName("PropertiesContainer");
 auto *groupOuter=new QFormLayout(groupContainer);
 auto *camera=new QGroupBox("Camera Controls");
 auto *cameraForm=new QFormLayout(camera);
 QList<QSpinBox*> cameraSpins;
 for(int i=0;i<6;++i){
  auto *pair=new QHBoxLayout;pair->addWidget(new QSlider(Qt::Horizontal));
  auto *spin=new QSpinBox;spin->setValue(i+20);cameraSpins.append(spin);pair->addWidget(spin);
  cameraForm->addRow(QString("Camera %1").arg(i),pair);
 }
 auto *secret=new QSpinBox;cameraForm->addRow("Hidden",secret);cameraForm->setRowVisible(6,false);
 groupOuter->addRow(camera);
 view->setWidget(groupContainer);columns.setMode(2);dialog.resize(1000,560);settle();
 REQUIRE(cameraSpins[0]->y()==cameraSpins[1]->y()&&cameraSpins[0]->x()<cameraSpins[1]->x());
 REQUIRE(secret->isHidden());
 auto *cameraToggle=camera->findChild<QToolButton*>("aftermarket-group-toggle");REQUIRE(cameraToggle);
 cameraToggle->click();settle();
 for(auto *spin:cameraSpins)REQUIRE(spin->isHidden());
 REQUIRE(dividers(camera).size()==2);for(auto *line:dividers(camera))REQUIRE(line->isHidden());
 columns.setMode(1);settle();
 REQUIRE(cameraForm->rowCount()==7&&dividers(camera).isEmpty());
 for(auto *spin:cameraSpins)REQUIRE(spin->isHidden());
 cameraToggle->click();settle();
 for(int i=0;i<6;++i)REQUIRE(cameraSpins[i]->isVisible()&&cameraSpins[i]->value()==i+20);
 REQUIRE(secret->isHidden());
 columns.setMode(2);settle();
 REQUIRE(cameraSpins[0]->y()==cameraSpins[1]->y());
 dialog.resize(460,560);settle();
 REQUIRE(cameraForm->rowCount()==7&&cameraSpins[0]->y()<cameraSpins[1]->y());
 REQUIRE(secret->isHidden());
 dialog.resize(1000,560);settle();
 REQUIRE(cameraSpins[0]->y()==cameraSpins[1]->y());
 cameraToggle->click();settle();sections.setEnabled(false);settle();
 for(auto *spin:cameraSpins)REQUIRE(spin->isVisible());
 REQUIRE(secret->isHidden());

 // Separate compact runs with unequal labels and field minimums
 // should share the same column boundaries and editor origins.
 auto *aligned=new QWidget;aligned->setObjectName("PropertiesContainer");
 auto *alignedForm=new QFormLayout(aligned);
 QList<QSlider*> sliders;
 QList<QLabel*> labels;
 for(int i=0;i<8;++i){
  if(i==4)alignedForm->addRow("Path",new QLineEdit("native wide row"));
  auto *label=new QLabel(QStringList{"Gain","Exposure time","Hue","Gamma","Contrast","Pan","Offset","Sharpness"}[i]);
  labels.append(label);
  auto *slider=new QSlider(Qt::Horizontal);sliders.append(slider);
  auto *spin=new QSpinBox;spin->setMinimumWidth(i==1?90:55);
  auto *pair=new QHBoxLayout;pair->addWidget(slider,1);pair->addWidget(spin);
  alignedForm->addRow(label,pair);
 }
 auto *longLabel=new QLabel("A deliberately unusually long property label that must not consume the compact columns");
 auto *longField=new QSpinBox;alignedForm->addRow(longLabel,longField);
 view->setWidget(aligned);dialog.resize(1000,560);settle();
 REQUIRE(sliders[0]->y()==sliders[1]->y());
 REQUIRE(sliders[4]->y()==sliders[5]->y());
 REQUIRE(sliders[0]->x()==sliders[2]->x()&&sliders[0]->x()==sliders[4]->x()&&sliders[0]->x()==sliders[6]->x());
 REQUIRE(sliders[1]->x()==sliders[3]->x()&&sliders[1]->x()==sliders[5]->x()&&sliders[1]->x()==sliders[7]->x());
 auto grids=aligned->findChildren<QGridLayout*>("aftermarket-property-columns");
 REQUIRE(grids.size()==2);
 for(auto *grid:grids){
  REQUIRE(qAbs(grid->cellRect(0,0).width()-grid->cellRect(0,1).width())<=1);
  REQUIRE(grid->cellRect(0,0).width()==grid->cellRect(1,0).width());
 }
 REQUIRE(alignedForm->labelForField(longField)==longLabel);
 columns.setMode(1);settle();REQUIRE(alignedForm->rowCount()==10);
 for(int i=0;i<8;++i)REQUIRE(labels[i]->parentWidget()==aligned);

 // Realistic wide filter: longer labels, large native combo choices,
 // and wide path rows interspersed with numerical controls.
 auto *filter=new QWidget;filter->setObjectName("PropertiesContainer");
 auto *ff=new QFormLayout(filter);
 auto *engine=new QComboBox;engine->addItem("Nemotron 3.5 ASR (streaming GPU / CPU)");
 ff->addRow("Speech recognition engine",engine);
 auto *modelPath=new QLineEdit("model.gguf");ff->addRow("Model",modelPath);
 auto *device=new QComboBox;device->addItem("Auto (GPU when available, CPU fallback)");
 auto *caption=new QComboBox;caption->addItem("Text (FreeType 2)");
 ff->addRow("Compute device",device);ff->addRow("Caption text source",caption);
 QList<QSpinBox*> timings;
 for(const auto &name:QStringList{"Energy gate (dBFS)","End-of-phrase silence (ms)","Maximum phrase (ms)","Caption hold (ms)","Caption history (lines)"}){
  auto *spin=new QSpinBox;spin->setRange(0,100000);timings.append(spin);
  ff->addRow(name,spin);
 }
 view->setWidget(filter);columns.setMode(0);dialog.resize(1100,600);settle();
 REQUIRE(device->y()==caption->y()&&device->x()<caption->x());
 REQUIRE(timings[0]->y()==timings[1]->y()||timings[1]->y()==timings[2]->y());
 REQUIRE(view->horizontalScrollBar()->maximum()==0);
 REQUIRE(ff->labelForField(modelPath)!=nullptr);
 columns.setMode(1);settle();REQUIRE(ff->rowCount()==9);
 // The same schema can be rebuilt by native OBS after changing a value.
 columns.setMode(0);dialog.resize(510,560);settle();
 columns.setColumnWidth(280);settle();
 auto makeReload=[&](bool wideChoice){
   auto *c=new QWidget;c->setObjectName("PropertiesContainer");
   auto *f=new QFormLayout(c);
   for(int n=0;n<6;++n){
    auto *combo=new QComboBox;combo->setObjectName(QString("reload-%1").arg(n));
    combo->addItem(n==0&&wideChoice?"A very long choice that changes the native minimum size":"Short");
    f->addRow(QString("Setting %1").arg(n),combo);
   }
   return c;
 };
 auto *initialReload=makeReload(false);view->setWidget(initialReload);settle();
 REQUIRE(initialReload->findChildren<QGridLayout*>("aftermarket-property-columns").isEmpty());
 columns.setColumnWidth(200);settle();
 auto *initialGrid=initialReload->findChild<QGridLayout*>("aftermarket-property-columns");
 REQUIRE(initialGrid&&initialGrid->columnCount()==2);
 auto *replacementReload=makeReload(true);view->setWidget(replacementReload);settle();
 auto *reloadGrid=replacementReload->findChild<QGridLayout*>("aftermarket-property-columns");
 REQUIRE(reloadGrid&&reloadGrid->columnCount()==2);
 REQUIRE(reloadGrid->itemAtPosition(1,0)->widget()==replacementReload->findChild<QComboBox*>("reload-0"));
 REQUIRE(columns.columnWidth()==200);
 columns.setColumnWidth(100);REQUIRE(columns.columnWidth()==200);
 dialog.resize(750,560);settle();
 REQUIRE(replacementReload->findChild<QGridLayout*>("aftermarket-property-columns"));

 std::cout<<"PROPERTY_COLUMNS_PASS\n";
}
#include "property-columns-test.moc"
