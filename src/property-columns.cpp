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
#include <QDataStream>
#include <QStyle>
#include <QScrollBar>
#include <algorithm>
#include <functional>
#include <QIODevice>

namespace augment {
namespace {
using Role=QFormLayout::ItemRole;
// Target a comfortable compact cell, including room for inter-cell
// spacing. Actual native label/editor minimums still gate every row.
constexpr int defaultColumnWidth=240;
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
    int columns=1,expectedRows=0,windowWidth=-1;
    QFormLayout::RowWrapPolicy nativeWrap=QFormLayout::DontWrapRows;
    QFormLayout::FieldGrowthPolicy nativeGrowth=QFormLayout::AllNonFixedFieldsGrow;
    Qt::Alignment nativeAlignment;
    int nativeVerticalSpacing=-1;
    QList<QPair<QPointer<QWidget>,QMargins>> captionMargins;
    QList<QPair<QPointer<QSlider>,QString>> sliderStyles;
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
Kind kind(QFormLayout *form,int row,int cellWidth){
    if(!form->isRowVisible(row))return Kind::Wide;
    auto *span=form->itemAt(row,Role::SpanningRole);
    auto *field=form->itemAt(row,Role::FieldRole);
    auto *label=form->itemAt(row,Role::LabelRole);
    if(span&&span->widget()&&qobject_cast<QGroupBox*>(span->widget())&&
       span->minimumSize().width()<=cellWidth)return Kind::Group;
    if(!field&&span)field=span;
    if(!compactField(field))return Kind::Wide;
    // Keep unusually long labels in a full-width stacked row.
    if(labelWidth(label)>cellWidth*3/5)return Kind::Wide;
    const int minWidth=qMax(field->minimumSize().width(),labelWidth(label));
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
    for(auto &caption:entry.captionMargins)if(caption.first)caption.first->setContentsMargins(caption.second);
    entry.captionMargins.clear();
    for(auto &slider:entry.sliderStyles)if(slider.first)slider.first->setStyleSheet(slider.second);
    entry.sliderStyles.clear();
    form->setVerticalSpacing(entry.nativeVerticalSpacing);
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
    form->setRowWrapPolicy(entry.nativeWrap);form->setFieldGrowthPolicy(entry.nativeGrowth);form->setLabelAlignment(entry.nativeAlignment);
    form->invalidate();
}
struct Plan {
    int columns=1,cellWidth=0,sharedLabel=0,sharedField=0,packed=0;
    QList<Kind> types;
};
Plan measure(QFormLayout *form,int columns,int width){
    const int spacing=qMax(8,form->horizontalSpacing());
    Plan plan;plan.columns=columns;
    // Each cell stacks its caption and full-width editor; spacing separates cells.
    plan.cellWidth=(width-(columns-1)*spacing)/columns;
    for(int row=0;row<form->rowCount();++row)plan.types.append(kind(form,row,plan.cellWidth));
    for(int row=0;row<form->rowCount();++row)
        if(plan.types[row]==Kind::Compact)
            plan.sharedLabel=qMax(plan.sharedLabel,labelWidth(form->itemAt(row,Role::LabelRole)));
    int run=0;Kind previous=Kind::Wide;
    for(int row=0;row<form->rowCount();++row){
        auto type=plan.types[row];
        if(type!=previous||type==Kind::Wide){
            if(run>=2)plan.packed+=run;
            run=0;
        }
        if(type!=Kind::Wide)++run;
        previous=type;
        if(type==Kind::Compact&&form->itemAt(row,Role::LabelRole))
            if(auto *field=form->itemAt(row,Role::FieldRole))
                plan.sharedField=qMax(plan.sharedField,field->minimumSize().width());
    }
    if(run>=2)plan.packed+=run;
    return plan;
}
void adapt(Entry &entry,const Plan &plan){
    auto *form=entry.form.data();
    const int columns=plan.columns,cellWidth=plan.cellWidth;
    if(!form||columns<2)return;
    const int spacing=qMax(8,form->horizontalSpacing());
    const int sharedLabel=plan.sharedLabel,sharedField=plan.sharedField;
    int i=0,original=0;
    while(i<form->rowCount()&&original<plan.types.size()){
        const auto type=plan.types[original];
        if(type==Kind::Wide){++i;++original;continue;}
        int end=original+1;
        while(end<plan.types.size()&&plan.types[end]==type)++end;
        const int count=end-original;
        if(count<2){++i;++original;continue;}
        original=end;
        auto *grid=new QGridLayout;
        grid->setObjectName("aftermarket-property-columns");
        grid->setContentsMargins(0,0,0,0);
        grid->setHorizontalSpacing(spacing);
        const bool divide=type==Kind::Compact&&count>columns;
        const int rowSpacing=qMax(4,form->verticalSpacing());
        grid->setVerticalSpacing(type==Kind::Compact?1:rowSpacing);
        Run run;run.grid=grid;
        for(int n=0;n<count;++n){
            const bool spanning=form->itemAt(i,Role::SpanningRole)!=nullptr;
            auto taken=form->takeRow(i);
            auto *left=taken.labelItem;
            auto *right=taken.fieldItem;
            if(!right){right=left;left=nullptr;}
            Row row{bool(left),spanning,left?left->alignment():Qt::Alignment{},right->alignment()};
            run.rows.append(row);
            const int band=n/columns,c=n%columns;
            const int r=type==Kind::Compact?band*(divide?3:2):band;
            if(divide&&band>0&&n%columns==0){
                auto *line=new RowDivider(form->parentWidget());
                grid->addWidget(line,r-1,0,1,columns,Qt::AlignVCenter);
                grid->setRowMinimumHeight(r-1,qMax(4,rowSpacing-2));
                run.dividers.append(line);
            }
            if(left){
                addGridItem(grid,left,r,c,1,Qt::AlignLeft|Qt::AlignBottom);
                addGridItem(grid,right,r+1,c,1);
            }else addGridItem(grid,right,type==Kind::Compact?r+1:r,c,1);
        }
        for(int c=0;c<columns;++c){
            if(type==Kind::Compact)
                grid->setColumnMinimumWidth(c,qMax(sharedLabel,sharedField));
            grid->setColumnStretch(c,1);
        }
        form->insertRow(i,grid);
        for(auto &line:run.dividers)if(line)line->show();
        entry.runs.append(run);
        ++i;
    }
    entry.columns=columns;entry.expectedRows=form->rowCount();
    form->invalidate();
}
QByteArray formKey(QWidget *owner,QFormLayout *form){
    QByteArray key;
    QDataStream out(&key,QIODevice::WriteOnly);
    // Property descriptions and editor structure identify an equivalent
    // native rebuild; current values, choice text and size hints do not.
    QStringList path;
    for(auto *w=owner;w&&w->objectName()!="PropertiesContainer";w=w->parentWidget())
        if(auto *g=qobject_cast<QGroupBox*>(w)){
            int occurrence=0;
            if(auto *parent=g->parentWidget())for(auto *sibling:parent->findChildren<QGroupBox*>(QString(),Qt::FindDirectChildrenOnly)){
                if(sibling==g)break;
                if(sibling->title()==g->title())++occurrence;
            }
            path.prepend(g->title()+QString::number(occurrence));
        }
    out<<path<<form->rowCount();
    std::function<void(QLayoutItem*)> describe=[&](QLayoutItem *item){
        if(!item){out<<QString();return;}
        if(auto *widget=item->widget()){
            out<<QString::fromLatin1(widget->metaObject()->className())<<widget->objectName();
            if(auto *group=qobject_cast<QGroupBox*>(widget))out<<group->title();
        }else if(auto *layout=item->layout()){
            out<<QString::fromLatin1(layout->metaObject()->className())<<layout->count();
            for(int n=0;n<layout->count();++n)describe(layout->itemAt(n));
        }else out<<QStringLiteral("other");
    };
    for(int row=0;row<form->rowCount();++row){
        auto *caption=form->itemAt(row,Role::LabelRole);
        auto *label=caption?qobject_cast<QLabel*>(caption->widget()):nullptr;
        out<<(label?label->text():QString());
        auto *field=form->itemAt(row,Role::FieldRole);
        describe(field?field:form->itemAt(row,Role::SpanningRole));
    }
    return key;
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
    int mode=0,columnWidth=defaultColumnWidth;
    struct ViewPlan {
        QPointer<QScrollArea> view;
        int windowWidth=-1;
        QHash<QByteArray,Plan> plans;
    };
    QHash<QScrollArea*,ViewPlan> views;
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
int PropertyColumns::columnWidth()const{return state->columnWidth;}
void PropertyColumns::setColumnWidth(int width){
    if(width<180||width>420||width==state->columnWidth)return;
    restoreAll();state->columnWidth=width;schedule();
}
void PropertyColumns::restoreAll(){
    for(auto &entry:state->entries)restore(entry);
    state->entries.clear();state->views.clear();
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
    for(auto it=state->views.begin();it!=state->views.end();)
        if(!it->view)it=state->views.erase(it);else ++it;
    // Reflow destroys its owned divider widgets. Snapshot only potential
    // form owners, with guarded pointers, before mutating any layout.
    QList<QPointer<QWidget>> candidates;
    for(auto *w:QApplication::allWidgets())
        if(w->objectName()=="PropertiesContainer"||qobject_cast<QGroupBox*>(w))
            candidates.append(w);
    auto depth=[](QWidget *w){int d=0;for(;w;w=w->parentWidget())++d;return d;};
    std::stable_sort(candidates.begin(),candidates.end(),[&](const auto&a,const auto&b){return depth(a)<depth(b);});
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
        const int windowWidth=view->window()->width();
        auto &viewPlan=state->views[view];
        if(viewPlan.view!=view||viewPlan.windowWidth!=windowWidth){
            viewPlan={};viewPlan.view=view;viewPlan.windowWidth=windowWidth;
        }
        auto &entry=state->entries[w];
        if(entry.form!=form){
            entry=Entry{};entry.form=form;
            entry.nativeWrap=form->rowWrapPolicy();entry.nativeGrowth=form->fieldGrowthPolicy();
            entry.nativeAlignment=form->labelAlignment();
            entry.nativeVerticalSpacing=form->verticalSpacing();
        }
        // A scrollbar, property update, or group expansion is not a window
        // resize. Never tear down an existing grid at the same window width.
        if(entry.windowWidth==windowWidth)continue;
        restore(entry);
        entry.windowWidth=windowWidth;
        const auto margins=form->contentsMargins();
        const int scrollReserve=view->verticalScrollBarPolicy()!=Qt::ScrollBarAlwaysOff&&!view->verticalScrollBar()->isVisible()?
            view->style()->pixelMetric(QStyle::PM_ScrollBarExtent,nullptr,view):0;
        const int width=(nested?w->contentsRect().width():view->viewport()->width())-scrollReserve-margins.left()-margins.right();
        const int maxCols=state->mode==0?3:state->mode;
        const int cols=qBound(1,width/state->columnWidth,maxCols);
        const auto key=formKey(w,form);
        Plan best;
        const auto cached=viewPlan.plans.constFind(key);
        if(cached!=viewPlan.plans.cend())best=*cached;
        else{
            for(int count=cols;count>=2;--count){
                const auto candidate=measure(form,count,width);
                // Favor more columns on ties, but avoid needlessly wide rows.
                if(candidate.packed>best.packed)best=candidate;
            }
            // Bounded, session-local plan cache: native replacement forms
            // reuse the same row membership at the same window width.
            if(viewPlan.plans.size()<128)viewPlan.plans.insert(key,best);
        }
        // Single-column and wide rows use the original form items.
        // Qt's native wrapping keeps labels paired with entire composite fields.
        form->setRowWrapPolicy(QFormLayout::WrapAllRows);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setLabelAlignment(Qt::AlignLeft);
        // Colorway reserves an extra handle-radius of vertical padding on
        // property sliders. Keep its minimum track height and horizontal
        // edge padding, but remove the redundant vertical padding in stacked
        // numeric pairs. Restore the exact local style in native mode.
        if(qApp->styleSheet().contains("icons/colorway/")){
            for(int row=0;row<form->rowCount();++row){
                auto *item=form->itemAt(row,Role::FieldRole);
                auto *layout=item?item->layout():nullptr;
                if(!layout||!compactField(item))continue;
                for(int n=0;n<layout->count();++n){
                    auto *slider=qobject_cast<QSlider*>(layout->itemAt(n)->widget());
                    if(!slider||slider->orientation()!=Qt::Horizontal||!slider->styleSheet().isEmpty())continue;
                    entry.sliderStyles.append({slider,slider->styleSheet()});
                    slider->setStyleSheet("QSlider:horizontal { padding-top: 0px; padding-bottom: 0px; }");
                }
            }
        }
        adapt(entry,best);
        // WrapAllRows uses one spacing for both the caption and editor.
        // Add the extra separation above subsequent captions, not below.
        form->setVerticalSpacing(1);
        for(int row=1;row<form->rowCount();++row){
            auto *item=form->itemAt(row,Role::LabelRole);
            auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr;
            if(!label)continue;
            const auto margins=label->contentsMargins();
            entry.captionMargins.append({label,margins});
            label->setContentsMargins(margins.left(),margins.top()+qBound(3,entry.nativeVerticalSpacing-1,7),margins.right(),margins.bottom());
        }
        form->activate();
    }
}
bool PropertyColumns::eventFilter(QObject *obj,QEvent *event){
    if(state->mode==1)return false;
    if(event->type()!=QEvent::Show&&event->type()!=QEvent::Resize&&event->type()!=QEvent::DynamicPropertyChange)return false;
    auto *w=qobject_cast<QWidget*>(obj);
    if(w&&(w->inherits("OBSBasicProperties")||w->inherits("OBSBasicFilters")||qobject_cast<QGroupBox*>(w)||w->objectName()=="PropertiesContainer"||w->inherits("OBSPropertiesView")||
        (w->parentWidget()&&w->parentWidget()->inherits("OBSPropertiesView"))))schedule();
    return false;
}
}
