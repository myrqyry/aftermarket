#pragma once
#include <QAbstractButton>
#include <QPushButton>
#include <QToolButton>
#include <QDir>
#include <QImage>
#include <QPainter>
#include <QRegion>
inline void auditButtons(QWidget *dialog,const QString &page){
 const auto folder=qEnvironmentVariable("PRESET_ROOT")+"/buttons";
 QDir().mkpath(folder);
 int n=0;
 for(auto *b:dialog->findChildren<QAbstractButton*>()){
  if(!b->isVisible()||(!qobject_cast<QPushButton*>(b)&&!qobject_cast<QToolButton*>(b)))continue;
  if(b->width()<10||b->height()<10)continue;
  auto label=b->text();if(label.isEmpty())label=b->objectName();
  if(label.isEmpty())label=b->toolTip();
  QImage frame(b->size(),QImage::Format_ARGB32_Premultiplied);frame.fill(Qt::transparent);
  b->render(&frame,QPoint(),QRegion(),QWidget::DrawChildren);
  const auto file=folder+"/"+page+"-"+QString::number(n++);
  frame.save(file+".png");
  blog(LOG_INFO,"BUTTONAUDIT %s %s %dx%d enabled=%d",qPrintable(page),qPrintable(label),b->width(),b->height(),b->isEnabled());
 }
}
