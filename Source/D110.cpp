#include "D110.h"
#include "Names.h"
#include <algorithm>
#include <random>
namespace d110 {

static std::string trim(std::string s) { while (!s.empty() && (s.back()==' ' || s.back()==0)) s.pop_back(); return s; }
static std::string two(int n) { return (n<10 ? "0" : "") + std::to_string(n); }
template <class T> static std::string nameOf(const T& d) { std::string n; for (size_t i=0;i<10;i++) n += char(d[i] < 32 ? 32 : d[i]); return trim(n); }

// ---------------------------------------------------------------- messages
static Bytes message(int unit, int cmd, uint32_t a, const uint8_t* d, int n)
{
    Bytes m {0xF0,0x41,uint8_t((unit-1)&127),0x16,uint8_t(cmd),uint8_t(a>>14&127),uint8_t(a>>7&127),uint8_t(a&127)}; int s = m[5]+m[6]+m[7];
    for (int i=0;i<n;i++) { m.push_back(d[i]&127); s += d[i]&127; } m.push_back(uint8_t((128-(s&127))&127)); m.push_back(0xF7); return m;
}
Bytes dataSet(int unit, uint32_t a, const uint8_t* d, int n) { return message(unit,0x12,a,d,n); }
Bytes request(int unit, uint32_t a, int n) { const uint8_t z[3] = {uint8_t(n>>14&127),uint8_t(n>>7&127),uint8_t(n&127)}; return message(unit,0x11,a,z,3); }
Parsed parse(const uint8_t* m, int n)
{
    Parsed p; if (n < 11 || m[0]!=0xF0 || m[1]!=0x41 || m[3]!=0x16 || (m[4]!=0x12 && m[4]!=0x42) || m[n-1]!=0xF7) return p;
    int s = 0; for (int i=5;i<n-1;i++) { if (m[i]&128) return p; s += m[i]; } if (s&127) return p;
    p.ok = true; p.unit = m[2]+1; p.addr = at(m[5],m[6],m[7]); p.data.assign(m+8,m+n-2); return p;
}
int Library::count(int k) const { return k==0 ? int(std::count(hasTone.begin(),hasTone.end(),true)) : k==1 ? int(std::count(hasTimbre.begin(),hasTimbre.end(),true)) : int(std::count(hasPatch.begin(),hasPatch.end(),true)); }

Unit::Unit()
{
    sys.addr = SYSTEM; sys.len = kSys; rhythm.addr = RHYTHM; rhythm.len = kRhythmLen;
    for (int q=0;q<9;q++) { timbres[size_t(q)].addr = TIMBRE + uint32_t(q*16); timbres[size_t(q)].len = 12; } for (int q=0;q<8;q++) { tones[size_t(q)].addr = TONE + uint32_t(q*kTone); tones[size_t(q)].len = kTone; }
}

// ---------------------------------------------------------------- tone, copied from UNIT D110
static const uint8_t kPcmPair[13] = {0,0,2,2,1,3,3,0,3,0,2,1,3}, kMix[13] = {0,1,0,1,1,0,1,3,3,2,2,2,2};
bool Unit::layerOn(int l) const { return (cur()[12].load()>>l)&1; }
void Unit::setLayerOn(int l, bool on) { uint8_t m = cur()[12].load(); cur()[12] = uint8_t(on ? m | (1<<l) : m & ~(1<<l)); }
int Unit::layerWave(int l) const
{
    const int s = std::min<int>(cur()[size_t(l<2 ? 10 : 11)].load(),12); const bool pcm = (kPcmPair[s] >> (l&1 ? 0 : 1)) & 1; const size_t b = size_t(partialBase(l));
    const int wf = cur()[b+4].load(); return pcm ? cur()[b+5].load() + (wf>1 ? 128 : 0) : (wf&1 ? SAW : SQUARE);
}
void Unit::setLayerWave(int l, int w)
{
    const size_t sb = size_t(l<2 ? 10 : 11), b = size_t(partialBase(l)); const int s = std::min<int>(cur()[sb].load(),12), bit = l&1 ? 1 : 2;
    int want = kPcmPair[s]; want = w>=0 ? want|bit : want&~bit;
    if (want != kPcmPair[s]) { int pick=-1; for (int i=0;i<13;i++) if (kPcmPair[i]==want && kMix[i]==kMix[s]) { pick=i; break; }
        if (pick<0) for (int i=0;i<13;i++) if (kPcmPair[i]==want && kMix[i]==0) { pick=i; break; }
        if (pick<0) for (int i=0;i<13;i++) if (kPcmPair[i]==want) { pick=i; break; }
        cur()[sb] = uint8_t(pick); }
    if (w>=0) { cur()[b+5] = uint8_t(w&127); cur()[b+4] = uint8_t(w>127 ? 2 : 0); } else cur()[b+4] = uint8_t(w==SAW ? 1 : 0);
    setLayerOn(l,true);
}
// TVF starts at +23, TVA at +41. Sampled layers have no filter, as in the original.
int Unit::maxOf(int i)
{
    static const uint8_t c[14] = {127,127,127,127,127,127,127,127,127,127,12,12,15,1};
    static const uint8_t q[58] = {96,100,16,1,3,127,100,14, 10,3,4,100,100,100,100,100,100,100,100,100, 100,100,100, 100,30,14,127,14,100,100,4,4,100,100,100,100,100,100,100,100,100, 100,100,127,12,127,12,4,4,100,100,100,100,100,100,100,100,100};
    return i < 14 ? c[i] : q[(i-14)%58];
}
int  Unit::structure(int pair) const { return std::min<int>(cur()[size_t(10+pair)].load(),12); }
void Unit::setStructure(int pair, int s) { cur()[size_t(10+pair)] = uint8_t((s+13)%13); }
bool Unit::structureSampled(int s, int which) { return (kPcmPair[s] >> (which ? 0 : 1)) & 1; }
int  Unit::structureMix(int s) { return kMix[s]; }
void Unit::setToneName(const std::string& n) { for (size_t i=0;i<10;i++) cur()[i] = uint8_t(i<n.size() && n[i]>=32 && n[i]<127 ? n[i] : ' '); }

void Unit::randomise(RandomMode m, uint32_t seed)
{
    std::mt19937 g(seed); auto rnd = [&](int a, int b) { return std::uniform_int_distribution<int>(a,b)(g); }; auto chance = [&](int pc) { return rnd(1,100) <= pc; };
    auto put = [&](int l, int o, int v) { const int i = partialBase(l)+o; cur()[size_t(i)] = uint8_t(std::clamp(v,0,maxOf(i))); }; auto at = [&](int l, int o) { return int(cur()[size_t(partialBase(l)+o)].load()); };
    auto wave = [&](int l) { if (layerSampled(l)) { const int r = rnd(1,100); const int w = r<=45 ? rnd(30,72) : r<=75 ? rnd(73,109) : r<=85 ? rnd(0,29) : r<=93 ? rnd(110,127) : rnd(158,255); put(l,5,w&127); put(l,4,w>127 ? 2 : 0); } else { put(l,4,rnd(0,1)); put(l,6,rnd(0,85)); put(l,7,rnd(5,9)); } };
    auto pitchEnv = [&](int l) { const bool on = chance(18); put(l,8,on ? rnd(1,4) : 0); put(l,9,rnd(0,2)); put(l,10,rnd(0,2)); for (int o=11;o<15;o++) put(l,o,rnd(0,60)); for (int o=15;o<20;o++) put(l,o,on ? rnd(25,75) : 50); put(l,18,50); };
    auto filter = [&](int l) { put(l,23,rnd(35,85)); put(l,24,chance(60) ? rnd(0,12) : rnd(12,27)); put(l,25,rnd(5,11)); put(l,26,rnd(0,127)); put(l,27,7); put(l,28,rnd(0,75)); put(l,29,rnd(20,70)); put(l,30,rnd(0,2)); put(l,31,rnd(0,2)); for (int o=32;o<37;o++) put(l,o,rnd(0,75)); put(l,32,chance(70) ? rnd(0,20) : rnd(30,75)); put(l,37,rnd(70,100)); put(l,38,rnd(50,100)); put(l,39,rnd(20,90)); put(l,40,rnd(0,80)); };
    auto volume = [&](int l, int kind) { put(l,42,rnd(60,85)); put(l,43,rnd(0,127)); put(l,44,12); put(l,45,rnd(0,127)); put(l,46,12); put(l,47,rnd(0,2)); put(l,48,rnd(0,2));
        put(l,49,kind==2 ? rnd(35,70) : rnd(0,8)); for (int o=50;o<53;o++) put(l,o,kind==0 ? rnd(35,65) : rnd(40,90)); put(l,53,kind==2 ? rnd(55,80) : rnd(15,55)); put(l,54,100); put(l,55,rnd(75,100)); put(l,56,kind==0 ? rnd(30,70) : rnd(65,100)); put(l,57,kind==0 ? (chance(70) ? 0 : rnd(5,40)) : rnd(60,100)); };
    auto partial = [&](int l, int kind) { static const int oct[8] = {36,36,36,36,24,48,43,48}; put(l,0,oct[rnd(0,7)]); put(l,1,rnd(43,57)); put(l,2,11); put(l,3,1); wave(l); pitchEnv(l); put(l,20,rnd(50,75)); put(l,21,chance(55) ? 0 : rnd(3,18)); put(l,22,rnd(10,45)); filter(l); put(l,41,rnd(76,100)); volume(l,kind); };
    const int kind = rnd(0,2);                                   // plucked, sustained or slow
    switch (m) {
        case RandomAll: { static const int pick[16] = {0,0,1,2,2,3,4,5,5,6,7,8,2,5,9,10}; cur()[10] = uint8_t(pick[rnd(0,13)]); cur()[11] = uint8_t(pick[rnd(0,15)]); static const int on[8] = {15,15,15,7,3,3,11,15}; cur()[12] = uint8_t(on[rnd(0,7)]); cur()[13] = 0;
            for (int l=0;l<4;l++) partial(l, chance(75) ? kind : rnd(0,2)); put(0,0,36); put(0,41,rnd(88,100)); if (!layerSampled(0)) { put(0,23,rnd(52,85)); } else { static const int solid[14] = {32,33,36,38,39,45,47,57,58,59,64,65,73,91}; const int w = chance(50) ? solid[rnd(0,13)] : rnd(73,99); put(0,5,w); put(0,4,0); } setToneName("Random " + std::to_string(rnd(100,999))); break; }
        case RandomWaves: for (int l=0;l<4;l++) wave(l); break;
        case RandomEnvelopes: for (int l=0;l<4;l++) { pitchEnv(l); const int c=at(l,23), r=at(l,24); filter(l); put(l,23,c); put(l,24,r); volume(l,kind); } break;
        case RandomSmall: for (int l=0;l<4;l++) for (int o=0;o<kPartial;o++) { if (o==0 || o==2 || o==3 || o==4 || o==5 || o==10 || o==41 || (o>=43 && o<=48)) continue; if (o>=8 && o<20 && at(l,8)==0) continue; const int mx = maxOf(partialBase(l)+o), d = std::max(1, mx*(o==1 ? 4 : 10)/100); if (at(l,o)>0 || o>=20) put(l,o,at(l,o)+rnd(-d,d)); } break;
        default: partial(int(m) - RandomPartialA, kind); break;
    }
}
std::string Unit::waveName(int w) const { return w==SAW ? "Sawtooth" : w==SQUARE ? "Square" : w>=0 && w<256 ? kWave[w] : ""; }
std::array<uint8_t,kTone> Unit::toneData(int q) const { std::array<uint8_t,kTone> t; for (int i=0;i<kTone;i++) t[size_t(i)] = uint8_t(tones[size_t(q)].get(i)); return t; }
void Unit::setToneData(int q, const uint8_t* d) { for (int i=0;i<kTone;i++) tones[size_t(q)].set(i, std::min<int>(d[i]&127,maxOf(i))); }
std::string Unit::toneName(int q) const { return tones[size_t(q)].valid ? nameOf(toneData(q)) : std::string(); }
void Unit::rebase(int q) { base[size_t(q)] = toneData(q); }
bool Unit::toneEdited(int q) const { return tones[size_t(q)].valid && toneData(q) != base[size_t(q)]; }

// ---------------------------------------------------------------- parts and patches
std::string Unit::toneAt(int g, int n) const { n &= 63; if (g==0 || g==1) return kPreset[g*64+n]; if (g==3) return kRhythm[n]; return libTone(n); }
std::string Unit::libTone(int n) const { std::lock_guard<std::mutex> g(m); return lib.hasTone[size_t(n)] ? nameOf(lib.tone[size_t(n)]) : ""; }
std::string Unit::patchAt(int n) const { std::lock_guard<std::mutex> g(m); return lib.hasPatch[size_t(n)] ? nameOf(lib.patch[size_t(n)]) : ""; }
std::string Unit::timbreAt(int n) const { int a, b; { std::lock_guard<std::mutex> g(m); if (!lib.hasTimbre[size_t(n)]) return ""; a = lib.timbre[size_t(n)][0]&3; b = lib.timbre[size_t(n)][1]; } auto s = toneAt(a,b); return s.empty() ? "Tone i" + two(b+1) : s; }
std::string Unit::partTone(int q) const
{
    auto& t = timbres[size_t(q)]; auto own = toneName(q); if (!t.valid) return own; const int g = t.get(0)&3, n = t.get(1)&63; if (own.empty()) own = toneAt(g,n);
    return std::string(1,"abir"[g]) + two(n+1) + " " + own;
}
std::string Unit::patchName() const { std::string s; if (sys.valid) for (int i=0;i<10;i++) s += char(sys.get(23+i)); return trim(s); }
void Unit::setPatchName(const std::string& n) { for (size_t i=0;i<10;i++) sys.set(int(23+i), i<n.size() && n[i]>=32 && n[i]<127 ? n[i] : ' '); }
bool Unit::anyValid() const { if (sys.valid || rhythm.valid) return true; for (auto& t : timbres) if (t.valid) return true; for (auto& t : tones) if (t.valid) return true; return false; }
void Unit::selectTone(int q, int g, int n)
{
    auto& to = tones[size_t(q)]; auto& ti = timbres[size_t(q)]; bool known = false; to.valid = false;
    if (g==2) { std::lock_guard<std::mutex> l(m); if (lib.hasTone[size_t(n)]) { setToneData(q, lib.tone[size_t(n)].data()); known = true; } }
    if (known) { rebase(q); to.synced = false; to.valid = true; } ti.set(0,g); ti.set(1,n);
}
bool Unit::loadTone(int n) { const int q = part(); { std::lock_guard<std::mutex> l(m); if (!lib.hasTone[size_t(n)]) return false; setToneData(q, lib.tone[size_t(n)].data()); } rebase(q); tones[size_t(q)].synced = false; tones[size_t(q)].valid = true; return true; }
bool Unit::loadTimbre(int n)
{
    std::array<uint8_t,8> t; { std::lock_guard<std::mutex> l(m); if (!lib.hasTimbre[size_t(n)]) return false; t = lib.timbre[size_t(n)]; }
    const int q = part(); auto& ti = timbres[size_t(q)]; if (!ti.valid) { ti.set(8,100); ti.set(9,7); ti.set(10,0); ti.set(11,127); } for (int i=2;i<7;i++) ti.set(i,t[size_t(i)]); selectTone(q,t[0]&3,t[1]&63); ti.synced = false; ti.valid = true; return true;
}
bool Unit::loadPatch(int n)
{
    std::array<uint8_t,128> p; { std::lock_guard<std::mutex> l(m); if (!lib.hasPatch[size_t(n)]) return false; p = lib.patch[size_t(n)]; }
    if (!sys.valid) { sys.set(0,64); sys.set(22,0); } for (int i=0;i<3;i++) sys.set(1+i,p[size_t(10+i)]); for (int i=0;i<18;i++) sys.set(4+i,p[size_t(13+i)]); for (int i=0;i<10;i++) sys.set(23+i,p[size_t(i)]);
    for (int q=0;q<8;q++) { auto& ti = timbres[size_t(q)]; const uint8_t* z = p.data()+31+12*q; for (int i=2;i<12;i++) ti.set(i,z[i]); selectTone(q,z[0]&3,z[1]&63); ti.synced = false; ti.valid = true; }
    auto& r = timbres[8]; r.set(8,p[127]); r.valid = true; if (!sys.valid) { sys.synced = false; sys.valid = true; } return true;
}

// ---------------------------------------------------------------- files
Unit::FileInfo Unit::openSysex(const uint8_t* d, size_t n)
{
    struct Raw { std::vector<uint8_t> v, has; explicit Raw(size_t k) : v(k), has(k) {} bool all(size_t a, size_t k) const { for (size_t i=0;i<k;i++) if (!has[a+i]) return false; return true; } } to(64*256), ti(1024), pa(8192), rh(kRhythmLen); std::vector<std::array<uint8_t,kTone>> singles;
    auto put = [](Raw& r, uint32_t base, uint32_t a, const Bytes& b) { for (size_t i=0;i<b.size();i++) { const uint32_t x = a+uint32_t(i); if (x>=base && x-base<r.v.size()) { r.v[x-base] = b[i]; r.has[x-base] = 1; } } };
    for (size_t i=0;i<n;) { if (d[i]!=0xF0) { i++; continue; } size_t j = i+1; while (j<n && !(d[j]&128)) j++; if (j<n && d[j]==0xF7) { auto p = parse(d+i,int(j-i+1)); if (p.ok) {
            put(to,MTONE,p.addr,p.data); put(ti,MTIMBRE,p.addr,p.data); put(pa,MPATCH,p.addr,p.data); put(rh,RHYTHM,p.addr,p.data);
            const bool temp = p.addr==at(2,0,0) || (p.addr>=TONE && p.addr<TONE+8*kTone && (p.addr-TONE)%kTone==0); if (temp && p.data.size()>=size_t(kTone)) { std::array<uint8_t,kTone> t; std::copy_n(p.data.begin(),kTone,t.begin()); singles.push_back(t); } } j++; } i = j; }
    Library l; l.fromFile = true; FileInfo f;
    for (size_t k=0;k<64;k++) { if (to.all(k*256,kTone)) { std::copy_n(to.v.begin()+long(k*256),kTone,l.tone[k].begin()); l.hasTone[k] = true; f.tones++; } if (pa.all(k*128,128)) { std::copy_n(pa.v.begin()+long(k*128),128,l.patch[k].begin()); l.hasPatch[k] = true; f.patches++; } }
    for (size_t k=0;k<128;k++) if (ti.all(k*8,8)) { std::copy_n(ti.v.begin()+long(k*8),8,l.timbre[k].begin()); l.hasTimbre[k] = true; f.timbres++; }
    if (rh.all(0,kRhythmLen)) { std::copy_n(rh.v.begin(),kRhythmLen,l.rhythm.begin()); l.hasRhythm = f.rhythm = true; }
    if (!f.timbres && !f.patches && !f.rhythm && f.tones+int(singles.size())==1) {          // one sound: play it on the current part, keep the lists
        if (singles.empty()) for (size_t k=0;k<64;k++) if (l.hasTone[k]) singles.push_back(l.tone[k]);
        const int q = part(); setToneData(q,singles[0].data()); rebase(q); tones[size_t(q)].synced = false; tones[size_t(q)].valid = true; f.tones = 1; f.singleTone = true; return f; }
    for (auto& t : singles) for (size_t k=0;k<64;k++) if (!l.hasTone[k]) { l.tone[k] = t; l.hasTone[k] = true; f.tones++; break; }
    if (f.any()) setLibrary(l); return f;
}
Bytes Unit::saveSysex() const
{
    const Library l = library(); Bytes o; const int u = unit; auto add = [&](uint32_t a, const uint8_t* d, int n) { auto x = dataSet(u,a,d,n); o.insert(o.end(),x.begin(),x.end()); };
    for (size_t k=0;k<128;k++) if (l.hasTimbre[k]) add(MTIMBRE+uint32_t(k*8),l.timbre[k].data(),8); for (size_t k=0;k<64;k++) if (l.hasPatch[k]) add(MPATCH+uint32_t(k*128),l.patch[k].data(),128); for (size_t k=0;k<64;k++) if (l.hasTone[k]) add(MTONE+uint32_t(k*256),l.tone[k].data(),kTone);
    if (l.hasRhythm) { add(RHYTHM,l.rhythm.data(),256); add(RHYTHM+256,l.rhythm.data()+256,kRhythmLen-256); } return o;
}
Bytes Unit::saveTone(int q) const { auto t = toneData(q); return dataSet(unit,TONE,t.data(),kTone); }

// ---------------------------------------------------------------- conversation
void Unit::received(const uint8_t* d, int n) { std::lock_guard<std::mutex> g(m); if (in.size() < 500) in.emplace_back(d,d+n); }
std::string Unit::takeMessage() { std::lock_guard<std::mutex> g(m); auto s = msg; msg.clear(); return s; }
Unit::State Unit::state() const { std::lock_guard<std::mutex> g(m); return !canSend ? NoPorts : !canReceive ? SendOnly : !replies && !silent ? Waiting : lastOk ? Online : NoReply; }
void Unit::connected() { std::lock_guard<std::mutex> g(m); jobs.clear(); in.clear(); total = 0; waiting = false; replies = silent = 0; lastOk = false; tuneKnown = false; readTone.fill(0); sys.synced = false; rhythm.synced = false; for (auto& t : timbres) t.synced = false; for (auto& t : tones) t.synced = false; }
void Unit::cancel() { std::lock_guard<std::mutex> g(m); jobs.clear(); in.clear(); readTone.fill(0); total = 0; waiting = false; }
Block* Unit::find(uint32_t a, int& off)
{
    auto in1 = [&](Block& b) { if (a>=b.addr && a<b.addr+uint32_t(b.len)) { off = int(a-b.addr); return true; } return false; };
    if (in1(sys)) return &sys; if (in1(rhythm)) return &rhythm; for (auto& b : timbres) if (in1(b)) return &b; for (auto& b : tones) if (in1(b)) return &b; return nullptr;
}
void Unit::apply(uint32_t a, const Bytes& d)
{
    for (size_t i=0;i<d.size();) { const uint32_t x = a+uint32_t(i); int off; if (auto* b = find(x,off)) { const int k = std::min(int(d.size()-i),b->len-off); if (hold) { i += size_t(k); continue; } const bool whole = off==0 && k==b->len;
            if (whole || (b->valid && b->synced)) { for (int j=0;j<k;j++) { const uint8_t v = d[i+size_t(j)]; const size_t s = size_t(off+j); if (!b->valid || !b->synced || b->live[s].load()==b->shadow[s]) b->live[s] = v; b->shadow[s] = v; } if (whole) { for (size_t q=0;q<8;q++) if (b==&tones[q]) { readTone[q] = 0; rebase(int(q)); } b->synced = true; b->valid = true; if (b==&sys) tuneKnown = true; } } i += size_t(k); continue; }
        i++; }
    auto whole = [&](uint32_t base, size_t count, size_t stride, size_t len, auto&& store) { for (size_t k=0;k<count;k++) { const uint32_t s = base+uint32_t(k*stride); if (s>=a && s+len<=a+d.size()) store(k,d.data()+(s-a)); } };
    bool mem = false;
    if (a>=MTONE && a<MTONE+64*256) { mem = true; whole(MTONE,64,256,kTone,[&](size_t k, const uint8_t* p) { std::copy_n(p,kTone,lib.tone[k].begin()); lib.hasTone[k] = true; }); }
    if (a>=MTIMBRE && a<MTIMBRE+1024) { mem = true; whole(MTIMBRE,128,8,8,[&](size_t k, const uint8_t* p) { std::copy_n(p,8,lib.timbre[k].begin()); lib.hasTimbre[k] = true; }); }
    if (a>=MPATCH && a<MPATCH+8192) { mem = true; whole(MPATCH,64,128,128,[&](size_t k, const uint8_t* p) { std::copy_n(p,128,lib.patch[k].begin()); lib.hasPatch[k] = true; }); }
    (void) mem; if (a==RHYTHM && d.size()==kRhythmLen) { std::copy_n(d.begin(),kRhythmLen,lib.rhythm.begin()); lib.hasRhythm = true; }
}
void Unit::transmit(const Bytes& b, double ms) { if (out) out(b.data(),int(b.size())); next = ms + double(b.size())*.32 + (b.size()>60 ? 25. : 4.); }
bool Unit::syncBlock(Block& b, double ms)
{
    if (!b.valid) return false; uint8_t d[256]; const bool isSys = &b==&sys; const bool tooMany = isSys && reserved()>32; int from = -1, to = -1;
    if (!b.synced) { for (int i=0;i<b.len;i++) b.shadow[size_t(i)] = uint8_t(255); b.synced = true; }
    auto dirty = [&](int i) { return b.shadow[size_t(i)] != b.live[size_t(i)].load() && !(tooMany && i>=4 && i<13) && !(isSys && i==0 && !tuneKnown && b.live[0].load()==64); };
    for (int i=0;i<b.len;i++) if (dirty(i)) { if (from<0) from = i; else if (i-to>10 || i-from>=246) break; to = i; }
    if (from<0) return false; if (tooMany && from<4 && to>12) to = 3;
    if (isSys && !tooMany && from<13 && to>3) { from = std::min(from,4); to = std::max(to,12); }                 // the nine reserves travel together
    const bool timbre = &b>=&timbres[0] && &b<=&timbres[7]; if (timbre && from<2) { from = 0; to = std::max(to,1); }
    if (tooMany && from>3 && from<13) return false;
    for (int i=from;i<=to;i++) d[i-from] = b.shadow[size_t(i)] = uint8_t(b.live[size_t(i)].load() & 127); transmit(dataSet(unit,b.addr+uint32_t(from),d,to-from+1),ms);
    if (timbre && from==0) { const size_t q = size_t(&b-&timbres[0]); next += 60; if (tones[q].valid) tones[q].synced = false; else readTone[q] = ms+90; }          // a new tone number makes the D-110 load that tone
    return true;
}
bool Unit::sync(double ms) { if (syncBlock(sys,ms)) return true; for (auto& t : timbres) if (syncBlock(t,ms)) return true; if (syncBlock(tones[size_t(part())],ms)) return true; for (auto& t : tones) if (syncBlock(t,ms)) return true; return syncBlock(rhythm,ms); }
void Unit::done() { jobs.pop_front(); waiting = false; if (jobs.empty()) total = 0; }
void Unit::finishRead(bool ok)
{
    Job j = jobs.front(); lastOk = ok; if (ok) { replies++; done(); if (j.check) { if (answer != j.data) failed++; } else apply(j.addr,answer); return; }
    silent++; if (++jobs.front().tries < 3 && replies) { waiting = false; return; }
    if (!replies || jobs.front().tries >= 3) { jobs.clear(); total = 0; waiting = false; say("No answer from D-110"); }
}
void Unit::tick(double ms)
{
    std::lock_guard<std::mutex> g(m);
    while (!in.empty()) { auto p = parse(in.front().data(),int(in.front().size())); in.pop_front(); if (!p.ok || p.unit != unit) continue; if (p.addr==RESULT) { if (!p.data.empty()) result = p.data[0]; continue; }
        if (waiting && !jobs.empty() && jobs.front().kind==Job::Read) { auto& j = jobs.front(); if (p.addr>=j.addr && p.addr<j.addr+uint32_t(j.len)) { for (size_t i=0;i<p.data.size() && p.addr-j.addr+i<size_t(j.len);i++) { answer[p.addr-j.addr+i] = p.data[i]; got[p.addr-j.addr+i] = true; } deadline = std::max(deadline,ms+400); if (std::all_of(got.begin(),got.end(),[](bool b){ return b; })) finishRead(true); continue; } }
        apply(p.addr,p.data); }
    if (!canSend) return;
    if (waiting) { auto& j = jobs.front();
        if (j.kind==Job::Read) { if (ms>=deadline) finishRead(false); else return; }
        else if (result>=0 || ms>=deadline) {
            static const char* to[3] = {"i","I-","I-"}; std::string slot = j.what==Tone ? two(j.slot+1) : (j.what==Timbre ? (j.slot<64 ? "A" : "B") : "") + std::to_string((j.slot&63)/8+1) + std::to_string(j.slot%8+1); slot = to[j.what] + slot;
            const bool ok = result==0 || (result<0 && !canReceive);
            if (ok) { auto& ti = timbres[size_t(j.part)]; const size_t s = size_t(j.slot);
                if (j.what==Tone) { lib.tone[s] = toneData(j.part); lib.hasTone[s] = true; rebase(j.part); if (ti.valid) { ti.set(0,2); ti.set(1,j.slot); } }
                else if (j.what==Timbre) { for (int i=0;i<7;i++) lib.timbre[s][size_t(i)] = uint8_t(ti.get(i)); lib.hasTimbre[s] = true; }
                else { auto& p = lib.patch[s]; for (int i=0;i<10;i++) p[size_t(i)] = uint8_t(sys.get(23+i)); for (int i=0;i<3;i++) p[size_t(10+i)] = uint8_t(sys.get(1+i)); for (int i=0;i<18;i++) p[size_t(13+i)] = uint8_t(sys.get(4+i)); for (int q=0;q<8;q++) for (int i=0;i<12;i++) p[size_t(31+12*q+i)] = uint8_t(timbres[size_t(q)].get(i)); p[127] = uint8_t(timbres[8].get(8)); lib.hasPatch[s] = true; } }
            say(result==0 ? "Stored in " + slot : result==1 ? "Card not ready" : result==2 ? "Memory Protect is on" : result==3 ? "D-110 in wrong mode" : ok ? "Sent to " + slot : "No answer from D-110"); done(); }
        else return; }
    if (ms < next) return;
    if (canReceive) for (size_t q=0;q<8;q++) if (readTone[q]>0 && ms>=readTone[q]) { readTone[q] = 0; Job j; j.addr = tones[q].addr; j.len = kTone; jobs.push_front(j); }
    if (!hold && sync(ms)) return; if (jobs.empty()) return;
    auto& j = jobs.front();
    switch (j.kind) {
        case Job::Read: got.assign(size_t(j.len),false); answer.assign(size_t(j.len),0); waiting = true; deadline = ms + 700; transmit(request(unit,j.addr,j.len),ms); break;
        case Job::Data: transmit(dataSet(unit,j.addr,j.data.data(),int(j.data.size())),ms); done(); break;
        case Job::Store: { const uint8_t d[2] = {uint8_t(j.slot),0}; result = -1; waiting = true; deadline = ms + (canReceive ? 2500 : 300); transmit(dataSet(unit,WRITE+uint32_t(int(j.what)*128+(j.what==Patch ? 0 : j.part*2)),d,2),ms); break; }
        case Job::Say: { say(failed ? std::to_string(failed) + " not stored" : j.text); failed = 0; done(); break; }
    }
}
void Unit::getCurrent()
{
    std::lock_guard<std::mutex> g(m); failed = 0; if (!canReceive) return; sys.valid = rhythm.valid = false; for (auto& t : timbres) t.valid = false; for (auto& t : tones) t.valid = false; hold = false;
    addRead(SYSTEM,kSys); for (auto& t : timbres) addRead(t.addr,t.len); for (auto& t : tones) addRead(t.addr,t.len); addRead(RHYTHM,kRhythmLen); Job s; s.kind = Job::Say; s.text = "Read from D-110"; add(s);
}
void Unit::getAll()
{
    getCurrent(); std::lock_guard<std::mutex> g(m); if (!canReceive) return; lib = Library(); if (!jobs.empty()) jobs.pop_back();
    for (int i=0;i<4;i++) addRead(MTIMBRE+uint32_t(i*256),256); for (int i=0;i<64;i++) addRead(MPATCH+uint32_t(i*128),128); for (int i=0;i<64;i++) addRead(MTONE+uint32_t(i*256),kTone); Job s; s.kind = Job::Say; s.text = "All memory read"; add(s);
}
void Unit::sendAll()
{
    std::lock_guard<std::mutex> g(m); failed = 0; std::vector<Job> v; auto put = [&](uint32_t a, const uint8_t* d, int n) { Job j; j.kind = Job::Data; j.addr = a; j.len = n; j.data.assign(d,d+n); v.push_back(j); };
    for (size_t k=0;k<64;k++) if (lib.hasTone[k]) put(MTONE+uint32_t(k*256),lib.tone[k].data(),kTone); for (size_t k=0;k<128;k++) if (lib.hasTimbre[k]) put(MTIMBRE+uint32_t(k*8),lib.timbre[k].data(),8); for (size_t k=0;k<64;k++) if (lib.hasPatch[k]) put(MPATCH+uint32_t(k*128),lib.patch[k].data(),128);
    if (lib.hasRhythm) { for (int i=0;i<kRhythmLen;i++) rhythm.set(i,lib.rhythm[size_t(i)]); rhythm.synced = false; rhythm.valid = true; }
    for (auto& j : v) add(j); if (canReceive) for (auto j : v) { j.kind = Job::Read; j.check = true; add(j); } Job s; s.kind = Job::Say; s.text = canReceive ? "All sent and checked" : "All sent"; add(s);
}
void Unit::store(What w, int q, int slot) { std::lock_guard<std::mutex> g(m); Job j; j.kind = Job::Store; j.what = w; j.part = q; j.slot = slot; add(j); }
}
