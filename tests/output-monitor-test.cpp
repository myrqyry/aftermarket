#include "output-monitor.h"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<"\n";return 1;}}while(0)
using namespace augment;
int main(){
 OutputHistory history;
 OutputSample a; a.identity="fixture";a.name="Portrait";a.bytes=1000;a.frames=60;a.dropped=2;
 auto r=history.update({a},1000);
 CHECK(r.size()==1&&!r.front().kbps&&!r.front().fps&&!r.front().newDrops);
 a.bytes+=125000;a.frames+=30;a.dropped++;
 r=history.update({a},2000);
 CHECK(r[0].kbps==1000.0&&r[0].fps==30.0&&r[0].newDrops==1);
 CHECK(r[0].bitrateHistory.size()==1);
 a.bytes+=250000;a.frames+=60;
 r=history.update({a},4000);CHECK(r[0].kbps==1000.0&&r[0].fps==30.0);
 a.bytes=0;a.frames=0;a.dropped=0;
 r=history.update({a},5000);CHECK(!r[0].kbps&&!r[0].fps&&!r[0].newDrops&&r[0].bitrateHistory.isEmpty());
 CHECK(history.update({},6000).isEmpty());
 r=history.update({a},7000);CHECK(!r[0].fps);
 for(int i=0;i<100;++i){a.bytes+=1000;a.frames+=1;r=history.update({a},8000+i*1000);}
 CHECK(r[0].bitrateHistory.size()==60);
 std::cout<<"OUTPUT_HISTORY_PASS=1\n";
}
