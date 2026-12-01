#include "surface-textures.h"
#include "augment.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QJsonArray>
#include <QPushButton>
#include <QThread>
#include <iostream>
#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAILED "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
static bool put(QString path,QByteArray data){QFile f(path);return f.open(QIODevice::WriteOnly)&&f.write(data)==data.size();}
int main(int argc,char **argv){
 QApplication app(argc,argv);QTemporaryDir dir;REQUIRE(dir.isValid());
 REQUIRE(QDir().mkpath(dir.filePath("patterns")));
 QDir::setSearchPaths("theme",{dir.path()});
 REQUIRE(put(dir.filePath("patterns/pattern.svg"),"<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><path fill='#908caa' fill-opacity='0.5' d='M0 0h4v8H0z'/></svg>"));
 REQUIRE(put(dir.filePath("patterns/weave.svg"),"<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><path fill='#908caa' fill-opacity='0.5' d='M0 0h8v4H0z'/></svg>"));
 REQUIRE(put(dir.filePath("patterns/bad.svg"),"<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><image href='https://example.org/x'/></svg>"));
 REQUIRE(put(dir.filePath("patterns/implicit.svg"),"<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><path fill='#908caa' fill-opacity='0.5' d='M0 0h4v8H0z'/><path d='M4 0h4v8H4z'/></svg>"));
 const QString native="QPushButton {background-color:#202020; /* aftermarket-surface:buttons */ background-image:none; border:none;}";
 app.setStyleSheet(native);
 const auto path=dir.filePath("rules.json");REQUIRE(put(path,"{\"enabled\":true,\"rules\":[]}"));
 QPushButton button;button.resize(80,40);button.show();app.processEvents();
 const auto plain=button.grab().toImage();
 {
 augment::Controller c(path);
 REQUIRE(c.textureRoles().contains("buttons"));
 REQUIRE(c.texturePatterns().contains("weave.svg"));
 REQUIRE(!c.texturePatterns().contains("bad.svg"));
 REQUIRE(!c.texturePatterns().contains("implicit.svg"));
 const QJsonObject layer1{{"pattern","pattern.svg"},{"strength",100},{"scale",100},{"ink","#ff0000"},{"rotation",0}};
 const QJsonObject role{{"mode","custom"},{"layers",QJsonArray{layer1}}};
 const auto first=augment::SurfaceTextures::preview(role);
 REQUIRE(!first.isNull());
 const auto repeated=augment::SurfaceTextures::preview(role);
 REQUIRE(repeated.cacheKey()==first.cacheKey());
 REQUIRE(put(dir.filePath("patterns/pattern.svg"),"<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><path fill='#908caa' fill-opacity='0.5' d='M4 0h4v8H4z'/></svg>"));
 REQUIRE(augment::SurfaceTextures::preview(role)!=first);
 REQUIRE(put(dir.filePath("patterns/pattern.svg"),"<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><path fill='#908caa' fill-opacity='0.5' d='M0 0h4v8H0z'/></svg>"));
 const QJsonObject layer2{{"pattern","weave.svg"},{"strength",100},{"scale",100},{"ink","#00ff00"},{"rotation",0}};
 QJsonObject settings{{"buttons",QJsonObject{{"mode","custom"},{"layers",QJsonArray{layer1,layer2}}}}};
 QString error;
 REQUIRE(c.setTextureSettings(settings,&error));app.processEvents();
 auto custom=button.grab().toImage();REQUIRE(custom!=plain);
 REQUIRE(custom.pixelColor(1,1).green()>custom.pixelColor(1,6).green());
 REQUIRE(custom.pixelColor(1,6).red()>custom.pixelColor(6,6).red());
 REQUIRE(c.textureSettings()==settings);
 auto invalid=settings;invalid["buttons"]=QJsonObject{{"mode","custom"},{"layers",QJsonArray{QJsonObject{{"pattern","../rules.json"}}}}};
 REQUIRE(!c.setTextureSettings(invalid,&error));REQUIRE(c.textureSettings()==settings);
 c.setRuntimeSafeMode(true);app.processEvents();REQUIRE(app.styleSheet()==native);REQUIRE(button.grab().toImage()==plain);
 c.setRuntimeSafeMode(false);app.processEvents();REQUIRE(button.grab().toImage()==custom);
 const auto newNative=native;app.setStyleSheet("QPushButton { background:#777777; }");app.processEvents();REQUIRE(!c.textureRoles().contains("buttons"));
 REQUIRE(!app.styleSheet().contains("aftermarket-surface"));
 app.setStyleSheet(newNative);app.processEvents();app.processEvents();REQUIRE(button.grab().toImage()==custom);
 REQUIRE(c.setTextureSettings(QJsonObject{{"buttons",QJsonObject{{"mode","none"}}}},&error));app.processEvents();
 REQUIRE(button.grab().toImage()==plain);
 REQUIRE(c.setTextureSettings({},&error));REQUIRE(app.styleSheet()==native);
 }
 REQUIRE(app.styleSheet()==native);
 const QString patterned="QPushButton {background-color:#202020; /* aftermarket-surface:buttons */ background-image:url(theme:patterns/pattern.svg); border:none;}";
 app.setStyleSheet(patterned);app.processEvents();
 const auto inherited=button.grab().toImage();REQUIRE(inherited!=plain);
 {
 augment::Controller c(path);
 REQUIRE(c.setTextureSettings(QJsonObject{{"buttons",QJsonObject{{"mode","none"}}}}));app.processEvents();
 REQUIRE(button.grab().toImage()==plain);
 REQUIRE(c.setTextureSettings({}));app.processEvents();
 REQUIRE(app.styleSheet()==patterned&&button.grab().toImage()==inherited);
 }
 return 0;
}
