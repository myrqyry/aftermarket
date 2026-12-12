#include "native-plugin-icons.h"
#include "plugin-theme-icons.h"
#include "plugin-theme-fixture.h"
#include <QApplication>
#include <QListWidget>
#include <QLabel>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QDialog>
#include <QTemporaryDir>
#include <iostream>
#include <limits>
#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAILED "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
class SourceTree:public QListWidget{
 Q_OBJECT
 public:using QListWidget::QListWidget;};
class SourceTreeItem:public QWidget{
 Q_OBJECT
 public:using QWidget::QWidget;};
class VisibilityItemWidget:public QWidget{
 Q_OBJECT
 public:using QWidget::QWidget;};
class OBSBasicFilters:public QDialog{
 Q_OBJECT
 public:using QDialog::QDialog;};
class OBSSourceLabel:public QLabel{
 Q_OBJECT
 public:using QLabel::QLabel;};
int main(int argc,char**argv){
 QApplication app(argc,argv);
 QTemporaryDir tmp;REQUIRE(writePluginThemeFixture(tmp.path()));
 {
  augment::PluginThemeIcons registry;
  const auto base=registry.source("source-clone");
  REQUIRE(base.valid());
  REQUIRE(registry.source("source-clone","source-clone_v2").light.endsWith("audio-monitor.svg"));
  REQUIRE(registry.source("source-clone","source-clone_v3")==base);
  REQUIRE(registry.source("source-clone","unknown")==base);
  REQUIRE(!registry.source("unknown","unknown").valid());
  const auto mask=base.tinted(QColor("#804080c0"),QSize(16,16),1.5);
  REQUIRE(mask.size()==QSize(24,24)&&mask.devicePixelRatio()==1.5);
  const auto pixel=mask.toImage().pixelColor(12,12),ink=QColor("#804080c0");
  REQUIRE(pixel.alpha()==ink.alpha());
  // Premultiplied 8-bit Qt storage rounds straight RGB on conversion.
  REQUIRE(qAbs(pixel.red()-ink.red())<=1&&qAbs(pixel.green()-ink.green())<=1&&qAbs(pixel.blue()-ink.blue())<=1);
  REQUIRE(base.tinted(Qt::red,QSize(16,16),0).isNull());
  REQUIRE(base.tinted(Qt::red,QSize(1024,1024),1).isNull());
  REQUIRE(base.tinted(Qt::red,QSize(16,16),std::numeric_limits<qreal>::infinity()).isNull());
 }

 SourceTree sources;sources.setObjectName("sources");
 auto addSource=[&](QString name){
  auto *item=new QListWidgetItem(name,&sources);item->setData(Qt::AccessibleTextRole,name);
  auto *row=new SourceTreeItem;auto *layout=new QHBoxLayout(row);
  auto *icon=new QLabel(row);icon->setProperty("class","source-icon");
  QPixmap pix(16,16);pix.fill(Qt::red);icon->setPixmap(pix);layout->addWidget(icon);
  layout->addWidget(new OBSSourceLabel(name,row));layout->addWidget(new QCheckBox(row));sources.setItemWidget(item,row);return icon;
 };
 auto *mapped=addSource("actual source");auto *unknown=addSource("source-clone");auto *stock=addSource("ordinary color");
 OBSBasicFilters dialog;auto *dl=new QHBoxLayout(&dialog);auto *filters=new QListWidget(&dialog);filters->setObjectName("effectFilters");dl->addWidget(filters);
 auto *item=new QListWidgetItem(filters);auto *row=new VisibilityItemWidget;auto *layout=new QHBoxLayout(row);
 auto *check=new QCheckBox(row);layout->addWidget(check);auto *name=new OBSSourceLabel("arbitrary name",row);layout->addWidget(name);filters->setItemWidget(item,row);
 sources.show();dialog.show();app.processEvents(); sources.clearSelection();
 {
  augment::NativePluginIcons icons([](const QString &name){return name=="actual source"?QString("source-clone"):name=="ordinary color"?QString("color_source"):QString{};},[](const QVariant &v){return v.toString();});
  item->setData(Qt::UserRole,"source_record_filter");
  icons.refresh();
  REQUIRE(mapped->pixmap().toImage().pixelColor(8,8)!=Qt::red);
  REQUIRE(unknown->pixmap().toImage().pixelColor(8,8)==Qt::red);
  auto *stockName=stock->parentWidget()->findChild<OBSSourceLabel*>();
  REQUIRE(stockName);
  auto stockPalette=stockName->palette();
  stockPalette.setColor(stockName->foregroundRole(),QColor("#9874c1"));
  stockPalette.setColor(QPalette::Disabled,stockName->foregroundRole(),QColor("#7c7569"));
  stockName->setPalette(stockPalette);icons.refresh();
  REQUIRE(stock->pixmap().toImage().pixelColor(8,8)==QColor("#9874c1"));
  stockName->setEnabled(false);icons.refresh();
  REQUIRE(stock->pixmap().toImage().pixelColor(8,8)==QColor("#7c7569"));
  stockName->setEnabled(true);
  QPixmap replacement(12,12);replacement.fill(Qt::blue);stock->setPixmap(replacement);icons.refresh();
  REQUIRE(stock->pixmap().size()==QSize(12,12));
  REQUIRE(stock->pixmap().toImage().pixelColor(6,6)==QColor("#9874c1"));

  auto *added=row->findChild<QLabel*>("aftermarket-native-filter-icon");REQUIRE(added);
  REQUIRE(layout->indexOf(added)==1&&layout->indexOf(check)==0&&layout->indexOf(name)==2);
  REQUIRE(!added->pixmap().isNull());
  auto *mappedName=mapped->parentWidget()->findChild<OBSSourceLabel*>();REQUIRE(mappedName);
  auto pal=mappedName->palette();pal.setColor(mappedName->foregroundRole(),QColor("#ebdbb2"));pal.setColor(QPalette::HighlightedText,QColor("#355067"));pal.setColor(QPalette::Disabled,mappedName->foregroundRole(),QColor("#827569"));mappedName->setPalette(pal);
  sources.setCurrentRow(0);icons.refresh();
  REQUIRE(mapped->pixmap().toImage().pixelColor(8,8)==QColor("#ebdbb2"));
  sources.clearSelection();icons.refresh();
  REQUIRE(mapped->pixmap().toImage().pixelColor(8,8)==QColor("#ebdbb2"));
  pal.setColor(QPalette::Active,mappedName->foregroundRole(),QColor("#d8dee9"));pal.setColor(QPalette::Inactive,mappedName->foregroundRole(),QColor("#d8dee9"));mappedName->setPalette(pal);app.processEvents();
  REQUIRE(mapped->pixmap().toImage().pixelColor(8,8)==QColor("#d8dee9"));
  sources.setEnabled(false);app.processEvents();
  REQUIRE(mapped->pixmap().toImage().pixelColor(8,8)==QColor("#827569"));
  sources.setEnabled(true);app.processEvents();
  item->setData(Qt::UserRole,"unknown");icons.refresh();
  REQUIRE(!row->findChild<QLabel*>("aftermarket-native-filter-icon"));
  item->setData(Qt::UserRole,"source_record_filter");icons.refresh();
  REQUIRE(row->findChild<QLabel*>("aftermarket-native-filter-icon"));
 }
 REQUIRE(mapped->pixmap().toImage().pixelColor(8,8)==Qt::red);
 REQUIRE(stock->pixmap().toImage().pixelColor(6,6)==Qt::blue);
 REQUIRE(!row->findChild<QLabel*>("aftermarket-native-filter-icon"));
 REQUIRE(layout->indexOf(check)==0&&layout->indexOf(name)==1);
 std::cout<<"Native plugin row decoration and restoration verified\n";
}
#include "native-plugin-icons-test.moc"
