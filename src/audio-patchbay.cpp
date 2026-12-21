#include "audio-patchbay.h"
#include "app-text-elision.h"
#include "visual-polish.h"
#include "plugin-theme-icons.h"
#include <QStyleOptionButton>
#include <QToolButton>
#include <QApplication>
#include <QMenu>
#include <QActionGroup>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QToolTip>
#include <QPushButton>
#include <QTimer>
#include <QSignalBlocker>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QSpinBox>
#include <QWidgetAction>
#include <QFile>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QPalette>
#include <QFontMetrics>
#include <QStringList>
#include <QEvent>
#include <QPointer>
#include <QIcon>
#include <QStyleOptionFocusRect>
#include <QStyle>
#include <algorithm>
#include "shared-color/qt-color.hpp"

namespace augment {
AudioPatchbay::SourceIcon AudioPatchbay::iconForType(const QString &type){
    const QString id=type.toLower();
    if(id.contains("browser"))return SourceIcon::Browser;
    if(id.contains("ffmpeg")||id.contains("vlc")||id.contains("media"))
        return SourceIcon::Media;
    if(id.contains("input_capture")||id.contains("microphone")||id.contains("mic_capture"))
        return SourceIcon::Microphone;
    if(id.contains("output_capture")||id.contains("desktop_audio")||id.contains("speaker"))
        return SourceIcon::Speaker;
    return SourceIcon::Waveform;
}
AudioPatchbay::ActivityState AudioPatchbay::activityForSource(const RouteSource &src){
    if(!src.enabled||src.muted)return ActivityState::Muted;
    if(!src.audioActive||!src.signalKnown)return ActivityState::Unknown;
    return src.signalActive?ActivityState::Active:ActivityState::Silent;
}
namespace {
double contrastRatio(const QColor &a,const QColor &b){return color::contrast(a,b);}
// Keep the host palette hue when possible; repair only the actual painted
// foreground. QColor's raw Text role need not contrast with Button.
QColor routeInk(const QColor &seed,const QColor &surface,double minimum){
    if(contrastRatio(seed,surface)>=minimum)return seed;
    const QColor target=contrastRatio(Qt::white,surface)>contrastRatio(Qt::black,surface)?Qt::white:Qt::black;
    int lo=0,hi=100;
    while(lo<hi){
        const int mid=(lo+hi)/2;
        if(contrastRatio(paletteBlend(seed,target,mid),surface)>=minimum)hi=mid;
        else lo=mid+1;
    }
    return paletteBlend(seed,target,hi);
}
QColor activeOutlineColor(const QPalette &theme){
    QColor active=theme.color(QPalette::Highlight);
    const QColor selected=theme.color(QPalette::Link);
    const int selectedHue=selected.hsvHue();
    const int activeHue=active.hsvHue();
    // Themes can define Link and Highlight as nearly identical blues.
    // Preserve their roles, but derive a contrasting active hue if so:
    // in Colorway this makes selected blue and activity green. Keep the
    // theme's brightness/alpha instead of hardcoding a green RGB.
    const int difference=qAbs(selectedHue-activeHue);
    if(selectedHue<0||activeHue<0||qMin(difference,360-difference)<65){
        const int hue=selectedHue>=0?(selectedHue+240)%360:125;
        active.setHsv(hue,qMax(150,active.hsvSaturation()),
                      qMax(155,active.value()),active.alpha());
    }
    return active;
}
}
class AudioPatchbay::Canvas final : public QWidget {
    PluginThemeIcons sourceIcons;
    QPushButton *monitorProbe=nullptr;
    QPixmap monitorGlyph;
    bool monitorGlyphVisible=false;
    mutable QHash<QString,QPixmap> paintGlyphs;
    static QPixmap recolor(QPixmap pix,const QColor &ink){
        if(!pix.isNull()){
            QPainter tint(&pix);tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
            tint.fillRect(QRectF(QPointF(0,0),pix.deviceIndependentSize()),ink);
        }
        return pix;
    }
    QPixmap sourceGlyph(const RouteSource &src,const QColor &ink)const{
        const QSize size(12,12);
        const QString cacheKey=src.sourceType+QChar(0x1f)+QString::number(ink.rgba(),16)+QChar(0x1f)+
            QString::number(devicePixelRatioF(),'g',12);
        const auto cached=paintGlyphs.constFind(cacheKey);
        if(cached!=paintGlyphs.constEnd())return cached.value();
        auto pix=sourceIcons.source(src.sourceType).tinted(ink,size,devicePixelRatioF());
        if(!pix.isNull()){paintGlyphs.insert(cacheKey,pix);return pix;}
        const char *property=nullptr;
        switch(AudioPatchbay::iconForType(src.sourceType)){
        case SourceIcon::Browser:property="browserIcon";break;
        case SourceIcon::Media:property="mediaIcon";break;
        case SourceIcon::Microphone:property="audioInputIcon";break;
        case SourceIcon::Speaker:property="audioOutputIcon";break;
        case SourceIcon::Waveform:property="defaultIcon";break;
        }
        for(auto *w:QApplication::topLevelWidgets()){
            if(w->metaObject()->indexOfProperty(property)<0)continue;
            const auto icon=qvariant_cast<QIcon>(w->property(property));
            if(!icon.isNull()){
                auto result=recolor(icon.pixmap(size,devicePixelRatioF()),ink);
                paintGlyphs.insert(cacheKey,result);
                return result;
            }
        }
        paintGlyphs.insert(cacheKey,QPixmap{});
        return {};
    }
    QPixmap themedMonitor(const QColor &ink){
        if(monitorGlyph.isNull()){
            const int side=14;const auto dpr=devicePixelRatioF();
            monitorGlyph=QPixmap(qRound(side*dpr),qRound(side*dpr));
            monitorGlyph.setDevicePixelRatio(dpr);monitorGlyph.fill(Qt::transparent);
            QStyleOptionButton option;option.initFrom(monitorProbe);
            option.rect=QRect(0,0,side,side);option.state|=QStyle::State_On;
            option.state&=~QStyle::State_Off;option.icon=monitorProbe->icon();option.iconSize=QSize(side,side);
            {QPainter p(&monitorGlyph);monitorProbe->style()->drawControl(QStyle::CE_PushButtonLabel,&option,&p,monitorProbe);}
            const auto im=monitorGlyph.toImage();
            for(int y=0;y<im.height()&&!monitorGlyphVisible;++y)
                for(int x=0;x<im.width();++x)
                    if(qAlpha(im.pixel(x,y))>48){monitorGlyphVisible=true;break;}
        }
        if(!monitorGlyphVisible)return {};
        return recolor(monitorGlyph,ink);
    }
    static constexpr int firstY=43;
    static constexpr int monitorTarget=7;
    static constexpr int minStep=30; // 28px circle plus clearance; scroll instead of flattening
    static constexpr int maxStep=32;
    static constexpr int sourceLeft=5;
    static constexpr int minSourceWidth=56, preferredSourceWidth=124;
    static constexpr int minDeviceWidth=56, preferredDeviceWidth=92;
    static constexpr int minCableGap=20;
    int deviceWidth()const{return qBound(minDeviceWidth,width()/3,preferredDeviceWidth);}
    int sourceWidth()const{
        const int destination=devices.isEmpty()?targetWidth:deviceWidth();
        return qBound(minSourceWidth,width()-sourceLeft-targetRight-destination-4-minCableGap,preferredSourceWidth);
    }
    int portX()const{return sourceLeft+sourceWidth()+4;}
    int graphMinimumWidth()const{
        return sourceLeft+minSourceWidth+4+minCableGap+targetRight+(devices.isEmpty()?targetWidth:minDeviceWidth);
    }
    static constexpr int targetRight=13; // circular output hit area, with clear outer margin
    static constexpr int targetWidth=28; // true circular hit target
    static constexpr int outputInset=3; // 22px painted circle; hit area remains 28px
    int rowStep() const {
        return qBound(minStep,(height()-58)/qMax(6+int(devices.size()),int(routes.size())),maxStep);
    }
    int nodeHeight() const {return qMin(26,rowStep()-2);}
    int pressedSource=-1;
    QPoint pressPoint,dragPoint;
    bool dragging=false;
    QString dragId;
    int hoveredTarget=-1;
    QString hoveredSource;
    QElapsedTimer hoverTime;
    MotionTrack hoverTrack;
    QTimer *hoverClock=nullptr;
    std::function<bool()> motionProvider;
    bool motionAllowed()const{return motionProvider&&motionProvider()&&style()->styleHint(QStyle::SH_Widget_Animate,nullptr,this);}
    double hoverAmount()const{
        if(hoveredTarget<0&&hoveredSource.isEmpty())return 0.;
        return motionAllowed()?hoverTrack.value(hoverTime.elapsed()):1.;
    }
    void setHover(int target,const QString &source){
        if(target==hoveredTarget&&source==hoveredSource)return;
        hoveredTarget=target;hoveredSource=source;
        if(target<0&&source.isEmpty()){hoverTrack.reset(0);hoverClock->stop();}
        else if(motionAllowed()&&isVisible()){
            hoverTrack.reset(.45);hoverTrack.retarget(1.,hoverTime.elapsed(),132);
            hoverClock->start();
        }else{hoverTrack.reset(1.);hoverClock->stop();}
        update();
    }

    // Hover is a temporary visual query, never an OBS routing mutation.
    QString focusedSource() const {
        return hoveredSource.isEmpty()?selected:hoveredSource;
    }
    bool hasConnection(const RouteSource &src,int target) const {
        if(target>monitorTarget){
            const int i=target-monitorTarget-1;
            if(i>=devices.size())return false;
            return std::any_of(src.deviceSends.begin(),src.deviceSends.end(),[&](const auto &send){
                return send.deviceId==devices[i].id;
            });
        }
        return target==monitorTarget?src.monitor!=0:
            target>=1&&target<=6&&(src.tracks&(1u<<(target-1)));
    }
    bool visibleWire(const RouteSource &src,int target) const {
        // A hover may narrow the focused-only view, but must not silently
        // hide unrelated wires when Show all wires is enabled.
        if(!showAll&&hoveredTarget>0&&!dragging)
            return target==hoveredTarget&&hasConnection(src,target);
        return (showAll||src.id==focusedSource())&&hasConnection(src,target);
    }
    QRect sourceRect(int i) const {
        return QRect(sourceLeft,firstY+i*rowStep()-nodeHeight()/2,
                     sourceWidth(),nodeHeight());
    }
    QRect trackRect(int t) const {
        // Keep the monitor jack pinned in the graph header even when OBS's
        // stock Audio Mixer dock is too short to show all six track rows.
        if(t==monitorTarget)
            return QRect(width()-targetRight-targetWidth,2,targetWidth,targetWidth);
        if(t>monitorTarget)
            return QRect(width()-targetRight-deviceWidth(),firstY+(t-2)*rowStep()-nodeHeight()/2,deviceWidth(),nodeHeight());
        return QRect(width()-targetRight-targetWidth,
                     firstY+(t-1)*rowStep()-targetWidth/2,targetWidth,targetWidth);
    }
    int sourceAt(QPoint pt) const {
        for(int i=0;i<routes.size();++i)
            if(sourceRect(i).contains(pt))return i;
        return -1;
    }
    int trackAt(QPoint pt) const {
        for(int t=1;t<=targetCount();++t){
            const auto r=trackRect(t);
            if(t>monitorTarget){if(r.contains(pt))return t;continue;}
            const QPointF delta=QPointF(pt)-QRectF(r).center();
            const qreal radius=r.width()/2.0;
            if(delta.x()*delta.x()+delta.y()*delta.y()<=radius*radius)return t;
        }
        return -1;
    }
    QPainterPath cable(int fromY,int target) const {
        const auto rect=trackRect(target);
        const qreal endX=rect.left()+(target<=monitorTarget?outputInset:0);
        const qreal toY=QRectF(rect).center().y();
        const qreal mid=portX()+(endX-portX())/2.0;
        QPainterPath result(QPointF(portX(),fromY));
        result.cubicTo(mid,fromY,mid,toY,endX,toY);
        return result;
    }
    void resetDrag(){
        dragging=false;
        pressedSource=-1;
        dragId.clear();
        setHover(-1,{});
        unsetCursor();
        update();
    }
public:
    QVector<RouteSource> routes;
    QVector<DeviceDestination> devices;
    int targetCount()const{return monitorTarget+devices.size();}
    QString deviceId(int target)const{
        const int i=target-monitorTarget-1;
        return i>=0&&i<devices.size()?devices[i].id:QString{};
    }
    void setDevices(const QVector<DeviceDestination> &value){
        if(devices==value)return;
        resetDrag();devices=value;
        setMinimumWidth(graphMinimumWidth());
        setMinimumHeight(58+qMax(int(routes.size()),6+int(devices.size()))*minStep);
        updateGeometry();update();
    }
    QString selected;
    bool showAll=true;
    static bool sourceLive(const RouteSource &src){
        return AudioPatchbay::activityForSource(src)==ActivityState::Active;
    }
    ActivityState outputActivity(int target) const {
        if(target<1||target>monitorTarget)return ActivityState::Unknown;
        bool unknown=false,silent=false,muted=false;
        for(const auto &src:routes){
            const bool connected=target==monitorTarget?src.monitor!=0:
                src.monitor!=1&&(src.tracks&(1u<<(target-1)))!=0;
            if(!connected)continue;
            const auto state=AudioPatchbay::activityForSource(src);
            if(state==ActivityState::Active)return state;
            if(state==ActivityState::Silent)silent=true;
            if(state==ActivityState::Muted)muted=true;
            if(state==ActivityState::Unknown)unknown=true;
        }
        // An unmeasured route could be producing sound: don't claim the
        // entire destination is silent or muted until every route is known.
        return unknown?ActivityState::Unknown:
               silent?ActivityState::Silent:
               muted?ActivityState::Muted:ActivityState::Unknown;
    }
    bool outputLive(int target)const{return outputActivity(target)==ActivityState::Active;}
    std::function<void(const QString &)> onSource;
    std::function<void(int)> onTrack;
    std::function<void(int,const QPoint &)> onContextTarget;
    std::function<void(const QString &,int)> onConnect;
    using SendTarget=QPair<QString,QString>;
    std::function<void(const QList<SendTarget> &,const QPoint &)> onContextSends;

    explicit Canvas(QWidget *parent=nullptr):QWidget(parent){
        setObjectName("aftermarket-route-canvas");
        monitorProbe=new QPushButton(this);monitorProbe->setProperty("class","btn-monitor");
        monitorProbe->setCheckable(true);monitorProbe->setChecked(true);monitorProbe->hide();monitorProbe->ensurePolished();
        setMinimumWidth(graphMinimumWidth());
        setMinimumHeight(58+6*minStep);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
        hoverTime.start();
        hoverClock=new QTimer(this);
        hoverClock->setObjectName("aftermarket-route-hover-clock");
        hoverClock->setInterval(motionFrameIntervalMs);
        connect(hoverClock,&QTimer::timeout,this,[this]{
            if(!isVisible()||!motionAllowed()||!hoverTrack.running(hoverTime.elapsed())){
                hoverTrack.reset(hoveredTarget>0||!hoveredSource.isEmpty()?1.:0.);
                hoverClock->stop();
            }
            update();
        });
        setToolTip("Click a source to select; drag it to a numbered track or headphones. Headphones use the native OBS Monitor, not Track 7.");
    }
    void setMotionProvider(std::function<bool()> provider){motionProvider=std::move(provider);}
    bool sourceSignal(const QString &id) const {
        for(const auto &src:routes)if(src.id==id)return sourceLive(src);
        return false;
    }
    bool outputSignal(int target)const{return outputLive(target);}
    ActivityState sourceActivity(const QString &id) const{
        for(const auto &src:routes)if(src.id==id)return AudioPatchbay::activityForSource(src);
        return ActivityState::Unknown;
    }
    int visibleCableCount() const {
        int count=0;
        for(const auto &src:routes)
            for(int target=1;target<=targetCount();++target)
                if(visibleWire(src,target))++count;
        return count;
    }
    void setRoutes(const QVector<RouteSource> &value,const QString &current){
        if(routes==value&&selected==current)return;
        if(pressedSource>=0&&!std::any_of(value.begin(),value.end(),
            [this](const RouteSource &src){return src.id==dragId;}))resetDrag();
        routes=value;
        selected=current;
        if(!hoveredSource.isEmpty()&&!std::any_of(routes.begin(),routes.end(),
            [this](const RouteSource &src){return src.id==hoveredSource;}))
            setHover(-1,{});
        setMinimumHeight(58+qMax(int(routes.size()),6+int(devices.size()))*minStep);
        updateGeometry();
        update();
    }
    void setShowAll(bool enabled){
        if(showAll==enabled)return;
        showAll=enabled;
        update();
    }
protected:
    void changeEvent(QEvent *event) override{
        QWidget::changeEvent(event);
        if(event->type()==QEvent::StyleChange||event->type()==QEvent::PaletteChange||event->type()==QEvent::ApplicationPaletteChange){
            monitorGlyph=QPixmap{};monitorGlyphVisible=false;update();
        }
    }
    void paintEvent(QPaintEvent *) override {
        paintGlyphs.clear();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const auto fg=palette().color(QPalette::Text);
        const auto accent=palette().color(QPalette::Highlight);
        const auto activeColor=activeOutlineColor(palette());
        const auto muted=palette().color(QPalette::Mid);
        const auto background=materialBackingColor(this,QPalette::Active,QPalette::Window);
        const auto caption=routeInk(paletteBlend(muted,fg,60),background,4.5);
        const auto base=materialBackingColor(this,QPalette::Active,QPalette::Button);
        const qreal feedback=hoverAmount();
        const QFont bodyFont=font();
        QFont captionFont=bodyFont;
        captionFont.setWeight(QFont::Normal);
        if(captionFont.pointSizeF()>0)
            captionFont.setPointSizeF(qMax(7.0,captionFont.pointSizeF()-0.75));
        else if(captionFont.pixelSize()>0)
            captionFont.setPixelSize(qMax(9,captionFont.pixelSize()-1));
        p.setFont(captionFont);
        p.setPen(caption);
        p.drawText(QRect(7,3,120,23),Qt::AlignVCenter,"Sources");

        const auto selectedIt=std::find_if(routes.begin(),routes.end(),
            [this](const RouteSource &src){return src.id==selected;});
        QVector<ActivityState> targetActivity(targetCount()+1,ActivityState::Unknown);
        for(int t=1;t<=targetCount();++t)targetActivity[t]=outputActivity(t);
        for(int t=1;t<=targetCount();++t){
            const auto rect=trackRect(t);
            const bool connected=selectedIt!=routes.end()&&hasConnection(*selectedIt,t);
            // Signal state is the output circle's OWN outline. Connected
            // routing remains a subtle fill, never a false "active" border.
            // The hover ring uses a neutral emphasis so a hovered/silent
            // output cannot masquerade as one carrying measured audio.
            const bool live=targetActivity.at(t)==ActivityState::Active;
            const QColor inactive=paletteBlend(muted,fg,43);
            const QColor hovered=paletteBlend(muted,fg,68);
            const qreal emphasis=hoveredTarget==t?feedback:0.;
            const auto fill=paletteBlend(connected?paletteBlend(base,accent,13):base,fg,int(24*emphasis));
            p.setPen(QPen(routeInk(live?activeColor:(emphasis>0?hovered:inactive),fill,3),
                          (live?1.35:0.85)+emphasis*.85));
            p.setBrush(fill);
            if(t>monitorTarget)p.drawRoundedRect(rect,4,4);
            else {
                // Keep the outer silhouette fixed as the hover stroke thickens.
                // Its extra width goes inward, never into the adjacent row.
                const qreal inset=outputInset+emphasis*.55;
                p.drawEllipse(QRectF(rect).adjusted(inset,inset,-inset,-inset));
            }
            p.setFont(bodyFont);
            const auto labelInk=routeInk(fg,fill,4.5);
            p.setPen(labelInk);
            if(t==monitorTarget) {
                const QPointF centre=rect.center();
                const auto themed=themedMonitor(labelInk);
                if(!themed.isNull())p.drawPixmap(centre-QPointF(7,7),themed);
                else {
                p.setPen(QPen(labelInk,1.45,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
                p.setBrush(Qt::NoBrush);
                p.drawArc(QRectF(centre.x()-6.6,centre.y()-7.2,13.2,14.4),20*16,140*16);
                p.drawRoundedRect(QRectF(centre.x()-7.6,centre.y(),3.2,6.2),1.1,1.1);
                p.drawRoundedRect(QRectF(centre.x()+4.4,centre.y(),3.2,6.2),1.1,1.1);
                }
            }else if(t>monitorTarget){
                p.setFont(captionFont);
                p.drawText(rect.adjusted(3,0,-3,0),Qt::AlignCenter,
                    p.fontMetrics().elidedText(devices[t-monitorTarget-1].name,Qt::ElideRight,rect.width()-6));
            }else {
                p.drawText(rect,Qt::AlignCenter,QString::number(t));
            }
            p.setFont(captionFont);
        }
        // Show all routes by default, with focused cables painted last.
        // The menu can still switch to a focused-only view. Colors come
        // from Qt; hover never silently disables all-wires visibility.
        for(int pass=0;pass<2;++pass)
            for(int i=0;i<routes.size();++i){
                const auto &src=routes.at(i);
                const bool current=src.id==focusedSource();
                for(int track=1;track<=targetCount();++track){
                    if(!visibleWire(src,track))continue;
                    const qreal emphasis=(hoveredSource==src.id||hoveredTarget==track)?feedback:0.;
                    const bool highlighted=current||emphasis>0;
                    if(highlighted!=(pass==1))continue;
                    // Muted/disabled source routes remain wired in OBS; their
                    // dashed strokes indicate status, not disconnected wiring.
                    const bool healthy=track>monitorTarget?
                        std::any_of(src.deviceSends.begin(),src.deviceSends.end(),[&](const auto &send){
                            return send.deviceId==deviceId(track)&&send.enabled&&!send.muted&&send.volume>0;
                        }):src.enabled&&!src.muted;
                    QColor wire=highlighted?accent:fg;
                    wire.setAlpha(highlighted?(healthy?225+int(30*emphasis):155):(healthy?145:90));
                    p.setPen(QPen(wire,(highlighted?1.25:0.8)+emphasis*1.05,
                                  healthy?Qt::SolidLine:Qt::DashLine,Qt::RoundCap));
                    p.setBrush(Qt::NoBrush);
                    p.drawPath(cable(firstY+i*rowStep(),track));
                }
            }
        if(dragging){
            QColor preview=accent;
            preview.setAlpha(225);
            p.setPen(QPen(preview,1.25,Qt::DashLine,Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            const auto origin=std::find_if(routes.cbegin(),routes.cend(),
                [this](const RouteSource &src){return src.id==dragId;});
            const int sourceIndex=origin==routes.cend()?-1:int(origin-routes.cbegin());
            if(sourceIndex>=0){
                const int y=firstY+sourceIndex*rowStep();
                if(hoveredTarget>0)p.drawPath(cable(y,hoveredTarget));
                else{
                    QPainterPath draft(QPointF(portX(),y));
                    draft.cubicTo(portX()+28,y,dragPoint.x()-28,dragPoint.y(),dragPoint.x(),dragPoint.y());
                    p.drawPath(draft);
                }
            }
        }
        for(int i=0;i<routes.size();++i){
            const auto &src=routes.at(i);
            const bool current=src.id==selected;
            const auto rect=sourceRect(i);
            const bool focused=src.id==focusedSource();
            // One outline per node, with distinct theme-derived colors:
            // selected uses Link; unselected active uses Highlight.
            // Selection takes precedence if both states apply.
            const bool live=AudioPatchbay::activityForSource(src)==ActivityState::Active;
            QColor selection=palette().color(QPalette::Link);
            if(selection==accent||selection==base)
                selection=paletteBlend(accent,fg,50);
            const QColor inactive=paletteBlend(muted,fg,43);
            const QColor hovered=paletteBlend(muted,fg,68);
            const QColor border=current?selection:(live?activeColor:(focused?hovered:inactive));
            const qreal emphasis=hoveredSource==src.id?feedback:0.;
            const auto fill=paletteBlend(current?paletteBlend(base,accent,18):base,fg,int(22*emphasis));
            p.setPen(QPen(routeInk(border,fill,3),(current?1.8:(live?1.65:(focused?1.0:0.75)))+emphasis*.9));
            p.setBrush(fill);
            p.drawRoundedRect(rect,shapeRadius(rect,shapeMedium),shapeRadius(rect,shapeMedium));
            QFont sourceFont=bodyFont;
            sourceFont.setWeight(current?QFont::Medium:QFont::Normal);
            p.setFont(sourceFont);
            p.setPen(routeInk(fg,fill,4.5));
            const QRect textRect=rect.adjusted(22,0,-7,0);
            const QString name=p.fontMetrics().elidedText(
                src.name,AppTextElision::currentCustomMode(),textRect.width()-2);
            p.drawText(textRect,Qt::AlignVCenter|Qt::AlignLeft,name);
            // Palette-derived source-type pictogram at the left of the label.
            const QRectF icon(rect.left()+6,rect.center().y()-5,10,10);
            p.setPen(QPen(routeInk(paletteBlend(muted,fg,60),fill,3),1.15,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            const auto themed=sourceGlyph(src,routeInk(fg,fill,4.5));
            if(!themed.isNull())p.drawPixmap(icon.center()-QPointF(6,6),themed);
            else switch(AudioPatchbay::iconForType(src.sourceType)){
              case SourceIcon::Browser:
                p.drawEllipse(icon.adjusted(0.7,0.7,-0.7,-0.7));
                p.drawLine(QPointF(icon.left()+1,icon.center().y()),
                           QPointF(icon.right()-1,icon.center().y()));
                p.drawEllipse(QRectF(icon.center().x()-2.2,icon.top()+0.7,4.4,8.6));
                break;
              case SourceIcon::Media:{
                QPainterPath play;
                play.moveTo(icon.left()+2.8,icon.top()+1.7);
                play.lineTo(icon.right()-1,icon.center().y());
                play.lineTo(icon.left()+2.8,icon.bottom()-1.7);
                play.closeSubpath();
                p.drawPath(play);
                break;
              }
              case SourceIcon::Microphone:
                p.drawRoundedRect(QRectF(icon.center().x()-1.9,icon.top()+0.2,3.8,6),1.9,1.9);
                p.drawArc(QRectF(icon.left()+1,icon.top()+1.7,8,7),185*16,170*16);
                p.drawLine(QPointF(icon.center().x(),icon.bottom()-2),
                           QPointF(icon.center().x(),icon.bottom()));
                break;
              case SourceIcon::Speaker:{
                QPainterPath cone;
                cone.moveTo(icon.left()+1,icon.top()+3.4);
                cone.lineTo(icon.left()+3.7,icon.top()+3.4);
                cone.lineTo(icon.left()+6.3,icon.top()+1);
                cone.lineTo(icon.left()+6.3,icon.bottom()-1);
                cone.lineTo(icon.left()+3.7,icon.bottom()-3.4);
                cone.lineTo(icon.left()+1,icon.bottom()-3.4);
                cone.closeSubpath();p.drawPath(cone);
                p.drawArc(QRectF(icon.left()+4,icon.top()+0.3,6,9.5),-65*16,130*16);
                break;
              }
              case SourceIcon::Waveform:
                p.drawLine(QPointF(icon.left()+2,icon.center().y()-2),
                           QPointF(icon.left()+2,icon.center().y()+2));
                p.drawLine(QPointF(icon.center().x(),icon.top()+1),
                           QPointF(icon.center().x(),icon.bottom()-1));
                p.drawLine(QPointF(icon.right()-2,icon.center().y()-3),
                           QPointF(icon.right()-2,icon.center().y()+3));
                break;
            }
            p.setBrush(focused?accent:muted);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(portX(),firstY+i*rowStep()),2.3+emphasis,2.3+emphasis);
            p.setFont(captionFont);
        }
        if(routes.isEmpty()){
            p.setPen(caption);
            p.drawText(QRect(7,35,width()-14,55),Qt::AlignHCenter|Qt::TextWordWrap,
                       "No active OBS audio sources");
        }
        if(hasFocus()){
            QStyleOptionFocusRect option;
            option.initFrom(this);
            option.state|=QStyle::State_HasFocus|QStyle::State_KeyboardFocusChange;
            option.rect=rect().adjusted(2,2,-2,-2);
            option.backgroundColor=palette().color(QPalette::Window);
            style()->drawPrimitive(QStyle::PE_FrameFocusRect,&option,&p,this);
        }
    }
    void hideEvent(QHideEvent *event) override {resetDrag();QWidget::hideEvent(event);}
    void contextMenuEvent(QContextMenuEvent *event) override {
        if(trackAt(event->pos())==monitorTarget&&onContextTarget){
            onContextTarget(monitorTarget,event->globalPos());
            event->accept(); // don't propagate to OBS's Audio Mixer context menu
            return;
        }
        if(onContextSends){
            const auto point=event->pos();
            const int target=trackAt(point);
            QList<SendTarget> candidates;
            if(target>monitorTarget&&!selected.isEmpty()){
                candidates.append({selected,deviceId(target)});
            }else if(target<0&&sourceAt(point)<0){
                QPainterPathStroker hit;hit.setWidth(8);
                for(int i=0;i<routes.size();++i)
                    for(int t=monitorTarget+1;t<=targetCount();++t)
                        if(visibleWire(routes[i],t)&&hit.createStroke(cable(firstY+i*rowStep(),t)).contains(point))
                            candidates.append({routes[i].id,deviceId(t)});
            }
            if(!candidates.isEmpty()){
                onContextSends(candidates,event->globalPos());
                event->accept();return;
            }
        }
        QWidget::contextMenuEvent(event);
    }
    void mousePressEvent(QMouseEvent *event) override {
        if(event->button()!=Qt::LeftButton){
            QWidget::mousePressEvent(event);
            return;
        }
        const QPoint pos=event->position().toPoint();
        pressedSource=sourceAt(pos);
        pressPoint=pos;
        dragPoint=pos;
        dragging=false;
        dragId=(pressedSource>=0)?routes.at(pressedSource).id:QString();
        if(pressedSource<0){
            const int track=trackAt(pos);
            if(track>0&&onTrack)onTrack(track);
        }
        event->accept();
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if(pressedSource>=0&&(event->buttons()&Qt::LeftButton)){
            const QPoint current=event->position().toPoint();
            if(!dragging&&(current-pressPoint).manhattanLength()>=QApplication::startDragDistance())
                dragging=true;
            if(dragging){
                dragPoint=current;
                setHover(trackAt(current),dragId);
                setCursor(Qt::CrossCursor);
                update();
            }
        }else{
            const QPoint point=event->position().toPoint();
            const int target=trackAt(point);
            const int sourceIndex=sourceAt(point);
            const QString sourceId=sourceIndex>=0?routes.at(sourceIndex).id:QString();
            setHover(target,sourceId);
            if(target>0||sourceIndex>=0)setCursor(Qt::PointingHandCursor);else unsetCursor();
            if(sourceIndex>=0){
                const auto &src=routes.at(sourceIndex);
                QStringList state;
                if(src.muted)state<<"Muted";
                if(!src.enabled)state<<"Disabled";
                if(!src.audioActive)state<<"OBS audio inactive";
                switch(AudioPatchbay::activityForSource(src)){
                    case ActivityState::Active:state<<"Signal detected";break;
                    case ActivityState::Silent:state<<"Measured silence";break;
                    case ActivityState::Muted:break;
                    case ActivityState::Unknown:state<<"Signal not measured";break;
                }
                setToolTip(src.name+(state.isEmpty()?QString():(" · "+state.join(" · "))));
            }else if(target>0){
                int incoming=0;
                for(const auto &src:routes)if(hasConnection(src,target))++incoming;
                QString signal;
                switch(outputActivity(target)){
                    case ActivityState::Active:signal="signal detected";break;
                    case ActivityState::Silent:signal="measured silence";break;
                    case ActivityState::Muted:signal="routed sources muted or disabled";break;
                    case ActivityState::Unknown:signal="no fresh signal";break;
                }
                if(target==monitorTarget)
                    setToolTip(QStringLiteral("Headphones · native OBS Monitor · right-click for monitoring options · %1 connected %2 · %3 · not Track 7")
                        .arg(incoming).arg(incoming==1?"source":"sources",signal));
                else if(target>monitorTarget)
                    setToolTip(devices[target-monitorTarget-1].name+
                        " · Independent Audio Monitor send · right-click for send settings · may play despite source mute; avoid feedback loops");
                else
                    setToolTip(QStringLiteral("Track %1 · %2 connected %3 · %4")
                        .arg(target).arg(incoming).arg(incoming==1?"source":"sources",signal));
            }else{
                setToolTip("Drag a source to an output or headphones; hover to inspect signal paths.");
            }
        }
        event->accept();
    }
    void leaveEvent(QEvent *event) override {
        if(!dragging && (hoveredTarget>0 || !hoveredSource.isEmpty())){
            setHover(-1,{});
            unsetCursor();
        }
        QWidget::leaveEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if(event->button()!=Qt::LeftButton){
            QWidget::mouseReleaseEvent(event);return;
        }
        const int target=trackAt(event->position().toPoint());
        const QString origin=dragId;
        const bool wasDragging=dragging;
        const bool clickedSource=pressedSource>=0;
        resetDrag();
        if(wasDragging&&target>0&&!origin.isEmpty()){
            if(onConnect)onConnect(origin,target);
        }else if(!wasDragging&&clickedSource){
            if(onSource)onSource(origin);
        }
        event->accept();
    }
    void keyPressEvent(QKeyEvent *event) override {
        if(event->key()==Qt::Key_Escape&&dragging){
            resetDrag();
            event->accept();
            return;
        }
        if(event->key()==Qt::Key_Up||event->key()==Qt::Key_Down){
            if(!routes.isEmpty()){
                int index=-1;
                for(int i=0;i<routes.size();++i)if(routes.at(i).id==selected){index=i;break;}
                if(index<0)index=0;
                else index=(index+(event->key()==Qt::Key_Down?1:-1)+routes.size())%routes.size();
                if(onSource)onSource(routes.at(index).id);
                event->accept();
                return;
            }
        }
        if(event->key()>=Qt::Key_1&&event->key()<=Qt::Key_6){
            const int track=event->key()-Qt::Key_0;
            if(!selected.isEmpty()&&track<=targetCount()&&onTrack){
                onTrack(track);
                event->accept();
                return;
            }
        }
        if(event->key()==Qt::Key_M){
            if(!selected.isEmpty()&&onTrack){
                onTrack(monitorTarget);
                event->accept();
                return;
            }
        }
        if(((event->key()==Qt::Key_F10&&(event->modifiers()&Qt::ShiftModifier))||event->key()==Qt::Key_Menu)&&
           !selected.isEmpty()&&onContextTarget){
            onContextTarget(monitorTarget,mapToGlobal(trackRect(monitorTarget).center()));
            event->accept();
            return;
        }
        QWidget::keyPressEvent(event);
    }
};
AudioPatchbay::AudioPatchbay(Query q,ToggleTrack t,ChangeMonitoring m,
                             QWidget *parent,SetTrack s,SignalProvider levelProvider,bool monitorOnly)
    :QWidget(parent),query(std::move(q)),toggle(std::move(t)),
     monitor(std::move(m)),monitorOnlyAvailable(monitorOnly),setTrack(std::move(s)),levels(std::move(levelProvider)){
    setObjectName("aftermarket-audio-patchbay");
    setWindowTitle("AudioBus");
    auto *root=new QVBoxLayout(this);
    root->setContentsMargins(4,3,4,3);
    root->setSpacing(3);
    auto *header=new QHBoxLayout;
    header->setSpacing(5);
    auto *heading=new QLabel("AudioBus",this);
    heading->setObjectName("aftermarket-route-heading");
    auto font=heading->font();
    font.setWeight(QFont::DemiBold);
    heading->setFont(font);
    header->addWidget(heading);
    header->addStretch();
    root->addLayout(header);
    auto *scroll=new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    canvas=new Canvas(scroll);
    canvas->onSource=[this](const QString &id){selectSource(id);};
    canvas->onTrack=[this](int track){
        if(track==7)toggleMonitorOutput();
        else if(track>7)toggleDevice(canvas->deviceId(track));
        else toggleTrack(track);
    };
    canvas->onConnect=[this](const QString &id,int track){
        if(track>7)connectDevice(id,canvas->deviceId(track));
        else connectRoute(id,track);
    };
    scroll->setWidget(canvas);
    root->addWidget(scroll,1);
    monitorMenu=new QMenu(this);
    monitorMenu->setObjectName("aftermarket-monitor-mode-menu");
    monitorMenu->setTitle("Native OBS monitoring");
    auto *group=new QActionGroup(monitorMenu);
    group->setExclusive(true);
    for(int mode=0;mode<=2;++mode){
        if(mode==1&&!monitorOnlyAvailable)continue;
        const QString label=mode==0?"Off":mode==1?"Monitor Only":monitorOnlyAvailable?"Monitor and Output":"Monitor On";
        auto *action=monitorMenu->addAction(label);
        action->setCheckable(true);
        action->setData(mode);
        group->addAction(action);
        connect(action,&QAction::triggered,this,[this,mode]{setMonitoring(mode);});
    }
    canvas->onContextTarget=[this](int target,const QPoint &global){
        if(target!=7||selected.isEmpty())return;
        syncMonitorMenu();
        monitorMenu->popup(global);
    };
    canvas->onContextSends=[this](const QList<Canvas::SendTarget> &candidates,const QPoint &global){
        auto *menu=new QMenu(this);
        menu->setObjectName("aftermarket-device-send-menu");
        connect(menu,&QMenu::aboutToHide,menu,&QObject::deleteLater);
        for(const auto &candidate:candidates){
            QMenu *editor=menu;
            if(candidates.size()>1){
                const auto source=std::find_if(routes.begin(),routes.end(),[&](const auto &r){return r.id==candidate.first;});
                const auto device=std::find_if(destinations.begin(),destinations.end(),[&](const auto &d){return d.id==candidate.second;});
                if(source==routes.end()||device==destinations.end())continue;
                editor=menu->addMenu(source->name+" → "+device->name);
            }
            populateDeviceSendMenu(editor,candidate.first,candidate.second);
        }
        if(menu->isEmpty()){delete menu;return;}
        menu->popup(global);
    };
    timer=new QTimer(this);
    timer->setInterval(950);
    connect(timer,&QTimer::timeout,this,[this]{
        if(!isVisible())return;
        if(!changeProvider||changeProvider()!=seenGeneration||
           (sourceOrder&&sourceOrder()!=seenOrder)||!lastScan.isValid()||lastScan.elapsed()>=5000)refresh();
    });
    timer->start();
    signalTimer=new QTimer(this);
    signalTimer->setInterval(160);
    connect(signalTimer,&QTimer::timeout,this,[this]{
        if(isVisible())refreshLevels();
    });
    signalTimer->start();
    refresh();
}
void AudioPatchbay::setMotionProvider(std::function<bool()> provider){canvas->setMotionProvider(std::move(provider));}
int AudioPatchbay::routeCount() const{return routes.size();}
QString AudioPatchbay::selectedId() const{return selected;}
bool AudioPatchbay::showAllWires() const{return canvas->showAll;}
void AudioPatchbay::setShowAllWires(bool enabled){canvas->setShowAll(enabled);}
void AudioPatchbay::populateRoutingMenu(QMenu *menu){
    if(!menu)return;
    // QMenu/QAction own the native checked, hover, focus and disabled
    // rendering. No stylesheet, Unicode refresh glyph, or fixed accent.
    auto *wires=menu->addAction("Show all wires");
    wires->setObjectName("aftermarket-show-all-wires");
    wires->setToolTip("Show connections from every OBS audio source; otherwise show only the selected source.");
    wires->setCheckable(true);
    wires->setChecked(showAllWires());
    QPointer<AudioPatchbay> safe=this;
    connect(wires,&QAction::toggled,menu,[safe](bool enabled){
        if(safe)safe->setShowAllWires(enabled);
    });
    // Take the refresh SHAPE from the active Qt style, then tint its alpha
    // mask with the actual OBS menu foreground color. The system desktop's
    // "view-refresh" icon theme can be bright blue even when OBS is dark.
    // Build on each menu opening so live OBS theme changes are reflected.
    const int iconSide=qBound(14,menu->style()->pixelMetric(
        QStyle::PM_SmallIconSize,nullptr,menu),24);
    QToolButton probe(menu);probe.setProperty("class","icon-refresh");probe.ensurePolished();
    auto refreshIcon=probe.icon();
    if(refreshIcon.isNull())refreshIcon=menu->style()->standardIcon(QStyle::SP_BrowserReload,nullptr,menu);
    QPixmap refreshGlyph=refreshIcon.pixmap(iconSide,iconSide);
    if(!refreshGlyph.isNull()){
        QPainter tint(&refreshGlyph);
        tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint.fillRect(refreshGlyph.rect(),menu->palette().color(QPalette::Text));
    }
    auto *reload=menu->addAction(QIcon(refreshGlyph),"Refresh audio routes");
    reload->setObjectName("aftermarket-refresh-audio-routes");
    reload->setToolTip("Read current audio routes from OBS.");
    connect(reload,&QAction::triggered,menu,[safe]{
        if(safe){safe->refreshDevices();safe->refresh();}
    });
    if(!availableDevices.isEmpty()){
        auto *devices=menu->addMenu("Device destinations");
        devices->setObjectName("aftermarket-device-visibility");
        for(const auto &device:availableDevices){
            auto *action=devices->addAction(device.name);
            action->setCheckable(true);
            action->setChecked(!hiddenDevices.contains(device.id));
            connect(action,&QAction::toggled,devices,[safe,action,id=device.id](bool visible){
                if(safe&&!safe->setDeviceVisible(id,visible)){
                    const QSignalBlocker blocker(action);action->setChecked(!visible);
                    safe->notify("Could not save device visibility",true);
                }
            });
        }
    }
}
void AudioPatchbay::setDeviceBackend(DeviceQuery devices,SetDeviceSend send){
    deviceQuery=std::move(devices);setDeviceSend=std::move(send);
    refreshDevices();refresh();
}
void AudioPatchbay::refreshDevices(){
    availableDevices=deviceQuery?deviceQuery():QVector<DeviceDestination>{};
    applyDeviceVisibility();
}
void AudioPatchbay::applyDeviceVisibility(){
    destinations.clear();
    for(const auto &device:availableDevices)
        if(!hiddenDevices.contains(device.id))destinations.append(device);
    canvas->setDevices(destinations);
}
void AudioPatchbay::setDeviceVisibilityFile(QString file){
    deviceVisibilityFile=std::move(file);hiddenDevices.clear();
    QFile input(deviceVisibilityFile);
    if(input.open(QIODevice::ReadOnly)&&input.size()<=65536){
        auto root=QJsonDocument::fromJson(input.readAll()).object();
        if(root.value("version").toInt()==1)
            for(const auto &value:root.value("hidden").toArray()){
                const auto id=value.toString();
                if(!id.isEmpty()&&!hiddenDevices.contains(id))hiddenDevices.append(id);
            }
    }
    applyDeviceVisibility();
}
bool AudioPatchbay::setDeviceVisible(const QString &id,bool visible){
    auto next=hiddenDevices;
    if(visible)next.removeAll(id);
    else if(!next.contains(id))next.append(id);
    if(next==hiddenDevices)return true;
    if(!deviceVisibilityFile.isEmpty()){
        QJsonArray hidden;
        for(const auto &item:next)hidden.append(item);
        const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"hidden",hidden}}).toJson();
        QSaveFile output(deviceVisibilityFile);
        if(!output.open(QIODevice::WriteOnly)||output.write(bytes)!=bytes.size()||!output.commit())return false;
    }
    hiddenDevices=next;applyDeviceVisibility();return true;
}
void AudioPatchbay::setDeviceParameterWriter(DeviceParameterWriter writer){
    deviceParameterWriter=std::move(writer);
}
bool AudioPatchbay::populateDeviceSendMenu(QMenu *menu,const QString &id,const QString &device){
    if(!menu)return false;
    const auto current=query?query():routes;
    const auto source=std::find_if(current.begin(),current.end(),[&](const auto &r){return r.id==id;});
    const auto dest=std::find_if(destinations.begin(),destinations.end(),[&](const auto &d){return d.id==device;});
    if(source==current.end()||dest==destinations.end())return false;
    menu->addSection(source->name+" → "+dest->name);
    const auto send=std::find_if(source->deviceSends.begin(),source->deviceSends.end(),[&](const auto &s){return s.deviceId==device;});
    if(send==source->deviceSends.end()){
        auto *add=menu->addAction("Connect independent send");
        connect(add,&QAction::triggered,menu,[this,id,device]{connectDevice(id,device);});
        return true;
    }
    const auto matches=std::count_if(source->deviceSends.begin(),source->deviceSends.end(),[&](const auto &s){return s.deviceId==device;});
    if(!send->managed||matches!=1){
        menu->addAction("External or duplicate filters — edit in OBS Filters")->setEnabled(false);
        return true;
    }
    if(deviceParameterWriter){
        auto *mute=menu->addAction("Mute independent send");
        mute->setObjectName("aftermarket-send-muted");
        mute->setCheckable(true);mute->setChecked(send->muted);
        connect(mute,&QAction::toggled,menu,[this,id,device,mute](bool muted){
            const bool ok=deviceParameterWriter&&deviceParameterWriter(id,device,DeviceParameter::Muted,muted?1:0);
            if(!ok){const QSignalBlocker blocker(mute);mute->setChecked(!muted);}
            refresh();notify(ok?"Updated independent send mute":"Send unavailable or linked",!ok);
        });
        auto addEditor=[this,menu,id,device](const QString &label,const char *name,DeviceParameter parameter,
             int min,int max,int value,int step,const QString &suffix,double factor){
            auto *action=new QWidgetAction(menu);
            auto *row=new QWidget(menu);
            auto *layout=new QHBoxLayout(row);layout->setContentsMargins(8,2,8,2);
            layout->addWidget(new QLabel(label,row));
            auto *spin=new QSpinBox(row);
            spin->setObjectName(name);
            spin->setRange(min,max);spin->setSingleStep(step);
            spin->setSuffix(suffix);spin->setKeyboardTracking(false);
            spin->setValue(value);
            layout->addStretch();layout->addWidget(spin);
            action->setDefaultWidget(row);menu->addAction(action);
            connect(spin,qOverload<int>(&QSpinBox::valueChanged),row,
                [this,id,device,parameter,factor,spin,previous=value](int next)mutable{
                    if(deviceParameterWriter&&deviceParameterWriter(id,device,parameter,next*factor)){
                        previous=next;refresh();notify("Updated independent send");
                    }else{
                        const QSignalBlocker block(spin);spin->setValue(previous);
                        refresh();notify("Send unavailable or linked; edit in OBS Filters",true);
                    }
                });
        };
        addEditor("Gain","aftermarket-send-gain",DeviceParameter::Gain,0,100,qRound(send->volume),5,"%",1);
        addEditor("Pan","aftermarket-send-pan",DeviceParameter::Pan,-100,100,qRound(send->balance*100),5,"%",.01);
        addEditor("Delay","aftermarket-send-delay",DeviceParameter::Delay,0,10000,send->delayMs,10," ms",1);
    }
    auto *disconnect=menu->addAction("Remove independent send");
    connect(disconnect,&QAction::triggered,menu,[this,id,device]{
        const bool ok=setDeviceSend&&setDeviceSend(id,device,false);
        refresh();notify(ok?"Disconnected independent device send":"Device send could not be disconnected",!ok);
    });
    return true;
}
int AudioPatchbay::deviceDestinationCount()const{return destinations.size();}
bool AudioPatchbay::connectDevice(const QString &id,const QString &device){
    if(!setDeviceSend||device.isEmpty()||
       std::none_of(destinations.begin(),destinations.end(),[&](const auto &d){return d.id==device;}))return false;
    const auto current=query?query():routes;
    const auto source=std::find_if(current.begin(),current.end(),[&](const auto &r){return r.id==id;});
    if(source==current.end())return false;
    if(std::any_of(source->deviceSends.begin(),source->deviceSends.end(),[&](const auto &s){return s.deviceId==device;})){
        refresh();selectSource(id);return true;
    }
    const bool ok=setDeviceSend(id,device,true);
    refresh();if(ok)selectSource(id);
    notify(ok?"Connected independent device send":"Cannot connect device (unavailable, external filter or feedback risk)",!ok);
    return ok;
}
bool AudioPatchbay::toggleDevice(const QString &device){
    if(selected.isEmpty()||!setDeviceSend)return false;
    const auto current=query?query():routes;
    const auto source=std::find_if(current.begin(),current.end(),[&](const auto &r){return r.id==selected;});
    if(source==current.end())return false;
    const auto send=std::find_if(source->deviceSends.begin(),source->deviceSends.end(),[&](const auto &s){return s.deviceId==device;});
    if(send==source->deviceSends.end())return connectDevice(selected,device);
    if(!send->managed){notify("External Audio Monitor filter: edit it in OBS Filters",true);return false;}
    const bool ok=setDeviceSend(selected,device,false);
    refresh();notify(ok?"Disconnected independent device send":"Device send could not be disconnected",!ok);
    return ok;
}
int AudioPatchbay::visibleCableCount() const{return canvas->visibleCableCount();}
void AudioPatchbay::setSourceOrderProvider(SourceOrderProvider provider){
    sourceOrder=std::move(provider);
    refresh();
}
void AudioPatchbay::setChangeProvider(std::function<quint64()> provider){
    changeProvider=std::move(provider);
    timer->setInterval(changeProvider?200:950);
    refresh();
}
void AudioPatchbay::hideEvent(QHideEvent *event){
    timer->stop();signalTimer->stop();
    QWidget::hideEvent(event);
}
void AudioPatchbay::showEvent(QShowEvent *event){
    QWidget::showEvent(event);
    timer->start();signalTimer->start();
    refreshDevices();
    // Keep native routing state current when the live page is shown.
    refresh();
}
void AudioPatchbay::refresh(){
    // Snapshot the generation before querying, so events arriving during
    // enumeration remain pending for the next GUI tick.
    seenGeneration=changeProvider?changeProvider():0;
    lastScan.start();
    if(query)setProperty("aftermarket-route-scan-count",QVariant::fromValue(++scanCount));
    auto latest=query?query():routes;
    seenOrder=sourceOrder?sourceOrder():QStringList{};
    if(sourceOrder){
        const auto &order=seenOrder;
        if(!order.isEmpty()){
            QHash<QString,int> ranks;
            for(int i=0;i<order.size();++i)if(!ranks.contains(order[i]))ranks.insert(order[i],i);
            std::stable_sort(latest.begin(),latest.end(),[&](const RouteSource &a,const RouteSource &b){
                return ranks.value(a.id,order.size())<ranks.value(b.id,order.size());
            });
        }
    }
    // Audio meter state is refreshed independently; preserve its values
    // across the slower authoritative OBS routing poll. Otherwise every
    // polling tick would otherwise reset measured source activity.
    for(auto &incoming:latest)
        for(const auto &old:routes)if(old.id==incoming.id){
            incoming.signalKnown=old.signalKnown;
            incoming.signalActive=old.signalActive;
            break;
        }
    if(latest==routes&&!selected.isEmpty())return;
    routes=latest;
    auto exists=[this](const QString &id){
        return std::any_of(routes.begin(),routes.end(),[&](const RouteSource &r){return r.id==id;});
    };
    if(!exists(selected))selected=routes.isEmpty()?QString{}:routes.first().id;
    refreshLevels();
    syncControls();
}
void AudioPatchbay::syncMonitorMenu(){
    int mode=-1;
    for(const auto &src:routes)if(src.id==selected){mode=src.monitor;break;}
    monitorMenu->setEnabled(mode>=0);
    for(auto *action:monitorMenu->actions())
        action->setChecked(action->data().toInt()==mode);
}
void AudioPatchbay::syncControls(){
    syncMonitorMenu();
    canvas->setRoutes(routes,selected);
}
void AudioPatchbay::refreshLevels(){
    if(!levels)return;
    const auto measured=levels(routes);
    bool changed=false;
    for(auto &src:routes){
        const auto value=measured.value(src.id);
        if(src.signalKnown!=value.known||src.signalActive!=value.active){
            src.signalKnown=value.known;
            src.signalActive=value.active;
            changed=true;
        }
    }
    if(changed)canvas->setRoutes(routes,selected);
}
bool AudioPatchbay::sourceSignal(const QString &id)const{return canvas->sourceSignal(id);}
bool AudioPatchbay::outputSignal(int track)const{return canvas->outputSignal(track);}
AudioPatchbay::ActivityState AudioPatchbay::sourceActivity(const QString &id)const{
    return canvas->sourceActivity(id);
}
AudioPatchbay::ActivityState AudioPatchbay::outputActivity(int target)const{
    return canvas->outputActivity(target);
}
void AudioPatchbay::notify(const QString &message,bool failed){
    canvas->setStatusTip(message);
    canvas->setAccessibleDescription(message);
    if(failed&&isVisible())
        QToolTip::showText(canvas->mapToGlobal(QPoint(12,20)),message,canvas);
}
bool AudioPatchbay::selectSource(const QString &id){
    const auto found=std::find_if(routes.begin(),routes.end(),
        [&](const RouteSource &route){return route.id==id;});
    if(found==routes.end())return false;
    selected=id;
    syncControls();
    return true;
}
bool AudioPatchbay::toggleTrack(int track){
    if(selected.isEmpty()||track<1||track>6||!toggle)return false;
    const bool ok=toggle(selected,track);
    refresh();
    notify(ok?QStringLiteral("Updated track %1 in OBS").arg(track):
                       QStringLiteral("Source unavailable; OBS routing unchanged"));
    return ok;
}
bool AudioPatchbay::connectRoute(const QString &id,int track){
    if(track==7)return connectMonitor(id);
    if(id.isEmpty()||track<1||track>6)return false;
    // Read OBS again immediately before the drop. Repeated drops onto an
    // existing connection are idempotent; they must never disconnect audio.
    const auto current=query?query():routes;
    auto found=std::find_if(current.begin(),current.end(),
        [&](const RouteSource &route){return route.id==id;});
    if(found==current.end()){
        refresh();
        notify("Source unavailable; OBS routing unchanged");
        return false;
    }
    if(found->tracks&(1u<<(track-1))){
        refresh();
        selectSource(id);
        notify(QStringLiteral("Track %1 is already connected").arg(track));
        return true;
    }
    const bool ok=setTrack?setTrack(id,track,true):(toggle&&toggle(id,track));
    refresh();
    if(ok)selectSource(id);
    notify(ok?QStringLiteral("Connected source to OBS track %1").arg(track):
                       QStringLiteral("Source unavailable; OBS routing unchanged"));
    return ok;
}
bool AudioPatchbay::connectMonitor(const QString &id){
    if(id.isEmpty()||!monitor)return false;
    // OBS remains authoritative. A repeated drop must not toggle a
    // Monitor Only source into an output path (or disconnect it).
    const auto current=query?query():routes;
    const auto found=std::find_if(current.begin(),current.end(),
        [&](const RouteSource &route){return route.id==id;});
    if(found==current.end()){
        refresh();
        notify("Source unavailable; OBS monitoring unchanged");
        return false;
    }
    if(found->monitor!=0){
        refresh();
        selectSource(id);
        notify("Source is already connected to native OBS Monitor");
        return true;
    }
    // Monitor and Output preserves normal output tracks. Monitor Only
    // remains accessible via right-click on the headphones destination.
    const bool ok=monitor(id,2);
    refresh();
    if(ok)selectSource(id);
    notify(ok?"Connected source to native OBS Monitor and Output":
                        "Source unavailable; OBS monitoring unchanged");
    return ok;
}
bool AudioPatchbay::toggleMonitorOutput(){
    if(selected.isEmpty()||!monitor)return false;
    const auto current=query?query():routes;
    const auto found=std::find_if(current.begin(),current.end(),
        [&](const RouteSource &route){return route.id==selected;});
    if(found==current.end()){
        refresh();
        notify("Source unavailable; OBS monitoring unchanged");
        return false;
    }
    const int mode=found->monitor==0?2:0;
    const bool ok=monitor(selected,mode);
    refresh();
    notify(ok?(mode==0?"Disconnected from native OBS Monitor":
                                  "Connected to native OBS Monitor and Output"):
                        "Source unavailable; OBS monitoring unchanged");
    return ok;
}
bool AudioPatchbay::setMonitoring(int mode){
    if(selected.isEmpty()||mode<0||mode>2||(mode==1&&!monitorOnlyAvailable)||!monitor)return false;
    const bool ok=monitor(selected,mode);
    refresh();
    notify(ok?"Updated native OBS monitoring":"Source unavailable; monitoring unchanged");
    return ok;
}
}
