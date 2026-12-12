// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDir>
#include <QPainter>
#include <QPixmapCache>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>
#include <QRegularExpression>
#include <QSvgRenderer>

namespace loam::qt {

// OBS registers the theme search paths. Keep the registry and its two inks
// in the same directory so another theme root cannot supply mismatched art.
class PluginThemeIcons {
public:
    struct Glyph {
        QString light;
        QString dark;
        bool operator==(const Glyph &other) const {
            return light == other.light && dark == other.dark;
        }
        bool valid() const {
            return !light.isEmpty() && !dark.isEmpty()
                && QSvgRenderer(light).isValid() && QSvgRenderer(dark).isValid();
        }
        // Use the monochrome light SVG as an alpha mask. Colorway's
        // fixed-ink assets remain usable by stock OBS and older consumers.
        QPixmap tinted(const QColor &foreground,QSize size,qreal dpr=1.0) const {
            if(light.isEmpty()||!foreground.isValid()||size.isEmpty()||!qIsFinite(dpr)||dpr<=0||dpr>16)return {};
            const qreal width=size.width()*dpr,height=size.height()*dpr;
            if(width>512.5||height>512.5)return {};
            const QSize physical(qRound(width),qRound(height));
            if(physical.isEmpty()||physical.width()>512||physical.height()>512)return {};
            const QFileInfo info(light);
            const auto key=QStringLiteral("loam:plugin-icon:v1:")+light+":"+
                QString::number(info.lastModified().toMSecsSinceEpoch())+":"+QString::number(info.size())+":"+
                foreground.name(QColor::HexArgb)+":"+QString::number(physical.width())+"x"+
                QString::number(physical.height())+":"+QString::number(dpr,'g',12);
            QPixmap cached;
            if(QPixmapCache::find(key,&cached))return cached;
            QSvgRenderer svg(light);
            if(!svg.isValid())return {};
            QPixmap pix(physical);pix.fill(Qt::transparent);
            {QPainter painter(&pix);
             painter.setRenderHint(QPainter::Antialiasing);
             svg.render(&painter,QRectF(QPointF(0,0),QSizeF(physical)));
             painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
             painter.fillRect(pix.rect(),foreground);}
            pix.setDevicePixelRatio(dpr);
            QPixmapCache::insert(key,pix);
            return pix;
        }
        QIcon itemIcon(const QPalette &palette,QPalette::ColorRole role=QPalette::Text,
                       QPalette::ColorGroup group=QPalette::Active,qreal deviceRatio=1.0) const {
            if(!valid())return {};
            QIcon icon;
            const auto normal=palette.color(group,role);
            const auto selected=palette.color(group,QPalette::HighlightedText);
            const auto disabled=palette.color(QPalette::Disabled,role);
            // Standard Qt pixmap icon (no plugin-defined icon engine survives
            // teardown). Provide native size and common high-DPI variants.
            QList<qreal> ratios{1.0,2.0};
            if(!ratios.contains(deviceRatio))ratios.append(deviceRatio);
            for(qreal dpr : ratios){
                for(int n:{16,24,32}){
                    const QSize size(n,n);
                    icon.addPixmap(tinted(normal,size,dpr),QIcon::Normal);
                    icon.addPixmap(tinted(normal,size,dpr),QIcon::Active);
                    icon.addPixmap(tinted(selected,size,dpr),QIcon::Selected);
                    icon.addPixmap(tinted(disabled,size,dpr),QIcon::Disabled);
                }
            }
            return icon;
        }
    };

    PluginThemeIcons() {
        for(const auto &root : QDir::searchPaths("theme")){
            const QDir directory(QDir(root).filePath("icons/colorway/plugins"));
            QFile file(directory.filePath("bindings.json"));
            if(!file.exists())continue;
            if(!file.open(QIODevice::ReadOnly) || file.size()>64*1024)return;
            const auto document=QJsonDocument::fromJson(file.readAll());
            const auto object=document.object();
            if(!document.isObject() || object.value("version").toInt()!=1 ||
               !object.value("sources").isObject() || !object.value("docks").isObject() ||
               !object.value("filters").isObject())return;
            directory_=directory;
            sources_=object.value("sources").toObject();
            docks_=object.value("docks").toObject();
            filters_=object.value("filters").toObject();
            dockClasses_=object.value("dockClasses").toObject();
            return;
        }
    }
    Glyph source(const QString &id,const QString &versioned={}) const {
        if(!versioned.isEmpty()){
            auto result=glyph(sources_,versioned);
            if(result.valid())return result;
        }
        return glyph(sources_,id);
    }
    Glyph dock(const QString &id,const QString &contentClass={}) const {
        // A dynamic Source Dock title may collide with another plugin ID.
        // Recognized widget identity wins even when its artwork is missing.
        if(dockClasses_.contains(contentClass))return glyph(dockClasses_,contentClass);
        return glyph(docks_,id);
    }
    Glyph filter(const QString &id) const {return glyph(filters_,id);}
private:
    Glyph glyph(const QJsonObject &bindings,const QString &id) const {
        const auto name=bindings.value(id).toString();
        static const QRegularExpression safe(QStringLiteral("^[a-z0-9-]+$"));
        if(name.isEmpty() || !safe.match(name).hasMatch())return {};
        const auto light=directory_.filePath("normal/"+name+".svg");
        const auto dark=directory_.filePath("selected/"+name+".svg");
        if(!QFileInfo(light).isFile() || !QFileInfo(dark).isFile())return {};
        return {light,dark};
    }
    QDir directory_;
    QJsonObject sources_,docks_,filters_,dockClasses_;
};

} // namespace loam::qt
