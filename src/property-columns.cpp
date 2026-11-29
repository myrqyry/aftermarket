#include "property-columns.h"
#include <QApplication>
#include <QEvent>
#include <QFormLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QGroupBox>
#include <QAbstractSpinBox>
#include <QSlider>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QColor>
#include <QPainter>
#include <QPointer>
#include <QTimer>
#include <QHash>
#include <algorithm>

namespace augment {
namespace {
using Role=QFormLayout::ItemRole;
// Target a comfortable compact cell, including room for inter-cell
// spacing. Actual native label/editor minimums still gate every row.
constexpr int compactColumnWidth=280;
enum class Kind { Wide, Compact, Group };
// Paint with the current effective palette, including live theme changes.
// The hairline is purely decorative, with no input or focus participation.
class RowDivider final : public QWidget {
public:
    explicit RowDivider(QWidget *parent):QWidget(parent) {
        setObjectName("aftermarket-property-row-divider");
        setFixedHeight(1);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        auto ink=palette().color(QPalette::WindowText);
        ink.setAlphaF(ink.alphaF()*0.12);
        QPainter painter(this);
        painter.fillRect(rect(),ink);
    }
    void changeEvent(QEvent *event) override {
        QWidget::changeEvent(event);
        if(event->type()==QEvent::PaletteChange||event->type()==QEvent::StyleChange)update();
    }
};
struct Row {
    bool label=false,spanning=false;
    Qt::Alignment labelAlignment,fieldAlignment;
};
struct Run {
    QPointer<QGridLayout> grid;
    QList<Row> rows;
    QList<QPointer<QWidget>> dividers;
};
struct Entry {
    QPointer<QFormLayout> form;
    QList<Run> runs;
    int columns=1,expectedRows=0;
};
bool compactField(QLayoutItem *item){
    if(!item)return false;
    if(auto *w=item->widget()){
        return qobject_cast<QAbstractSpinBox*>(w)||qobject_cast<QSlider*>(w)||
            qobject_cast<QCheckBox*>(w)||qobject_cast<QComboBox*>(w);
    }
    auto *layout=item->layout();
    if(!layout||layout->count()==0)return false;
    // Native AddColorInternal uses a framed hexadecimal swatch and button.
    // Recognize the structure, not the localized button label.
    if(layout->count()==2){
        auto *swatch=qobject_cast<QLabel*>(layout->itemAt(0)->widget());
        auto *button=qobject_cast<QPushButton*>(layout->itemAt(1)->widget());
        if(swatch&&button&&(swatch->autoFillBackground()||
           swatch->styleSheet().contains("background-color",Qt::CaseInsensitive))&&
           swatch->frameShape()==QFrame::Panel&&swatch->text().startsWith('#')&&
           (swatch->text().size()==7||swatch->text().size()==9)&&QColor(swatch->text()).isValid())
            return true;
    }

    // OBS numeric slider + spinbox layouts; do not split path/editable-list/
    // font/multiline controls or arbitrary custom nested layouts.
    for(int i=0;i<layout->count();++i){
        auto *child=layout->itemAt(i);
        if(!child->widget()||!compactField(child))return false;
    }
    return true;
}
int labelWidth(QLayoutItem *label){
    return label?qMax(label->minimumSize().width(),label->sizeHint().width()):0;
}
Kind kind(QFormLayout *form,int row,int cellWidth,int sharedLabel=0,int spacing=8){
    if(!form->isRowVisible(row))return Kind::Wide;
    auto *span=form->itemAt(row,Role::SpanningRole);
    auto *field=form->itemAt(row,Role::FieldRole);
    auto *label=form->itemAt(row,Role::LabelRole);
    if(span&&span->widget()&&qobject_cast<QGroupBox*>(span->widget())&&
       span->minimumSize().width()<=cellWidth)return Kind::Group;
    if(!field&&span)field=span;
    if(!compactField(field))return Kind::Wide;
    // A long label belongs on a native wide row instead of stealing
    // editor space from every compact column.
    if(labelWidth(label)>cellWidth*2/5)return Kind::Wide;
    const int minWidth=field->minimumSize().width()+(label?qMax(sharedLabel,labelWidth(label))+spacing:0);
    return minWidth<=cellWidth?Kind::Compact:Kind::Wide;
}
void addGridItem(QGridLayout *grid,QLayoutItem *item,int row,int col,int span,Qt::Alignment alignment={}){
    if(auto *widget=item->widget()){
        delete item;
        grid->addWidget(widget,row,col,1,span,alignment);
    }else if(auto *layout=item->layout()){
        layout->setParent(nullptr);
        grid->addLayout(layout,row,col,1,span,alignment);
    }
}
void restore(Entry &entry){
    if(!entry.form)return;
    auto *form=entry.form.data();
    for(auto &run:entry.runs){
        auto *grid=run.grid.data();
        if(!grid)continue;
        int at=-1;Role role;
        form->getLayoutPosition(grid,&at,&role);
        if(at<0)continue;
        auto taken=form->takeRow(grid);
        Q_UNUSED(taken);
        // Remove only the layout-owned decoration before recovering the
        // native items in their original insertion order.
        for(auto &divider:run.dividers)if(divider){
            grid->removeWidget(divider);
            delete divider.data();
        }
        // QGridLayout preserves insertion order; widgets/layouts are the
        // same objects, no parenting change and no value/visibility writes.
        for(const auto &row:run.rows){
            QLayoutItem *label=row.label?grid->takeAt(0):nullptr;
            QLayoutItem *field=grid->takeAt(0);
            if(!field){delete label;continue;}
            QWidget *left=label?label->widget():nullptr;
            if(auto *w=field->widget()){
                if(row.spanning)form->insertRow(at,w);
                else form->insertRow(at,left,w);
                delete field;
            }else if(auto *layout=field->layout()){
                layout->setParent(nullptr);
                if(row.spanning)form->insertRow(at,layout);
                else form->insertRow(at,left,layout);
            }
            if(label)delete label;
            if(auto *item=form->itemAt(at,Role::LabelRole))item->setAlignment(row.labelAlignment);
            if(auto *item=form->itemAt(at,row.spanning?Role::SpanningRole:Role::FieldRole))item->setAlignment(row.fieldAlignment);
            ++at;
        }
        delete grid;
    }
    entry.runs.clear();entry.columns=1;entry.expectedRows=form->rowCount();
    form->invalidate();
}
void adapt(Entry &entry,int columns,int cellWidth){
    auto *form=entry.form.data();
    if(!form||columns<2)return;
    const int spacing=qMax(8,form->horizontalSpacing());
    int sharedLabel=0,sharedField=0;
    // Independent runs separated by native wide rows share a single
    // label budget and field floor within this form.
    for(int row=0;row<form->rowCount();++row)
        if(kind(form,row,cellWidth,0,spacing)==Kind::Compact)
            sharedLabel=qMax(sharedLabel,labelWidth(form->itemAt(row,Role::LabelRole)));
    for(int row=0;row<form->rowCount();++row){
        if(kind(form,row,cellWidth,sharedLabel,spacing)!=Kind::Compact)continue;
        if(auto *label=form->itemAt(row,Role::LabelRole);label)
            if(auto *field=form->itemAt(row,Role::FieldRole))
                sharedField=qMax(sharedField,field->minimumSize().width());
    }
    int i=0;
    while(i<form->rowCount()){
        const auto type=kind(form,i,cellWidth,sharedLabel,spacing);
        if(type==Kind::Wide){++i;continue;}
        int end=i+1;
        while(end<form->rowCount()&&kind(form,end,cellWidth,sharedLabel,spacing)==type)++end;
        const int count=end-i;
        if(count<2){++i;continue;}
        auto *grid=new QGridLayout;
        grid->setObjectName("aftermarket-property-columns");
        grid->setContentsMargins(0,0,0,0);
        grid->setHorizontalSpacing(spacing);
        const bool divide=type==Kind::Compact&&count>columns;
        const int rowSpacing=qMax(4,form->verticalSpacing());
        grid->setVerticalSpacing(divide?qMax(1,(rowSpacing-1)/2):rowSpacing);
        Run run;run.grid=grid;
        for(int n=0;n<count;++n){
            const bool spanning=form->itemAt(i,Role::SpanningRole)!=nullptr;
            auto taken=form->takeRow(i);
            auto *left=taken.labelItem;
            auto *right=taken.fieldItem;
            if(!right){right=left;left=nullptr;}
            Row row{bool(left),spanning,left?left->alignment():Qt::Alignment{},right->alignment()};
            run.rows.append(row);
            const int band=n/columns,c=(n%columns)*2;
            const int r=divide?band*2:band;
            if(divide&&band>0&&n%columns==0){
                auto *line=new RowDivider(form->parentWidget());
                grid->addWidget(line,r-1,0,1,columns*2);
                run.dividers.append(line);
            }
            if(left){
                addGridItem(grid,left,r,c,1,Qt::AlignRight|Qt::AlignVCenter);
                addGridItem(grid,right,r,c+1,1);
            }else addGridItem(grid,right,r,c,2);
        }
        for(int c=0;c<columns;++c){
            if(type==Kind::Compact){
                grid->setColumnMinimumWidth(c*2,sharedLabel);
                grid->setColumnMinimumWidth(c*2+1,sharedField);
            }
            grid->setColumnStretch(c*2+1,1);
        }
        form->insertRow(i,grid);
        for(auto &line:run.dividers)if(line)line->show();
        entry.runs.append(run);
        ++i;
    }
    entry.columns=columns;entry.expectedRows=form->rowCount();
    form->invalidate();
}
QScrollArea *propertyView(QWidget *container){
    if(!container||container->objectName()!="PropertiesContainer")return nullptr;
    for(auto *p=container->parentWidget();p;p=p->parentWidget()){
        if(!p->inherits("OBSPropertiesView"))continue;
        auto *view=qobject_cast<QScrollArea*>(p);
        if(!view||view->widget()!=container)return nullptr;
        for(auto *owner=view->parentWidget();owner;owner=owner->parentWidget())
            if(owner->inherits("OBSBasicProperties")||owner->inherits("OBSBasicFilters"))return view;
        return nullptr;
    }
    return nullptr;
}
}
struct PropertyColumns::State{
    int mode=0;
    bool scheduled=false;
    QHash<QWidget*,Entry> entries;
};
PropertyColumns::PropertyColumns(QObject *parent):QObject(parent),state(new State){
    if(qApp)qApp->installEventFilter(this);
    schedule();
}
PropertyColumns::~PropertyColumns(){if(qApp)qApp->removeEventFilter(this);restoreAll();}
int PropertyColumns::mode()const{return state->mode;}
void PropertyColumns::setMode(int mode){
    if(mode<0||mode>3||mode==state->mode)return;
    restoreAll();state->mode=mode;schedule();
}
void PropertyColumns::restoreAll(){
    for(auto &entry:state->entries)restore(entry);
    state->entries.clear();
}
void PropertyColumns::schedule(){
    if(state->scheduled||state->mode==1)return;
    state->scheduled=true;
    QTimer::singleShot(0,this,[this]{state->scheduled=false;scan();});
}
void PropertyColumns::scan(){
    if(state->mode==1)return;
    for(auto it=state->entries.begin();it!=state->entries.end();)
        if(!it->form)it=state->entries.erase(it);else ++it;
    // Reflow destroys its owned divider widgets. Snapshot only potential
    // form owners, with guarded pointers, before mutating any layout.
    QList<QPointer<QWidget>> candidates;
    for(auto *w:QApplication::allWidgets())
        if(w->objectName()=="PropertiesContainer"||qobject_cast<QGroupBox*>(w))
            candidates.append(w);
    for(const auto &candidate:candidates){
        auto *w=candidate.data();
        if(!w||!w->isVisible())continue;
        auto *container=w;
        const bool nested=qobject_cast<QGroupBox*>(w)!=nullptr;
        if(nested){
            if(w->property("aftermarket-section-collapsed").toBool())continue;
            for(;container&&container->objectName()!="PropertiesContainer";container=container->parentWidget()){}
        }
        auto *view=propertyView(container);
        auto *form=qobject_cast<QFormLayout*>(w->layout());
        if(!view||!form)continue;
        const auto margins=form->contentsMargins();
        const int width=(nested?w->contentsRect().width():view->viewport()->width())-margins.left()-margins.right();
        const int maxCols=state->mode==0?3:state->mode;
        const int cols=qBound(1,width/compactColumnWidth,maxCols);
        auto &entry=state->entries[w];
        if(entry.form!=form){entry=Entry{};entry.form=form;}
        if(entry.columns==cols&&entry.expectedRows==form->rowCount())continue;
        restore(entry);
        adapt(entry,cols,compactColumnWidth-qMax(12,form->horizontalSpacing()));
    }
}
bool PropertyColumns::eventFilter(QObject *obj,QEvent *event){
    if(state->mode==1)return false;
    if(event->type()!=QEvent::Show&&event->type()!=QEvent::Resize&&event->type()!=QEvent::DynamicPropertyChange)return false;
    auto *w=qobject_cast<QWidget*>(obj);
    if(w&&(qobject_cast<QGroupBox*>(w)||w->objectName()=="PropertiesContainer"||w->inherits("OBSPropertiesView")||
        (w->parentWidget()&&w->parentWidget()->inherits("OBSPropertiesView"))))schedule();
    return false;
}
}
