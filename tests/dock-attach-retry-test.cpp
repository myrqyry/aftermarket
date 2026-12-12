#include "dock-attach-retry.h"
#include <QApplication>
#include <QTimer>
#include <QEventLoop>
#include <iostream>
#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
int main(int argc,char **argv){
 QApplication app(argc,argv);
 int called=0;
 bool exists=false;
 augment::DockAttachRetry retry([&]{++called;return exists;},4,10000);
 REQUIRE(!retry.start()&&retry.pending()&&retry.attempts()==1);
 REQUIRE(!retry.attemptNow()&&retry.pending()&&retry.attempts()==2);
 exists=true;
 REQUIRE(retry.attemptNow());
 REQUIRE(!retry.pending()&&retry.attempts()==3);
 REQUIRE(!retry.attemptNow()&&called==3);
 exists=false;
 REQUIRE(!retry.start()&&retry.pending());
 retry.cancel();REQUIRE(!retry.pending());
 REQUIRE(!retry.attemptNow());
 augment::DockAttachRetry exhausted([&]{++called;return false;},2,10000);
 REQUIRE(!exhausted.start()&&exhausted.pending());
 REQUIRE(!exhausted.attemptNow()&&!exhausted.pending());
 REQUIRE(exhausted.attempts()==2);
 // Cancellation may happen inside attach(), including a nested GUI event.
 // It must not rearm the timer or report a canceled attempt as success.
 augment::DockAttachRetry *self=nullptr;
 int nestedCalls=0;
 augment::DockAttachRetry canceled([&]{
     ++nestedCalls;self->cancel();return true;
 },4,5);
 self=&canceled;
 REQUIRE(!canceled.start()&&!canceled.pending()&&nestedCalls==1);
 QEventLoop loop;
 QTimer::singleShot(40,&loop,&QEventLoop::quit);loop.exec();
 REQUIRE(nestedCalls==1);
 augment::DockAttachRetry *recursive=nullptr;
 int reentered=0;
 bool innerRejected=false;
 augment::DockAttachRetry guarded([&]{
     ++reentered;
     if(reentered==1)innerRejected=!recursive->attemptNow();
     return true;
 },3,5);
 recursive=&guarded;
 REQUIRE(guarded.start()&&innerRejected&&reentered==1&&guarded.attempts()==1);
 augment::DockAttachRetry stateful([n=0]()mutable{return ++n==2;},3,10000);
 REQUIRE(!stateful.start()&&stateful.attemptNow());
 std::unique_ptr<augment::DockAttachRetry> destroyed;
 destroyed=std::make_unique<augment::DockAttachRetry>([&]{destroyed.reset();return false;},3,5);
 REQUIRE(!destroyed->start()&&!destroyed);


 std::cout<<"late dock retry lifecycle verified\n";
 return 0;
}
