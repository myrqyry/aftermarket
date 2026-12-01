#include "surface-textures.h"
#include <QApplication>
#include <QEvent>
#include <QTimer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QJsonArray>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QSvgRenderer>
#include <QImage>
#include <QPainter>
#include <QTransform>
#include <QColor>
#include <QSet>
#include <QCache>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <numeric>
#include <cmath>

namespace augment {
namespace {
const QRegularExpression slotRx(R"rx(/\*\s*aftermarket-surface:([a-z][a-z0-9-]{0,39})\s*\*/\s*background-image\s*:\s*([^;{}]+);)rx");
const QRegularExpression roleRx("^[a-z][a-z0-9-]{0,39}$");
const QRegularExpression nameRx("^[A-Za-z0-9][A-Za-z0-9_.-]{0,95}\\.svg$");
const QRegularExpression inkRx("^#[a-fA-F0-9]{6}$");
bool fail(QString *error,const QString &message){if(error)*error=message;return false;}
bool integer(const QJsonValue &v,int low,int high){return v.isDouble()&&v.toDouble()>=low&&v.toDouble()<=high&&std::floor(v.toDouble())==v.toDouble();}
QStringList surfaceRoles(const QString &sheet){
    QStringList result;auto it=slotRx.globalMatch(sheet);
    while(it.hasNext()){auto role=it.next().captured(1);if(!result.contains(role))result.append(role);}
    return result;
}
QStringList roots(){
    QStringList result;
    for(const auto &root:QDir::searchPaths("theme")){
        const auto path=QFileInfo(QDir(root).filePath("patterns")).canonicalFilePath();
        if(!path.isEmpty()&&QFileInfo(path).isDir()&&!result.contains(path))result.append(path);
    }
    return result;
}
QString patternPath(const QString &name){
    if(!nameRx.match(name).hasMatch())return {};
    for(const auto &root:roots()){
        QFileInfo info(QDir(root).filePath(name));
        if(info.isFile()&&info.canonicalPath()==root)return info.canonicalFilePath();
    }
    return {};
}
// Accept static local single-ink geometry only, no external images, links,
// scripts, CSS, entity definitions or expensive filters. Author SVGs remain untouched.
QByteArray svgFor(const QByteArray &bytes,const QString &ink,int strength){
    QXmlStreamReader xml(bytes);
    QByteArray result;QXmlStreamWriter out(&result);
    const QSet<QString> elements{"svg","g","path","circle","ellipse","rect","polygon","polyline"};
    const QSet<QString> attrs{"width","height","viewBox","fill","fill-opacity","fill-rule","d","cx","cy","r","rx","ry","x","y","points","id"};
    int depth=0,count=0;bool root=false,paint=false;
    struct Paint {QString fill;bool alpha=false;};
    QList<Paint> paints;
    QString sourceInk;
    while(!xml.atEnd()){
        auto token=xml.readNext();
        if(token==QXmlStreamReader::DTD||token==QXmlStreamReader::EntityReference||token==QXmlStreamReader::ProcessingInstruction)return {};
        if(token==QXmlStreamReader::StartElement){
            const auto name=xml.name().toString();
            if(!elements.contains(name)||++count>2048||++depth>16)return {};
            if(depth==1){if(root||name!="svg")return {};root=true;}
            else if(name=="svg")return {};
            if(!xml.namespaceUri().isEmpty()&&xml.namespaceUri()!=QStringLiteral("http://www.w3.org/2000/svg"))return {};
            Paint state=paints.isEmpty()?Paint{}:paints.last();
            out.writeStartElement(name);
            if(depth==1)out.writeDefaultNamespace("http://www.w3.org/2000/svg");
            for(const auto &attr:xml.attributes()){
                const QString key=attr.name().toString();QString value=attr.value().toString();
                if(!attr.namespaceUri().isEmpty()||!attrs.contains(key)||value.size()>65536)return {};
                if(key=="fill"){
                    if(value!="none"&&!inkRx.match(value).hasMatch())return {};
                    state.fill=value.toLower();
                    if(value!="none"){
                        if(sourceInk.isEmpty())sourceInk=state.fill;
                        else if(sourceInk!=state.fill)return {};
                        if(!ink.isEmpty())value=ink;
                    }
                }else if(key=="fill-opacity"){
                    bool ok=false;double opacity=value.toDouble(&ok);
                    if(!ok||!std::isfinite(opacity)||opacity<0||opacity>1)return {};
                    state.alpha=true;
                    value=QString::number(qMin(1.,opacity*strength/100.),'f',5);
                }else if(key=="fill-rule"){
                    if(value!="evenodd"&&value!="nonzero")return {};
                }else if(key=="id"){
                    if(!QRegularExpression("^[a-zA-Z0-9_-]{1,80}$").match(value).hasMatch())return {};
                }else if(!QRegularExpression("^[0-9eE+.,\\sA-Za-z-]+$").match(value).hasMatch()||value.contains("url",Qt::CaseInsensitive))return {};
                out.writeAttribute(key,value);
            }
            if(name!="svg"&&name!="g"){
                if(state.fill.isEmpty()||(state.fill!="none"&&!state.alpha))return {};
                if(state.fill!="none")paint=true;
            }
            paints.append(state);
        }else if(token==QXmlStreamReader::EndElement){out.writeEndElement();paints.removeLast();--depth;}
        else if(token==QXmlStreamReader::Characters&&!xml.isWhitespace())return {};
    }
    if(xml.hasError()||depth||!root||!paint)return {};
    // All shipped tiles carry explicit alpha. Require it for custom tiles too
    // so strength=0 cannot leave an implicit opaque fill behind.
    if(!result.contains("fill-opacity="))return {};
    return result;
}
QByteArray patternBytes(const QJsonObject &layer){
    QFile f(patternPath(layer.value("pattern").toString()));
    if(f.fileName().isEmpty()||!f.open(QIODevice::ReadOnly)||f.size()>128*1024)return {};
    auto bytes=f.read(128*1024+1);
    return bytes.size()<=128*1024?bytes:QByteArray{};
}
QImage layerImage(const QJsonObject &layer,const QByteArray &bytes){
    auto svg=svgFor(bytes,layer.value("ink").toString(),layer.value("strength").toInt(100));
    if(svg.isEmpty())return {};
    QSvgRenderer renderer(svg);auto size=renderer.defaultSize();
    if(!renderer.isValid()||size.width()<1||size.height()<1||size.width()>128||size.height()>128)return {};
    const int scale=layer.value("scale").toInt(100);
    size=QSize(qMax(1,qRound(size.width()*scale/100.)),qMax(1,qRound(size.height()*scale/100.)));
    QImage image(size,QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
    QPainter painter(&image);renderer.render(&painter);painter.end();
    const int rotate=layer.value("rotation").toInt(0);
    if(rotate)image=image.transformed(QTransform().rotate(rotate),Qt::FastTransformation);
    return image;
}
QImage layerImage(const QJsonObject &layer){return layerImage(layer,patternBytes(layer));}
QImage compose(const QJsonArray &layers){
    // GUI-owned immutable tile cache: hash the exact bytes we will validate,
    // not names or mtime (which can remain unchanged after an edit).
    static QCache<QByteArray,QImage> tiles(8*1024*1024);
    QList<QByteArray> inputs;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData(QJsonDocument(layers).toJson(QJsonDocument::Compact));
    for(const auto &value:layers){
        auto bytes=patternBytes(value.toObject());if(bytes.isEmpty())return {};
        hash.addData(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256));
        inputs.append(std::move(bytes));
    }
    auto key=hash.result();
    if(auto *cached=tiles.object(key))return *cached;
    QList<QImage> images;int w=1,h=1;
    for(int i=0;i<layers.size();++i){
        auto image=layerImage(layers[i].toObject(),inputs[i]);if(image.isNull())return {};
        w=std::lcm(w,image.width());h=std::lcm(h,image.height());
        if(w>512||h>512)return {};
        images.append(image);
    }
    if(images.isEmpty())return {};
    QImage tile(w,h,QImage::Format_ARGB32_Premultiplied);tile.fill(Qt::transparent);
    QPainter painter(&tile);
    for(const auto &image:images)
        for(int y=0;y<h;y+=image.height())for(int x=0;x<w;x+=image.width())painter.drawImage(x,y,image);
    painter.end();tiles.insert(key,new QImage(tile),tile.sizeInBytes());return tile;
}
}
SurfaceTextures::SurfaceTextures(){if(qApp)qApp->installEventFilter(this);}
SurfaceTextures::~SurfaceTextures(){if(qApp)qApp->removeEventFilter(this);restore();}
bool SurfaceTextures::valid(const QJsonValue &value){
    if(value.isUndefined())return true;
    if(!value.isObject()||value.toObject().size()>32)return false;
    const auto settings=value.toObject();
    for(auto it=settings.begin();it!=settings.end();++it){
        if(!roleRx.match(it.key()).hasMatch()||!it.value().isObject())return false;
        const auto role=it.value().toObject();const auto mode=role.value("mode").toString();
        if(mode=="none"||mode=="inherit"){if(role.contains("layers"))return false;continue;}
        if(mode!="custom"||!role.value("layers").isArray())return false;
        const auto layers=role.value("layers").toArray();
        if(layers.isEmpty()||layers.size()>3)return false;
        for(const auto &v:layers){
            if(!v.isObject())return false;const auto l=v.toObject();
            if(!nameRx.match(l.value("pattern").toString()).hasMatch())return false;
            if(l.contains("strength")&&!integer(l.value("strength"),0,300))return false;
            if(l.contains("scale")&&!integer(l.value("scale"),25,200))return false;
            if(l.contains("rotation")&&(!integer(l.value("rotation"),0,270)||l.value("rotation").toInt()%90))return false;
            if(l.contains("ink")&&(!l.value("ink").isString()||(!l.value("ink").toString().isEmpty()&&!inkRx.match(l.value("ink").toString()).hasMatch())))return false;
        }
    }
    return true;
}
QImage SurfaceTextures::preview(const QJsonObject &role){
    if(!valid(QJsonObject{{"preview",role}})||role.value("mode").toString()!="custom")return {};
    return compose(role.value("layers").toArray());
}
QString SurfaceTextures::nativeSheet() const{
    if(!qApp)return {};
    const auto current=qApp->styleSheet();
    return !applied_.isEmpty()&&current==applied_?base_:current;
}
QStringList SurfaceTextures::roles() const{return surfaceRoles(nativeSheet());}
QStringList SurfaceTextures::patterns() const{
    QStringList names;
    for(const auto &root:roots())for(const auto &name:QDir(root).entryList({"*.svg"},QDir::Files,QDir::Name))
        if(!names.contains(name)&&!layerImage(QJsonObject{{"pattern",name}}).isNull())names.append(name);
    names.sort(Qt::CaseInsensitive);return names;
}
bool SurfaceTextures::preflight(const QJsonObject &settings,QString *error) const{
    if(!valid(settings))return fail(error,"Invalid texture settings.");
    const auto active=roles();
    for(auto it=settings.begin();it!=settings.end();++it){
        auto role=it.value().toObject();
        if(active.contains(it.key())&&role.value("mode").toString()=="custom"&&compose(role.value("layers").toArray()).isNull())
            return fail(error,"Texture layers for "+it.key()+" are invalid, missing or exceed the 512px seamless tile limit.");
    }
    if(error)error->clear();return true;
}
void SurfaceTextures::restore(){
    if(qApp&&!applied_.isEmpty()&&qApp->styleSheet()==applied_){
        applying_=true;qApp->setStyleSheet(base_);applying_=false;
    }
    base_.clear();applied_.clear();tiles_.reset();
}
void SurfaceTextures::configure(const QJsonObject &settings,bool enabled){
    if(settings_==settings&&enabled_==enabled){if(enabled&&qApp&&qApp->styleSheet()!=applied_&&!applied_.isEmpty())refresh();return;}
    settings_=settings;enabled_=enabled;
    if(!enabled_)restore();else refresh();
}
void SurfaceTextures::refresh(){
    if(!qApp||applying_||!enabled_)return;
    const auto native=nativeSheet();
    if(settings_.isEmpty()||surfaceRoles(native).isEmpty()){restore();return;}
    auto generation=std::make_unique<QTemporaryDir>();
    if(!generation->isValid())return;
    QHash<QString,QString> replacements;
    for(auto it=settings_.begin();it!=settings_.end();++it){
        const auto role=it.value().toObject();const auto mode=role.value("mode").toString();
        if(mode=="none"){replacements.insert(it.key(),"none");continue;}
        if(mode!="custom"||!surfaceRoles(native).contains(it.key()))continue;
        const auto tile=compose(role.value("layers").toArray());
        if(tile.isNull())continue; // Theme switch or removed asset: inherit.
        const auto path=QDir::fromNativeSeparators(generation->filePath(it.key()+".png"));
        if(path.contains('"')||!tile.save(path,"PNG"))continue;
        replacements.insert(it.key(),"url(\""+path+"\")");
    }
    QString next=native;auto it=slotRx.globalMatch(native);
    QList<QPair<QPair<int,int>,QString>> edits;
    while(it.hasNext()){
        auto m=it.next();if(replacements.contains(m.captured(1)))
            edits.prepend({{m.capturedStart(2),m.capturedLength(2)},replacements.value(m.captured(1))});
    }
    for(const auto &edit:edits)next.replace(edit.first.first,edit.first.second,edit.second);
    if(next==native){restore();return;}
    base_=native;applied_=next;
    applying_=true;qApp->setStyleSheet(next);applying_=false;
    tiles_=std::move(generation);
}
bool SurfaceTextures::eventFilter(QObject *,QEvent *event){
    if(enabled_&&!applying_&&!queued_&&!settings_.isEmpty()&&event->type()==QEvent::StyleChange&&qApp&&qApp->styleSheet()!=applied_){
        queued_=true;QTimer::singleShot(0,this,[this]{queued_=false;if(enabled_&&qApp&&qApp->styleSheet()!=applied_)refresh();});
    }
    return false;
}
}
