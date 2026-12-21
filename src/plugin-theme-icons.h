#pragma once
#include "shared-qt/plugin-theme-icons.hpp"
#include <QWidget>
#include <QAbstractItemModel>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QEvent>
#include <QTimer>
#include <QSignalBlocker>

namespace augment {
using PluginThemeIcons = loam::qt::PluginThemeIcons;

// Retint registered decorations and explicitly supplied category masks,
// without rebuilding a list or moving its selection. Persistent indexes follow
// reorder operations and invalidate automatically on removal/model reset.
class PalettePluginIcons final : public QObject {
public:
    static void bind(QWidget *widget,const QModelIndex &index,
                     const PluginThemeIcons::Glyph &glyph,QPalette::ColorRole role=QPalette::Text,
                     const QIcon &categoryFallback={}){
        if(!widget||!index.isValid()||(!glyph.valid()&&categoryFallback.isNull()))return;
        PalettePluginIcons *binding=nullptr;
        for(auto *child:widget->children())
            if((binding=dynamic_cast<PalettePluginIcons*>(child)))break;
        if(!binding)binding=new PalettePluginIcons(widget);
        binding->add(index,glyph,role,categoryFallback);
    }
protected:
    bool eventFilter(QObject *,QEvent *event) override {
        switch(event->type()){
        case QEvent::PaletteChange:case QEvent::ApplicationPaletteChange:
        case QEvent::StyleChange:case QEvent::EnabledChange:
        case QEvent::WindowActivate:case QEvent::WindowDeactivate:
        case QEvent::Show:case QEvent::ScreenChangeInternal:
            if(!queued_){queued_=true;QTimer::singleShot(0,this,[this]{queued_=false;refresh();});}
            break;
        default:break;
        }
        return false;
    }
private:
    struct Entry {QPersistentModelIndex index;PluginThemeIcons::Glyph glyph;QPalette::ColorRole role;QIcon categoryFallback;};
    explicit PalettePluginIcons(QWidget *widget):QObject(widget),widget_(widget){
        widget->installEventFilter(this);
    }
    void add(const QModelIndex &index,const PluginThemeIcons::Glyph &glyph,QPalette::ColorRole role,const QIcon &fallback){
        for(auto i=entries_.begin();i!=entries_.end();){
            if(!i->index.isValid())i=entries_.erase(i);
            else if(i->index==index){i->glyph=glyph;i->role=role;i->categoryFallback=fallback;apply(*i);return;}
            else ++i;
        }
        entries_.append({QPersistentModelIndex(index),glyph,role,fallback});
        apply(entries_.last());
    }
    void refresh(){
        entries_.removeIf([](const Entry &entry){return !entry.index.isValid();});
        // Decoration changes emit model signals; iterate a snapshot so a
        // consumer may rebuild its list safely during a refresh.
        const auto snapshot=entries_;
        for(const auto &entry:snapshot)apply(entry);
    }
    void apply(Entry entry){
        if(!widget_||!entry.index.isValid())return;
        auto *model=const_cast<QAbstractItemModel*>(entry.index.model());
        const auto group=widget_->isEnabled()?(widget_->isActiveWindow()?QPalette::Active:QPalette::Inactive):QPalette::Disabled;
        QIcon icon;
        if(!entry.glyph.light.isEmpty()){
            const auto palette=widget_->palette();
            const auto dpr=widget_->devicePixelRatioF();
            const auto key=entry.glyph.iconCacheKey(palette,entry.role,group,dpr);
            const auto cached=iconCache_.constFind(key);
            if(cached!=iconCache_.cend())icon=cached.value();
            else{
                icon=entry.glyph.itemIcon(palette,entry.role,group,dpr);
                if(iconCache_.size()>=32)iconCache_.clear();
                iconCache_.insert(key,icon);
            }
        }
        if(icon.isNull()&&!entry.categoryFallback.isNull()){
            const auto palette=widget_->palette();
            QList<qreal> ratios{1.,2.};
            if(!ratios.contains(widget_->devicePixelRatioF()))ratios.append(widget_->devicePixelRatioF());
            for(auto dpr:ratios)for(int n:{16,24,32}){
                const auto mask=entry.categoryFallback.pixmap(QSize(n,n),dpr,QIcon::Normal);
                if(mask.isNull())continue;
                for(auto mode:{QIcon::Normal,QIcon::Active,QIcon::Selected,QIcon::Disabled}){
                    const auto ink=palette.color(mode==QIcon::Disabled?QPalette::Disabled:group,
                        mode==QIcon::Selected?QPalette::HighlightedText:entry.role);
                    auto pix=mask;
                    {QPainter painter(&pix);painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
                     painter.fillRect(QRectF(QPointF(),pix.deviceIndependentSize()),ink);}
                    icon.addPixmap(pix,mode);
                }
            }
        }
        if(!icon.isNull()){
            // QListWidget forwards DecorationRole changes through itemChanged.
            // A palette repaint must never be mistaken for a filter edit.
            const QSignalBlocker block(widget_.data());
            model->setData(entry.index,icon,Qt::DecorationRole);
        }
    }
    QPointer<QWidget> widget_;
    QList<Entry> entries_;
    QHash<QString,QIcon> iconCache_;
    bool queued_=false;
};

} // namespace augment
