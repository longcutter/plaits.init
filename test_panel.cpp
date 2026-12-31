#include "panel.h"
#include "trigger_outs.h"
#include <vector>
#include <initializer_list>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{ if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);exit(1);} }while(0)
struct Rig { Panel p; uint32_t t=5000; bool b=false,u=false; int saves=0;
 Rig(Settings s={}, bool up=false, bool btn=false){u=up;b=btn;p.Init(s,24,b,u);}
 void run(int ms){for(int i=0;i<ms*3;i++){p.Process(b,u,t+i/3); if(p.save_request){saves++;p.save_request=false;}} t+=ms;}
 void bounce(bool&x){for(int i=0;i<5;i++){x=!x;run(1);} run(20);} // ends flipped
 void tap(){bounce(b);run(100);bounce(b);run(50);}
 void flip(){bounce(u);run(50);}
 void gesture(int hold,int flips){bounce(b);run(hold);while(flips--)flip();run(100);bounce(b);run(50);}
};
int main(){
 {Rig r; CHECK(r.p.engine==0&&!r.p.trig); r.tap(); CHECK(r.p.engine==1); for(int i=0;i<23;i++)r.tap(); CHECK(r.p.engine==0);
  r.flip(); CHECK(r.p.trig&&r.p.engine==0); r.flip(); CHECK(!r.p.trig);}
 {Rig r; for(int i=0;i<6;i++)r.tap();            // chords, drone
  r.gesture(200,1); CHECK(r.p.engine==6&&!r.p.trig); r.run(4000); // empty preset UP: no change
  r.saves=0; r.gesture(4200,2); CHECK(r.saves==1&&r.p.settings.preset[0].valid&&r.p.settings.preset[0].engine==6&&!r.p.settings.preset[0].trig); // already up: down and back up
  CHECK(!r.p.Led(r.t,true)); CHECK(r.p.Led(r.t+500,false)); CHECK(!r.p.Led(r.t+3000,false)); CHECK(r.p.Led(r.t+3000,true)); CHECK(!r.p.trig);
  for(int i=0;i<5;i++)r.tap(); r.flip(); CHECK(r.p.trig); // string, trig; toggle now down
  r.gesture(4200,2); CHECK(r.p.settings.preset[1].engine==11&&r.p.settings.preset[1].trig);
  r.gesture(200,1); CHECK(r.p.engine==6&&!r.p.trig);
  r.gesture(200,1); CHECK(r.p.engine==11&&r.p.trig);
  r.run(4000); r.gesture(200,1); r.run(4000);
  Rig q(r.p.settings); CHECK(q.p.engine==6); q.gesture(100,2); CHECK(q.p.engine==11&&q.p.trig);} // survives power-off
 {Rig r; r.gesture(1500,0); CHECK(r.p.engine==0); r.gesture(4500,0); CHECK(r.p.engine==0&&!r.p.settings.preset[0].valid&&!r.p.settings.preset[1].valid);}
 {Rig r; r.bounce(r.b); r.run(300); r.flip(); r.run(6000); r.bounce(r.b); CHECK(!r.p.settings.preset[0].valid);} // early flip never saves
 {Rig r({},false,true); r.run(5000); r.bounce(r.b); CHECK(r.p.engine==0); r.tap(); CHECK(r.p.engine==1);} // held at power-on
 {Rig r; for(int i=0;i<10;i++)r.tap(); r.run(4000); CHECK(r.saves==1&&r.p.settings.last_engine==10);}
 {Rig r; for(int i=0;i<50;i++){r.p.NextEngine();r.run(5000);} CHECK(r.saves==0);} // gate advance never writes flash
 {Settings g; for(unsigned i=0;i<sizeof g;i++)((uint8_t*)&g)[i]=0xff; Rig r(g); CHECK(r.p.engine==0&&!r.p.settings.preset[0].valid); g.magic=kMagic; Rig q(g); CHECK(q.p.engine==0&&!q.p.settings.preset[1].valid);}
 {Rig r; r.t=0xfffff000u; r.gesture(4200,1); CHECK(r.p.settings.preset[0].valid);} // clock wrap
 // Trigger outs: rising-edge times (in blocks) for given input trigger times
 auto run=[](std::vector<int> in,int len,int width,int total,int which){TriggerOuts o;std::vector<int> e;bool last=false;
  for(int i=0;i<total;i++){bool g=false;for(int t:in)g|=(i>=t&&i<t+len);o.Process(g);CHECK(o.copy==g);bool v=which==2?o.x2:o.x3;if(v&&!last)e.push_back(i);last=v;}(void)width;return e;};
 using V=std::vector<int>;
 CHECK((run({100,3100,6100},60,0,9100,2)==V{100,3100,4600,6100,7600}));
 CHECK((run({100,3100,6100},60,0,9100,3)==V{100,3100,4100,5100,6100,7100,8100}));
 CHECK((run({100,3100,4000,7000},60,0,12000,2)==V{100,3100,4000,4450,7000,8500}));   // uneven: early trigger drops leftovers
 CHECK((run({100,40000,43000},60,0,46000,2)==V{100,40000,43000,44500}));             // long gap: spacing forgotten
 {V in;for(int i=0;i<200;i++)in.push_back(100+i*50);auto e=run(in,10,0,100+200*50,3);CHECK(e.size()==1+199*3);} // 60 Hz
 {V in;for(int i=0;i<50;i++)in.push_back(100+i*100);CHECK(run(in,95,0,5100,2).size()==1+49*2);}                // long gates
 {V in;for(int i=0;i<100;i++)in.push_back(10+i*2);run(in,1,0,400,3);}                                           // absurdly fast: must not break
 {TriggerOuts o;int lit=0;for(int i=0;i<1000;i++){o.Process(i==10);lit+=o.led;}CHECK(lit==180);}
 puts("all passed");}
