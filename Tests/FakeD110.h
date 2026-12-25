#pragma once
#include "../Source/D110.h"
// A D-110 made from the owner's manual only: separate code from the editor, so that both must agree with the manual.
struct FakeD110 {
    std::map<uint32_t,uint8_t> dummy; std::vector<uint8_t> mem = std::vector<uint8_t>(1u<<21); std::function<void(const d110::Bytes&)> out; bool protect=false, off=false, overflow=false, reservePackage=false; int count=0, dropEvery=0, answers=0; double busy=0, last=0, buffered=0; std::deque<std::pair<double,d110::Bytes>> q;
    static uint32_t A(int a,int b,int c){return uint32_t(a*16384+b*128+c);}
    FakeD110(){ auto nm=[&](uint32_t a,std::string s){s.resize(10,' ');for(size_t i=0;i<10;i++)mem[a+i]=uint8_t(s[i]);};
        for(int t=0;t<64;t++){uint32_t a=A(8,t*2,0);for(int i=0;i<246;i++)mem[a+uint32_t(i)]=uint8_t((i*7+t*13)%11);nm(a,"Tone "+std::to_string(t+1));}
        for(int t=0;t<128;t++){uint32_t a=A(5,0,0)+uint32_t(t*8);uint8_t v[8]={uint8_t(t/64),uint8_t(t%64),24,50,12,0,0,0};std::copy_n(v,8,&mem[a]);}
        for(int t=0;t<64;t++){uint32_t a=A(6,t,0);for(int i=0;i<9;i++){mem[a+13+uint32_t(i)]=3;mem[a+22+uint32_t(i)]=uint8_t(i+1);}for(int p=0;p<8;p++){uint8_t v[12]={uint8_t((t+p)%4),uint8_t(t*3%64),24,50,12,0,0,0,uint8_t(90+p),7,0,127};std::copy_n(v,12,&mem[a+31+uint32_t(12*p)]);}mem[a+127]=80;mem[a+10]=2;mem[a+11]=3;mem[a+12]=4;nm(a,"Pat "+std::to_string(t+1));}
        for(int i=0;i<85;i++){uint8_t v[4]={uint8_t(64+i%60),90,7,0};std::copy_n(v,4,&mem[A(3,1,16)+uint32_t(i*4)]);} panel(0);}
    void panel(int p){uint32_t a=A(6,p,0),s=A(16,0,0);mem[s]=64;for(uint32_t i=0;i<3;i++)mem[s+1+i]=mem[a+10+i];for(uint32_t i=0;i<18;i++)mem[s+4+i]=mem[a+13+i];for(uint32_t i=0;i<10;i++)mem[s+23+i]=mem[a+i];for(uint32_t q2=0;q2<8;q2++){std::copy_n(&mem[a+31+12*q2],12,&mem[A(3,0,0)+16*q2]);load(int(q2));}mem[A(3,1,8)]=mem[a+127];}
    void load(int p){int g=mem[A(3,0,p*16)],n=mem[A(3,0,p*16+1)];uint32_t t=A(4,0,0)+uint32_t(p*246);if(g==2)std::copy_n(&mem[A(8,n*2,0)],246,&mem[t]);else for(int i=0;i<246;i++)mem[t+uint32_t(i)]=uint8_t(i<10?'A'+(g*64+n+i)%50:(i*3+g*64+n)%10);}
    std::array<uint8_t,246> tone(int p)const{std::array<uint8_t,246>t;std::copy_n(&mem[A(4,0,0)+uint32_t(p*246)],246,t.begin());return t;} int temp(uint32_t a)const{return mem[a];}
    std::string patchName()const{std::string s(reinterpret_cast<const char*>(&mem[A(16,0,23)]),10);while(!s.empty()&&s.back()==' ')s.pop_back();return s;}
    void answer(uint32_t a,int n,double t){while(n>0){int k=std::min(n,256);d110::Bytes b{0xF0,0x41,0x10,0x16,0x12,uint8_t(a/16384),uint8_t(a/128%128),uint8_t(a%128)};int s=b[5]+b[6]+b[7];for(int i=0;i<k;i++){b.push_back(mem[a+uint32_t(i)]);s+=b.back();}b.push_back(uint8_t((128-s%128)%128));b.push_back(0xF7);busy=std::max(busy,t+5)+double(b.size())*.32;if(!(dropEvery&&++answers%dropEvery==0))q.emplace_back(busy,b);a+=uint32_t(k);n-=k;}}
    void tick(double t){while(!q.empty()&&q.front().first<=t){out(q.front().second);q.pop_front();}}
    void receive(const uint8_t*b,int n,double t){count++;if(off)return;if(t+.01<last)overflow=true;last=std::max(last,t)+n*.32;buffered=std::max(0.,buffered-(t-0)*0);if(n<11||b[2]!=0x10||b[3]!=0x16)return;int s=0;for(int i=5;i<n-1;i++)s+=b[i];if(s%128){overflow=true;return;}
        uint32_t a=A(b[5],b[6],b[7]);const double end=t+n*.32;if(b[4]==0x11){answer(a,b[8]*16384+b[9]*128+b[10],end);return;}if(b[4]!=0x12)return;const uint8_t*d=b+8;int k=n-10;if(k>256)overflow=true;
        if(b[5]==0x40){int res=protect?2:0,part=b[7]/2,sl=d[0];if(!protect){if(b[6]==0)std::copy_n(&mem[A(4,0,0)+uint32_t(part*246)],246,&mem[A(8,sl*2,0)]);else if(b[6]==1)std::copy_n(&mem[A(3,0,part*16)],7,&mem[A(5,0,0)+uint32_t(sl*8)]);else{uint32_t p=A(6,sl,0),z=A(16,0,0);for(uint32_t i=0;i<10;i++)mem[p+i]=mem[z+23+i];for(uint32_t i=0;i<3;i++)mem[p+10+i]=mem[z+1+i];for(uint32_t i=0;i<18;i++)mem[p+13+i]=mem[z+4+i];for(uint32_t q2=0;q2<8;q2++)std::copy_n(&mem[A(3,0,0)+16*q2],12,&mem[p+31+12*q2]);mem[p+127]=mem[A(3,1,8)];}}
            uint32_t r=A(64,16,0);mem[r]=uint8_t(res);answer(r,1,end+40);return;}
        if(b[5]>=5&&b[5]<=9&&protect)return;if(a<=A(16,0,4)&&a+uint32_t(k)>A(16,0,12))reservePackage=true;else if(a>A(16,0,3)&&a<A(16,0,13))overflow=true;std::copy_n(d,k,&mem[a]);
        for(int p=0;p<8;p++)if(a==A(3,0,p*16))load(p);}
};
