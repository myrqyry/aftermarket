#include "surface-texture-editor.h"
#include "compact-action-button.h"
#include "surface-textures.h"
#include "augment.h"
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QJsonArray>
#include <QPainter>
#include <QSignalBlocker>
#include <QColorDialog>
#include <QFileInfo>
#include <QRegularExpression>

namespace augment {
namespace {
QString label(QString id){id.replace('-',' ');if(!id.isEmpty())id[0]=id[0].toUpper();return id;}
QString patternLabel(const QString &name){
    if(name=="pattern.svg")return "Current theme pattern";
    auto text=QFileInfo(name).completeBaseName();text.replace('_',' ');return label(text);
}
}
SurfaceTextureEditor::SurfaceTextureEditor(Controller &controller,QWidget *parent)
    :QWidget(parent),controller_(controller),draft_(controller.textureSettings()),baseline_(draft_){
    setObjectName("aftermarket-surface-textures");
    auto *root=new QVBoxLayout(this);root->setContentsMargins(0,0,0,0);root->setSpacing(5);
    auto *intro=new QLabel("Choose a surface and inherit its theme texture, turn it off, or layer up to three local patterns. Applies across compatible themes.",this);
    intro->setWordWrap(true);root->addWidget(intro);
    auto form=[&](QWidget *owner){auto *f=new QFormLayout(owner);f->setContentsMargins(0,0,0,0);f->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);f->setRowWrapPolicy(QFormLayout::WrapLongRows);return f;};
    auto combo=[this](const char *id,QWidget *owner){auto *c=new QComboBox(owner);c->setObjectName("aftermarket-texture-"+QString::fromLatin1(id));return c;};
    auto *top=new QWidget(this);auto *topForm=form(top);
    surface_=combo("surface",top);mode_=combo("mode",top);
    mode_->addItem("Theme default","inherit");mode_->addItem("None","none");mode_->addItem("Custom layers","custom");
    topForm->addRow("Surface",surface_);topForm->addRow("Texture",mode_);root->addWidget(top);
    layerControls_=new QWidget(this);auto *stack=new QVBoxLayout(layerControls_);stack->setContentsMargins(0,0,0,0);stack->setSpacing(4);
    auto *strip=new QHBoxLayout;layer_=combo("layer",layerControls_);strip->addWidget(layer_,1);
    auto action=[&](const char *id,const QString &title,const QString &tip){
        auto *b=new CompactActionButton(title,layerControls_);b->setObjectName("aftermarket-texture-"+QString::fromLatin1(id));b->setToolTip(tip);b->setAccessibleName(tip);strip->addWidget(b);return b;
    };
    add_=action("add","+","Add texture layer");
    remove_=action("remove","−","Remove selected layer");
    up_=action("up","↑","Move layer toward bottom");
    down_=action("down","↓","Move layer toward top");
    stack->addLayout(strip);
    auto *fields=new QWidget(layerControls_);auto *f=form(fields);
    pattern_=combo("pattern",fields);pattern_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);pattern_->setMinimumContentsLength(12);
    auto spin=[&](const char *id,int lo,int hi,int step){auto *s=new QSpinBox(fields);s->setObjectName("aftermarket-texture-"+QString::fromLatin1(id));s->setRange(lo,hi);s->setSingleStep(step);s->setSuffix(" %");return s;};
    strength_=spin("strength",0,300,5);scale_=spin("scale",25,200,5);
    rotation_=combo("rotation",fields);for(int v:{0,90,180,270})rotation_->addItem(QString::number(v)+"°",v);
    ink_=new QLineEdit(fields);ink_->setObjectName("aftermarket-texture-ink");ink_->setPlaceholderText("Original ink");ink_->setMaxLength(7);
    auto *color=new QWidget(fields);auto *row=new QHBoxLayout(color);row->setContentsMargins(0,0,0,0);row->addWidget(ink_,1);
    auto *pick=new QPushButton("Pick…",color);row->addWidget(pick);
    f->addRow("Pattern",pattern_);f->addRow("Strength",strength_);f->addRow("Scale",scale_);f->addRow("Rotation",rotation_);f->addRow("Ink",color);
    stack->addWidget(fields);root->addWidget(layerControls_);
    preview_=new QLabel(this);preview_->setAlignment(Qt::AlignCenter);preview_->setFixedHeight(52);preview_->setScaledContents(false);preview_->setObjectName("aftermarket-texture-preview");root->addWidget(preview_);
    hint_=new QLabel(this);hint_->setWordWrap(true);root->addWidget(hint_);
    connect(surface_,&QComboBox::currentIndexChanged,this,[this](int){if(loading_)return;role_=surface_->currentData().toString();loadRole();});
    connect(mode_,&QComboBox::currentIndexChanged,this,[this](int){
        if(loading_)return;const auto mode=mode_->currentData().toString();
        if(mode=="inherit")draft_.remove(role_);
        else if(mode=="none")draft_[role_]=QJsonObject{{"mode","none"}};
        else draft_[role_]=QJsonObject{{"mode","custom"},{"layers",QJsonArray{defaultLayer()}}};
        loadRole();if(changed)changed();
    });
    connect(layer_,&QComboBox::currentIndexChanged,this,[this](int){if(!loading_)loadLayer();});
    connect(add_,&QPushButton::clicked,this,[this]{auto r=currentRole();auto a=r.value("layers").toArray();if(a.size()>=3)return;a.append(defaultLayer());r["layers"]=a;setRole(r);loadRole(a.size()-1);});
    connect(remove_,&QPushButton::clicked,this,[this]{auto r=currentRole();auto a=r.value("layers").toArray();int i=layer_->currentIndex();if(i<0||a.size()<=1)return;a.removeAt(i);r["layers"]=a;setRole(r);loadRole(qMin(i,int(a.size()-1)));});
    connect(up_,&QPushButton::clicked,this,[this]{changeLayerOrder(-1);});
    connect(down_,&QPushButton::clicked,this,[this]{changeLayerOrder(1);});
    for(auto *c:{pattern_,rotation_})connect(c,&QComboBox::currentIndexChanged,this,[this](int){editLayer();});
    for(auto *s:{strength_,scale_})connect(s,&QSpinBox::valueChanged,this,[this](int){editLayer();});
    connect(ink_,&QLineEdit::textChanged,this,[this](const QString&){editLayer();});
    connect(pick,&QPushButton::clicked,this,[this]{auto c=QColorDialog::getColor(QColor(ink_->text().isEmpty()?"#908caa":ink_->text()),this,"Texture ink");if(c.isValid())ink_->setText(c.name());});
    refreshChoices();
}
QJsonObject SurfaceTextureEditor::currentRole()const{return draft_.value(role_).toObject();}
QJsonObject SurfaceTextureEditor::defaultLayer()const{
    return {{"pattern",patterns_.contains("pattern.svg")?QStringLiteral("pattern.svg"):patterns_.value(0)},{"strength",100},{"scale",100},{"rotation",0},{"ink",QString()}};
}
void SurfaceTextureEditor::setRole(const QJsonObject &r){if(role_.isEmpty())return;draft_[role_]=r;if(changed)changed();}
void SurfaceTextureEditor::refreshChoices(){
    const auto roles=controller_.textureRoles();const auto patterns=controller_.texturePatterns();
    loading_=true;
    surface_->clear();for(const auto &r:roles)surface_->addItem(label(r),r);
    const int i=surface_->findData(role_);surface_->setCurrentIndex(i>=0?i:0);role_=surface_->currentData().toString();
    patterns_=patterns;loading_=false;
    setVisible(!roles.isEmpty()&&!patterns_.isEmpty());
    loadRole();
}
void SurfaceTextureEditor::acceptSaved(const QJsonObject &saved){draft_=baseline_=saved;loadRole(layer_->currentIndex());}
void SurfaceTextureEditor::loadRole(int selectedLayer){
    loading_=true;const auto r=currentRole();const auto mode=r.value("mode").toString("inherit");
    mode_->setCurrentIndex(mode_->findData(mode));
    const auto a=r.value("layers").toArray();layer_->clear();
    for(int i=0;i<a.size();++i)layer_->addItem(QString("Layer %1 · %2").arg(i+1).arg(patternLabel(a[i].toObject().value("pattern").toString())));
    layer_->setCurrentIndex(qBound(0,selectedLayer,qMax(0,int(a.size()-1))));
    layerControls_->setVisible(mode=="custom");
    add_->setEnabled(a.size()<3);remove_->setEnabled(a.size()>1);
    loading_=false;loadLayer();
}
void SurfaceTextureEditor::loadLayer(){
    loading_=true;const auto a=currentRole().value("layers").toArray();const int i=layer_->currentIndex();
    if(i>=0&&i<a.size()){
        const auto l=a[i].toObject();const auto selected=l.value("pattern").toString();
        pattern_->clear();for(const auto &p:patterns_)pattern_->addItem(patternLabel(p),p);
        if(!patterns_.contains(selected))pattern_->addItem("Missing: "+selected,selected);
        pattern_->setCurrentIndex(pattern_->findData(selected));
        strength_->setValue(l.value("strength").toInt(100));scale_->setValue(l.value("scale").toInt(100));
        rotation_->setCurrentIndex(rotation_->findData(l.value("rotation").toInt(0)));ink_->setText(l.value("ink").toString());
    }
    up_->setEnabled(i>0);down_->setEnabled(i>=0&&i<a.size()-1);loading_=false;updatePreview();
}
void SurfaceTextureEditor::editLayer(){
    if(loading_)return;
    auto r=currentRole();auto a=r.value("layers").toArray();const int i=layer_->currentIndex();
    if(i<0||i>=a.size())return;
    a[i]=QJsonObject{{"pattern",pattern_->currentData().toString()},{"strength",strength_->value()},{"scale",scale_->value()},{"rotation",rotation_->currentData().toInt()},{"ink",ink_->text().trimmed()}};
    r["layers"]=a;layer_->setItemText(i,QString("Layer %1 · %2").arg(i+1).arg(pattern_->currentText()));setRole(r);updatePreview();
}
void SurfaceTextureEditor::changeLayerOrder(int delta){
    auto r=currentRole();auto a=r.value("layers").toArray();int i=layer_->currentIndex(),j=i+delta;if(i<0||j<0||i>=a.size()||j>=a.size())return;
    const auto old=a[i].toObject();a[i]=a[j].toObject();a[j]=old;r["layers"]=a;setRole(r);loadRole(j);
}
void SurfaceTextureEditor::updatePreview(){
    const auto r=currentRole();const auto mode=r.value("mode").toString("inherit");
    if(mode!="custom"){preview_->clear();preview_->setText(mode=="none"?"Texture disabled":"Inherit theme artwork");hint_->clear();return;}
    const auto tile=SurfaceTextures::preview(r);
    if(tile.isNull()){preview_->clear();preview_->setText("Preview unavailable");hint_->setText("Check the pattern, ink and scale. Combined tile must fit within 512 × 512 pixels.");return;}
    QPixmap sample(260,48);sample.fill(palette().color(QPalette::Window));QPainter painter(&sample);painter.drawTiledPixmap(sample.rect(),QPixmap::fromImage(tile));painter.end();
    preview_->setPixmap(sample);hint_->setText("Bottom layer first · "+QString::number(tile.width())+" × "+QString::number(tile.height())+" px repeating tile");
}
}
