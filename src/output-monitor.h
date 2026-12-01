#pragma once
#include <QString>
#include <QList>
#include <QHash>
#include <optional>
#include <cstdint>
namespace augment {
struct OutputSample {
 QString identity,name,canvas,encoder,resolution;
 uint64_t bytes=0,frames=0,dropped=0;
 bool reconnecting=false;
 uint32_t delay=0;
};
struct OutputRate : OutputSample {
 std::optional<double> kbps,fps;
 std::optional<uint64_t> newDrops;
 QList<double> bitrateHistory;
};
class OutputHistory {
 struct Entry {OutputSample sample;qint64 at;QList<double> history;};
 QHash<QString,Entry> previous;
public:
 QList<OutputRate> update(const QList<OutputSample> &samples,qint64 now){
  QHash<QString,Entry> next;QList<OutputRate> result;
  for(const auto &s:samples){
   if(s.identity.isEmpty()||next.contains(s.identity)||next.size()>=128)continue;
   OutputRate r;static_cast<OutputSample&>(r)=s;
   auto it=previous.constFind(s.identity);
   if(it!=previous.constEnd()&&now>it->at&&now-it->at<=10000&&
      s.bytes>=it->sample.bytes&&s.frames>=it->sample.frames&&s.dropped>=it->sample.dropped){
    double seconds=double(now-it->at)/1000.;
    r.kbps=double(s.bytes-it->sample.bytes)*8./1000./seconds;
    r.fps=double(s.frames-it->sample.frames)/seconds;
    r.newDrops=s.dropped-it->sample.dropped;
    r.bitrateHistory=it->history;r.bitrateHistory.append(*r.kbps);
    while(r.bitrateHistory.size()>60)r.bitrateHistory.removeFirst();
   }
   next.insert(s.identity,{s,now,r.bitrateHistory});result.append(r);
  }
  previous=std::move(next);return result;
 }
};
}
