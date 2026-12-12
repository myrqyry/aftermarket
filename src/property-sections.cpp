#include "property-sections.h"
#include "rotary-paint.h"
#include <QApplication>
#include <QEvent>
#include <QFormLayout>
#include <QGroupBox>
#include <QHash>
#include <QPointer>
#include <QScrollArea>
#include <QStyle>
#include <QToolButton>
#include <QVector>
#include <QSettings>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>
#include <QDebug>

namespace augment {
namespace {
class SectionToggle final : public QToolButton {
public:
    using QToolButton::QToolButton;
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const auto group=isEnabled()?QPalette::Active:QPalette::Disabled;
        const auto pal=palette();
        const auto surface=materialSurface(this,group);
        const auto accent=pal.color(group,QPalette::Highlight);
        const auto face=rotarySquare(QRectF(rect()),20.,1.5);
        if(softTouchMaterialEnabled()) {
            paintSoftSurface(p,face,surface,isDown());
            if(isEnabled()&&(underMouse()||hasFocus()))
                paintBuriedLight(p,face,accent,.65,face.height()/2.);
        } else {
            p.setPen(QPen(pal.color(group,QPalette::Mid),.7));
            p.setBrush(materialMix(materialBackingColor(this,group,QPalette::Button),accent,
                                   isEnabled()?(isDown()?.32:underMouse()?.16:.04):0.));
            p.drawEllipse(face);
        }
        if(hasFocus()){
            p.setBrush(Qt::NoBrush);p.setPen(QPen(accent,1.));
            p.drawEllipse(face.adjusted(.5,.5,-.5,-.5));
        }
        const auto c=face.center();
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(pal.color(group,QPalette::ButtonText),1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        QPainterPath arrow;
        if(arrowType()==Qt::RightArrow){
            arrow.moveTo(c+QPointF(-2,-3));arrow.lineTo(c+QPointF(1,0));arrow.lineTo(c+QPointF(-2,3));
        }else{
            arrow.moveTo(c+QPointF(-3,-1.5));arrow.lineTo(c+QPointF(0,1.5));arrow.lineTo(c+QPointF(3,-1.5));
        }
        p.drawPath(arrow);
    }
};
}

struct PropertySections::State {
    struct Entry {
        QPointer<QFormLayout> form;
        QPointer<QToolButton> button;
        struct Visibility {QPointer<QWidget> widget;bool visible;};
        QVector<Visibility> visibility;
        bool collapsed=false,touched=false;
        QString key;
    };
    QHash<QGroupBox*,Entry> groups;
    bool enabled=false;
    QString storage;
    ScopeProvider scope;
    bool remembered(const QString &key)const{
        if(storage.isEmpty()||key.isEmpty())return false;
        QSettings settings(storage,QSettings::IniFormat);
        const auto value=settings.value("collapsed/"+key,false).toBool();
        return settings.status()==QSettings::NoError&&value;
    }
    void remember(const QString &key,bool value){
        if(storage.isEmpty()||key.isEmpty())return;
        QSettings settings(storage,QSettings::IniFormat);
        settings.beginGroup("collapsed");
        const auto keys=settings.childKeys();
        if(settings.status()!=QSettings::NoError)return;
        if(value&&!keys.contains(key)&&keys.size()>=4096){
            qWarning("Aftermarket: property section preference limit reached");return;
        }
        if(value)settings.setValue(key,true);else settings.remove(key);
        settings.endGroup();settings.sync();
        if(settings.status()!=QSettings::NoError)qWarning("Aftermarket: could not save property section preference");
    }
};
PropertySections::PropertySections(QObject *parent):PropertySections({}, {}, parent) {}
PropertySections::PropertySections(QString storage,ScopeProvider scope,QObject *parent):QObject(parent),state(new State) {
    state->storage=std::move(storage);state->scope=std::move(scope);
    qApp->installEventFilter(this);
}
PropertySections::~PropertySections() {
    if(qApp)qApp->removeEventFilter(this);
    const auto groups=state->groups.keys();
    for(auto *group:groups)restore(group);
}
bool PropertySections::enabled() const {return state->enabled;}
bool PropertySections::collapsed(const QGroupBox *group) const {
    auto it=state->groups.constFind(const_cast<QGroupBox*>(group));
    return it!=state->groups.cend()&&it->collapsed;
}
void PropertySections::setEnabled(bool value) {
    if(value==state->enabled)return;
    state->enabled=value;
    if(!value){
        const auto groups=state->groups.keys();
        for(auto *group:groups)restore(group);
        return;
    }
    // Attach to already-visible dialogs as well as subsequently created ones.
    for(auto *w:qApp->allWidgets())
        if(auto *group=qobject_cast<QGroupBox*>(w))
            if(group->isVisible())attach(group);
}
void PropertySections::restore(QGroupBox *group) {
    auto it=state->groups.find(group);
    if(it==state->groups.end())return;
    const auto entry=it.value();
    state->groups.erase(it);
    if(entry.collapsed)for(const auto &item:entry.visibility)
        if(item.widget)item.widget->setVisible(item.visible);
    group->setProperty("aftermarket-section-collapsed",QVariant());
    delete entry.button.data();
}
void PropertySections::positionButton(QGroupBox *group) {
    if(auto it=state->groups.find(group);it!=state->groups.end()&&it->button){
        auto *b=it->button.data();
        b->move(qMax(0,group->width()-b->width()-5),0);
        b->raise();
    }
}
QString PropertySections::sectionKey(QGroupBox *group)const{
    if(!group||!state->scope||state->storage.isEmpty())return {};
    QWidget *container=nullptr,*view=nullptr;
    for(auto *p=group->parentWidget();p;p=p->parentWidget()){
        if(!container&&p->objectName()=="PropertiesContainer")container=p;
        if(container&&p->inherits("OBSPropertiesView")){view=p;break;}
    }
    auto *scroll=qobject_cast<QScrollArea*>(view);
    if(!scroll||scroll->widget()!=container)return {};
    const auto scope=state->scope(view);
    if(scope.isEmpty()||scope.size()>2048)return {};
    auto path=[container](QGroupBox *g){
        QStringList parts;
        for(auto *p=static_cast<QWidget*>(g);p&&p!=container;p=p->parentWidget()){
            if(auto *box=qobject_cast<QGroupBox*>(p)){
                const auto title=box->title();
                if(title.trimmed().isEmpty()||title.size()>256)return QStringList{};
                parts.prepend(title);
            }
        }
        return parts;
    };
    const auto titles=path(group);
    if(titles.isEmpty()||titles.size()>16)return {};
    int matches=0;
    for(auto *other:container->findChildren<QGroupBox*>())if(path(other)==titles)++matches;
    if(matches!=1)return {};
    const QJsonArray payload{scope,QJsonArray::fromStringList(titles)};
    return QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(payload).toJson(QJsonDocument::Compact),QCryptographicHash::Sha256).toHex());
}
void PropertySections::setCollapsed(QGroupBox *group,bool value){
    auto it=state->groups.find(group);
    if(it==state->groups.end()||!it->form||it->collapsed==value)return;
    it->collapsed=value;
    if(value){
        it->visibility.clear();
        auto capture=[&](auto &&self,QLayout *layout)->void{
            for(int i=0;i<layout->count();++i){
                auto *item=layout->itemAt(i);
                if(auto *w=item->widget())it->visibility.append({w,!w->isHidden()});
                else if(auto *child=item->layout())self(self,child);
            }
        };
        capture(capture,it->form);
    }
    // Showing child groups can attach new entries; do not retain a QHash
    // iterator across show/hide events that can invalidate it.
    const auto visibility=it->visibility;
    if(!value)it->visibility.clear();
    const auto button=it->button;
    group->setProperty("aftermarket-section-collapsed",value);
    for(const auto &item:visibility)if(item.widget)item.widget->setVisible(!value&&item.visible);
    if(button){
        button->setArrowType(value?Qt::RightArrow:Qt::DownArrow);
        button->setToolTip(value?"Expand section":"Collapse section");
        button->setAccessibleName((value?"Expand ":"Collapse ")+group->title());
    }
    group->updateGeometry();
}
void PropertySections::attach(QGroupBox *group) {
    if(!group||state->groups.contains(group)||group->isCheckable())return;
    auto *form=qobject_cast<QFormLayout*>(group->layout());
    if(!form||form->rowCount()==0)return;
    // Only OBS's property editors: avoid unrelated QGroupBox widgets or UI augment dialogs.
    bool withinContainer=false,withinPropertiesView=false;
    for(auto *p=group->parentWidget();p;p=p->parentWidget()){
        if(p->objectName()==QStringLiteral("PropertiesContainer"))withinContainer=true;
        if(withinContainer&&p->inherits("OBSPropertiesView")){withinPropertiesView=true;break;}
    }
    if(!withinPropertiesView)return;
    State::Entry entry;entry.form=form;

    auto *button=new SectionToggle(group);
    button->setObjectName("aftermarket-group-toggle");
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::StrongFocus);
    // This is a tiny independent circular control, not a standard toolbar
    // button. Suppress inherited density minimums and content insets.
    button->setStyleSheet("QToolButton#aftermarket-group-toggle { min-width: 0; min-height: 0; padding: 0; margin: 0; border-radius: 10px; }");
    button->ensurePolished();
    button->setFixedSize(20,20);
    button->setArrowType(Qt::DownArrow);
    button->setToolTip("Collapse section");
    button->setAccessibleName("Collapse "+group->title());
    entry.button=button;
    state->groups.insert(group,entry);
    connect(button,&QToolButton::clicked,this,[this,group] {
        auto it=state->groups.find(group);
        if(it==state->groups.end()||!it->form)return;
        it->touched=true;
        const bool value=!it->collapsed;
        const auto key=sectionKey(group);
        if(it->key.isEmpty())it->key=key;
        const bool same=!key.isEmpty()&&key==it->key;
        setCollapsed(group,value);
        if(same)state->remember(key,value);
    });
    // Native containers are installed during RefreshProperties. Resolve
    // only after that call returns, not while Qt is constructing children.
    QTimer::singleShot(0,this,[this,safe=QPointer<QGroupBox>(group)]{
        if(!safe||!state->enabled)return;
        auto it=state->groups.find(safe.data());
        if(it==state->groups.end()||it->touched)return;
        it->key=sectionKey(safe);
        if(state->remembered(it->key))setCollapsed(safe,true);
    });
    connect(group,&QObject::destroyed,this,[this,group] {state->groups.remove(group);});
    positionButton(group);
    button->show();
}
bool PropertySections::eventFilter(QObject *o,QEvent *e) {
    if(!state->enabled)return false;
    if(auto *group=qobject_cast<QGroupBox*>(o)){
        if(e->type()==QEvent::Show)attach(group);
        if(e->type()==QEvent::Resize)positionButton(group);
    }
    return false;
}
}
