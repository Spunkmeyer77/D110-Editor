#include "../Source/D110.h"
#include "../../UNIT-D110/Source/Engine.h"
#include "FakeD110.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace d110;
static int bad=0; static void ok(bool b,const std::string& s){printf("%s %s\n",b?"ok  ":"FAIL",s.c_str());if(!b)bad++;}
static Bytes rd(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
struct Rig{Unit u;FakeD110 d;double t=0;Rig(){u.out=[this](const uint8_t*b,int n){d.receive(b,n,t);};d.out=[this](const Bytes&b){u.received(b.data(),int(b.size()));};u.canSend=u.canReceive=true;}
 double run(double ms){double e=t+ms;while(t<e){d.tick(t);u.tick(t);t+=1;}return t;} double idle(double mx){double s=t;run(20);while(u.busy()&&t-s<mx)run(5);run(300);return t-s;}};
int main(int c,char**v){std::string dir=c>1?v[1]:"/home/claude/d110";
 {auto a=request(17,at(4,1,0x76),at(0,1,0x76));ok(a==Bytes{0xF0,0x41,0x10,0x16,0x11,4,1,0x76,0,1,0x76,0x0E,0xF7},"manual example 1: request part 2 tone");uint8_t z[2]={0x4B,0};ok(dataSet(17,at(0x40,1,4),z,2)==Bytes{0xF0,0x41,0x10,0x16,0x12,0x40,1,4,0x4B,0,0x70,0xF7},"manual example 3: write part 3 to I-B24");}
 // RANDOM is the one of UNIT D110
 {::Engine e;for(auto n:{"tone.bin","pcmA.bin","pcmB.bin","rev.bin","fac/D110ORIG.SYX"}){auto b=rd(dir+"/"+n);e.addRom(b.data(),b.size());}e.open();Unit u;int diff=0,ch=0;
  for(int s=0;s<128;s+=3){e.selectSound(s);auto t=e.toneData(0);u.setToneData(0,t.data());for(int m=0;m<8;m++)for(uint32_t k=0;k<60;k++){e.randomise(::Engine::RandomMode(m),k*977+uint32_t(s));u.randomise(Unit::RandomMode(m),k*977+uint32_t(s));ch++;if(e.toneData(0)!=u.toneData(0))diff++;}}
  printf("     %d random sounds compared\n",ch);ok(diff==0,"RANDOM is identical to UNIT D110");}
 Rig r;ok(r.u.state()==Unit::Waiting&&!r.u.isOpen(),"starts empty");r.u.getCurrent();double ms=r.idle(20000);ok(r.u.anyValid()&&r.u.isOpen()&&r.u.state()==Unit::Online&&r.u.takeMessage()=="Read from D-110","GET reads the working memory");printf("     GET takes %.1f s\n",ms/1000);
 ok(r.u.toneData(5)==r.d.tone(5)&&r.u.patchName()==r.d.patchName(),"same data on both sides");
 r.u.setRaw(1,23,77);double t0=r.t;while(r.d.tone(0)[14+58+23]!=77&&r.t<t0+500)r.run(1);printf("     knob arrives after %.0f ms\n",r.t-t0);ok(r.d.tone(0)[14+58+23]==77,"a knob reaches the D-110");
 for(int i=0;i<200;i++){r.u.setRaw(0,23,i%101);r.u.setRaw(2,41,(i*7)%101);r.run(4);}r.run(300);ok(r.u.toneData(0)==r.d.tone(0)&&!r.d.overflow,"fast knob moves end on the right value, no overflow");
 r.u.setPart(3);t0=r.t;r.u.randomise(Unit::RandomAll,99);while(r.d.tone(3)!=r.u.toneData(3)&&r.t<t0+2000)r.run(1);printf("     RANDOM arrives after %.0f ms\n",r.t-t0);ok(r.d.tone(3)==r.u.toneData(3),"RANDOM reaches part 4 only");ok(r.u.toneData(0)==r.d.tone(0),"part 1 untouched");
 r.u.selectTone(1,0,20);r.run(700);ok(r.d.temp(TIMBRE+16)==0&&r.d.temp(TIMBRE+17)==20&&r.u.tones[1].valid&&r.u.toneData(1)==r.d.tone(1),"choosing a preset tone reads it back");
 for(int i=0;i<12;i++){r.u.selectTone(1,1,i);r.run(35);}r.run(1500);ok(r.u.toneData(1)==r.d.tone(1)&&r.u.tones[1].valid,"stepping fast through tones");
 r.u.sys.set(4,20);r.u.sys.set(5,20);r.run(200);ok(r.d.temp(SYSTEM+5)!=20,"reserves over 32 are not sent");r.u.sys.set(4,2);for(int i=6;i<13;i++)r.u.sys.set(i,1);r.run(200);ok(r.d.temp(SYSTEM+5)==20&&r.d.reservePackage,"reserves go as a package of nine");
 r.u.rhythm.set(4*40+2,3);r.run(100);ok(r.d.temp(RHYTHM+162)==3,"rhythm key edit");
 r.u.getAll();ms=r.idle(120000);printf("     GET ALL takes %.0f s\n",ms/1000);auto l=r.u.library();ok(l.count(0)==64&&l.count(1)==128&&l.count(2)==64&&l.hasRhythm,"GET ALL reads everything");bool same=true;for(size_t k=0;k<64;k++)same&=std::equal(l.tone[k].begin(),l.tone[k].end(),&r.d.mem[MTONE+k*256])&&std::equal(l.patch[k].begin(),l.patch[k].end(),&r.d.mem[MPATCH+k*128]);ok(same,"library equals the D-110");
 // file round trip
 auto f=r.u.saveSysex();Unit u2;auto fi=u2.openSysex(f.data(),f.size());auto l2=u2.library();ok(fi.tones==64&&fi.timbres==128&&fi.patches==64&&fi.rhythm&&l2.tone==l.tone&&l2.patch==l.patch&&l2.timbre==l.timbre&&l2.rhythm==l.rhythm,"save and open .syx");
 {auto s=r.u.saveTone(3);Unit u3;u3.setLibrary(l);u3.setPart(2);auto i3=u3.openSysex(s.data(),s.size());ok(i3.singleTone&&u3.toneData(2)==r.u.toneData(3)&&u3.library().count(2)==64,"a single-tone file loads on the part, lists stay");}
 {auto s=rd(dir+"/fac/D110ORIG.SYX");Unit u3;auto i3=u3.openSysex(s.data(),s.size());printf("     your factory file: %d tones %d timbres %d patches rhythm %d\n",i3.tones,i3.timbres,i3.patches,i3.rhythm);ok(i3.patches==64,"factory file opens");ok(u3.loadPatch(16)&&u3.partTone(0)=="b25 AcouBass 1","patch 31 loads");}
 {Bytes j(5000);for(size_t i=0;i<j.size();i++)j[i]=uint8_t(i*31+(i>>3));auto s=f;s.resize(s.size()/2+37);Unit u3;u3.openSysex(j.data(),j.size());auto i3=u3.openSysex(s.data(),s.size());ok(i3.any(),"cut file: keeps the good part");auto k=f;k[2010]^=1;Unit u4;auto i4=u4.openSysex(k.data(),k.size());ok(i4.timbres+i4.patches+i4.tones==255,"damaged sound is left out");}
 // patch load, store
 r.u.loadPatch(9);r.run(4000);bool eq=true;for(int q=0;q<8;q++)eq&=r.u.tones[size_t(q)].valid&&r.u.toneData(q)==r.d.tone(q);ok(eq&&r.d.patchName()==r.u.patchAt(9),"loading a patch");
 r.u.setPart(0);r.u.randomise(Unit::RandomAll,5);auto mine=r.u.toneData(0);r.d.protect=true;r.u.store(Unit::Tone,0,63);r.idle(5000);ok(r.u.takeMessage()=="Memory Protect is on","protected memory is reported");ok(!std::equal(mine.begin(),mine.end(),&r.d.mem[MTONE+63*256]),"nothing was stored");
 r.d.protect=false;r.u.store(Unit::Tone,0,63);r.idle(5000);ok(r.u.takeMessage()=="Stored in i64"&&std::equal(mine.begin(),mine.end(),&r.d.mem[MTONE+63*256]),"tone stored");ok(r.d.temp(TIMBRE)==2&&r.d.temp(TIMBRE+1)==63&&r.d.tone(0)==mine,"part 1 now uses i64");
 r.u.setPatchName("My Patch");r.u.store(Unit::Patch,0,63);r.idle(5000);auto plib=r.u.library();auto pm=r.u.takeMessage();ok(pm=="Stored in I-88"&&r.d.mem[MPATCH+63*128]=='M'&&r.u.patchAt(63)=="My Patch"&&std::equal(plib.patch[63].begin(),plib.patch[63].end(),&r.d.mem[MPATCH+63*128]),"patch stored");
 r.u.store(Unit::Timbre,2,75);r.idle(5000);ok(r.u.takeMessage()=="Stored in I-B24","timbre stored");
 // send all
 r.u.setLibrary(l);r.u.sendAll();ms=r.idle(200000);auto mm=r.u.takeMessage();printf("     SEND ALL with check takes %.0f s\n",ms/1000);ok(mm=="All sent and checked"&&std::equal(l.tone[63].begin(),l.tone[63].end(),&r.d.mem[MTONE+63*256])&&!r.d.overflow,"SEND ALL");
 r.d.protect=true;l.tone[4][20]^=1;r.u.setLibrary(l);r.u.sendAll();r.idle(200000);mm=r.u.takeMessage();ok(mm.find("1 not stored")==0,"SEND ALL notices what was refused: "+mm);r.d.protect=false;
 // recall waits for a yes
 {Rig s;s.u.setToneData(0,mine.data());s.u.tones[0].valid=true;s.u.hold=true;s.run(1000);ok(s.d.count==0,"a recalled project sends nothing by itself");s.u.hold=false;s.run(500);ok(s.d.tone(0)==mine,"SEND sends it");}
 // problems
 {Rig s;s.d.off=true;s.u.getCurrent();s.idle(8000);ok(s.u.takeMessage()=="No answer from D-110"&&s.u.state()==Unit::NoReply&&!s.u.busy(),"D-110 off is reported");}
 {Rig s;s.u.unit=18;s.u.getCurrent();s.idle(8000);ok(s.u.state()==Unit::NoReply,"wrong unit number is reported");}
 {Rig s;s.d.dropEvery=7;s.u.getCurrent();s.idle(20000);bool a=true;for(auto&t:s.u.tones)a&=t.valid.load();ok(a,"lost answers are asked again");}
 {Rig s;s.u.canReceive=false;s.u.setPart(1);s.u.randomise(Unit::RandomAll,3);s.u.tones[1].valid=true;s.run(500);ok(s.d.tone(1)==s.u.toneData(1)&&s.u.state()==Unit::SendOnly,"one cable: RANDOM still works");}
 printf(bad?"FAIL %d\n":"ALL OK\n",bad);return bad;}
