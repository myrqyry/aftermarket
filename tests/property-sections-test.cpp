#include "property-sections.h"
#include <QApplication>
#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <iostream>
#include <QTemporaryDir>
#include <QSettings>
#include <QPointer>
#include <QEventLoop>
#include <QTimer>

// Reproduce OBS's meta-object identity without linking its private frontend classes.
class OBSPropertiesView : public QScrollArea {
    Q_OBJECT
public:
    using QScrollArea::QScrollArea;
};
#define REQUIRE(x) do {if(!(x)){std::cerr<<"FAILED "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(false)

int main(int argc,char **argv) {
    QApplication app(argc,argv);app.setStyle("Fusion");
    OBSPropertiesView view;
    view.setWidgetResizable(true);
    auto *container=new QWidget;
    container->setObjectName("PropertiesContainer");
    auto *root=new QVBoxLayout(container);
    auto *group=new QGroupBox("Color Correction",container);
    auto *form=new QFormLayout(group);
    auto *exposure=new QSpinBox(group);exposure->setValue(42);
    auto *contrast=new QCheckBox("Enabled",group);contrast->setChecked(true);
    auto *hidden=new QLineEdit("Hidden original",group);
    form->addRow("Exposure",exposure);
    form->addRow(contrast);
    form->addRow("Special",hidden);
    form->setRowVisible(2,false);
    root->addWidget(group);
    auto *nativeCheckable=new QGroupBox("Filter enabled",container);
    nativeCheckable->setCheckable(true);
    nativeCheckable->setChecked(false);
    auto *nativeForm=new QFormLayout(nativeCheckable);
    nativeForm->addRow("Native",new QSpinBox(nativeCheckable));
    root->addWidget(nativeCheckable);
    view.setWidget(container);view.resize(500,400);view.show();app.processEvents();

    QGroupBox outside("Unrelated");outside.setLayout(new QFormLayout);
    outside.layout()->addWidget(new QSpinBox(&outside));outside.show();app.processEvents();
    app.setStyleSheet("QToolButton { background: #777; border: 1px solid #777; border-radius: 2px; min-height: 28px; padding: 3px; }");
    augment::PropertySections sections;
    REQUIRE(!group->findChild<QToolButton*>("aftermarket-group-toggle"));
    sections.setEnabled(true);app.processEvents();
    auto *toggle=group->findChild<QToolButton*>("aftermarket-group-toggle");
    REQUIRE(toggle&&toggle->isVisible());
    REQUIRE(toggle->size()==QSize(20,20));
    auto im=toggle->grab().toImage();
    REQUIRE(im.pixelColor(0,0)!=im.pixelColor(10,3));
    REQUIRE(im.pixelColor(2,2)!=im.pixelColor(10,3));
    REQUIRE(!outside.findChild<QToolButton*>("aftermarket-group-toggle"));
    REQUIRE(!nativeCheckable->findChild<QToolButton*>("aftermarket-group-toggle"));
    toggle->click();app.processEvents();
    REQUIRE(sections.collapsed(group));
    REQUIRE(!form->isRowVisible(0)&&!form->isRowVisible(1)&&!form->isRowVisible(2));
    REQUIRE(exposure->value()==42&&contrast->isChecked()&&!nativeCheckable->isChecked());
    toggle->click();app.processEvents();
    REQUIRE(!sections.collapsed(group));
    REQUIRE(form->isRowVisible(0)&&form->isRowVisible(1)&&!form->isRowVisible(2));
    REQUIRE(exposure->value()==42&&contrast->isChecked());

    auto *group2=new QGroupBox("New group",container);
    auto *newForm=new QFormLayout(group2);newForm->addRow("Name",new QLineEdit("Original",group2));
    root->addWidget(group2);group2->show();app.processEvents();
    REQUIRE(group2->findChild<QToolButton*>("aftermarket-group-toggle"));
    toggle->click();app.processEvents();
    REQUIRE(sections.collapsed(group));
    sections.setEnabled(false);app.processEvents();
    REQUIRE(!sections.collapsed(group));
    REQUIRE(!group->findChild<QToolButton*>("aftermarket-group-toggle"));
    REQUIRE(!group2->findChild<QToolButton*>("aftermarket-group-toggle"));
    REQUIRE(form->isRowVisible(0)&&form->isRowVisible(1)&&!form->isRowVisible(2));
    sections.setEnabled(true);app.processEvents();
    REQUIRE(group->findChild<QToolButton*>("aftermarket-group-toggle"));
    // Dropping native containers while enabled must not leave dangling group entries.
    view.takeWidget()->deleteLater();app.processEvents();app.sendPostedEvents(nullptr,QEvent::DeferredDelete);
    sections.setEnabled(false);
    QTemporaryDir storage;REQUIRE(storage.isValid());
    const auto file=storage.filePath("sections.ini");
    QString scope="collection:source-a";
    auto settle=[&]{QEventLoop loop;QTimer::singleShot(40,&loop,&QEventLoop::quit);loop.exec();};
    auto rebuild=[&](bool duplicate=false){
        if(auto *old=view.takeWidget())delete old;
        auto *body=new QWidget;body->setObjectName("PropertiesContainer");
        auto *layout=new QVBoxLayout(body);
        auto add=[&]{
            auto *g=new QGroupBox("Advanced",body);
            auto *f=new QFormLayout(g);f->addRow("Visible",new QSpinBox(g));
            f->addRow("Native hidden",new QLineEdit(g));f->setRowVisible(1,false);
            layout->addWidget(g);return g;
        };
        auto *g=add();if(duplicate)add();
        view.setWidget(body);view.show();settle();return g;
    };
    {
        augment::PropertySections remembered(file,[&](QWidget *w){return w==&view?scope:QString{};});
        remembered.setEnabled(true);
        auto *g=rebuild();auto *b=g->findChild<QToolButton*>("aftermarket-group-toggle");
        REQUIRE(b);b->click();REQUIRE(remembered.collapsed(g));
        g=rebuild();REQUIRE(remembered.collapsed(g));
        scope="collection:source-b";g=rebuild();REQUIRE(!remembered.collapsed(g));
        scope="collection:source-a";g=rebuild(true);REQUIRE(!remembered.collapsed(g));
        g=rebuild();REQUIRE(remembered.collapsed(g));
        remembered.setEnabled(false);settle();
        auto *f=qobject_cast<QFormLayout*>(g->layout());
        REQUIRE(f->isRowVisible(0)&&!f->isRowVisible(1));
    }
    {
        augment::PropertySections reopened(file,[&](QWidget *w){return w==&view?scope:QString{};});
        reopened.setEnabled(true);settle();
        auto *g=view.findChild<QGroupBox*>();
        REQUIRE(g&&reopened.collapsed(g));
        auto *b=g->findChild<QToolButton*>("aftermarket-group-toggle");REQUIRE(b);b->click();
        auto *f=qobject_cast<QFormLayout*>(g->layout());
        REQUIRE(f->isRowVisible(0)&&!f->isRowVisible(1));
        g=rebuild();REQUIRE(!reopened.collapsed(g));
        scope.clear();g=rebuild();b=g->findChild<QToolButton*>("aftermarket-group-toggle");REQUIRE(b);b->click();
        g=rebuild();REQUIRE(!reopened.collapsed(g));
    }
    std::cout<<"property group collapsing verified\n";
    return 0;
}
#include "property-sections-test.moc"
