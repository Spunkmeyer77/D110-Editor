#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

// Everything the editor knows about one Roland D-110, and the conversation with it (owner's manual, MIDI implementation).
namespace d110 {
using Bytes = std::vector<uint8_t>;
constexpr uint32_t at(int a, int b, int c) { return uint32_t(a<<14 | b<<7 | c); }
constexpr uint32_t TIMBRE = at(3,0,0), RHYTHM = at(3,1,16), TONE = at(4,0,0), MTIMBRE = at(5,0,0), MPATCH = at(6,0,0), MTONE = at(8,0,0), SYSTEM = at(16,0,0), WRITE = at(64,0,0), RESULT = at(64,16,0);
constexpr int kTone = 246, kCommon = 14, kPartial = 58, kRhythmLen = 340, kSys = 33;

Bytes dataSet(int unit, uint32_t addr, const uint8_t* d, int n);
Bytes request(int unit, uint32_t addr, int n);
struct Parsed { bool ok = false; int unit = 0; uint32_t addr = 0; Bytes data; };
Parsed parse(const uint8_t* m, int n);                       // data sets only, checksum verified

// One block of the D-110's working memory. live = what the window shows, shadow = what the D-110 has.
struct Block { uint32_t addr = 0; int len = 0; std::array<std::atomic<uint8_t>,kRhythmLen> live{}; std::array<uint8_t,kRhythmLen> shadow{}; std::atomic<bool> valid{false}, synced{false};
    int get(int i) const { return live[size_t(i)].load(); } void set(int i, int v) { live[size_t(i)] = uint8_t(v); } };

struct Library {
    std::array<std::array<uint8_t,kTone>,64> tone{}; std::array<std::array<uint8_t,8>,128> timbre{}; std::array<std::array<uint8_t,128>,64> patch{}; std::array<uint8_t,kRhythmLen> rhythm{};
    std::array<bool,64> hasTone{}, hasPatch{}; std::array<bool,128> hasTimbre{}; bool hasRhythm = false, fromFile = false;
    int count(int kind) const; bool empty() const { return !count(0) && !count(1) && !count(2) && !hasRhythm; }
};

class Unit {
public:
    Unit();
    // ---- the tone being edited: the same calls, and the same RANDOM, as UNIT D110
    static constexpr int kWaves = 256, SAW = -1, SQUARE = -2;
    bool isOpen() const { return tones[size_t(part())].valid; }
    bool layerOn(int l) const;  void setLayerOn(int l, bool);  int layerWave(int l) const;  void setLayerWave(int l, int w);  bool layerSampled(int l) const { return layerWave(l) >= 0; }
    std::string waveName(int w) const;
    int raw(int l, int o) const { return cur()[size_t(partialBase(l)+o)].load(); }
    void setRaw(int l, int o, int v) { const int i = partialBase(l)+o; cur()[size_t(i)] = uint8_t(v<0 ? 0 : v>maxOf(i) ? maxOf(i) : v); }
    static int maxRaw(int o) { return maxOf(kCommon+o); }
    int structure(int pair) const;  void setStructure(int pair, int s);  static bool structureSampled(int s, int which);  static int structureMix(int s);
    bool sustains() const { return cur()[13].load()==0; }  void setSustains(bool b) { cur()[13] = b ? 0 : 1; }
    std::string toneName(int part) const;  void setToneName(const std::string&);
    std::array<uint8_t,kTone> toneData(int part) const;  void setToneData(int part, const uint8_t*);
    int part() const { return editPart.load(); }  void setPart(int q) { if (q>=0 && q<8) editPart = q; }
    enum RandomMode { RandomAll, RandomWaves, RandomEnvelopes, RandomSmall, RandomPartialA, RandomPartialB, RandomPartialC, RandomPartialD };
    void randomise(RandomMode, uint32_t seed);
    bool toneEdited(int part) const;                         // changed since it was read or loaded

    // ---- working memory
    Block sys, rhythm; std::array<Block,9> timbres; std::array<Block,8> tones;
    void selectTone(int part, int group, int number);  std::string partTone(int part) const;  std::string toneAt(int group, int number) const;
    std::string patchName() const;  void setPatchName(const std::string&);
    int channel(int part) const { return sys.valid ? sys.get(13+part) : 16; }          // 0-15, 16 = off
    int reserved() const { int s = 0; for (int i=4;i<13;i++) s += sys.get(i); return s; }
    bool anyValid() const;

    // ---- the memory copy (from the D-110 or from a file)
    Library library() const { std::lock_guard<std::mutex> g(m); return lib; }
    std::string patchAt(int) const, timbreAt(int) const, libTone(int) const;
    bool loadPatch(int), loadTimbre(int), loadTone(int);     // to the working memory: nothing is stored
    struct FileInfo { int tones = 0, timbres = 0, patches = 0; bool rhythm = false, singleTone = false; bool any() const { return tones || timbres || patches || rhythm; } };
    FileInfo openSysex(const uint8_t* d, size_t n);  Bytes saveSysex() const;  Bytes saveTone(int part) const;
    void setLibrary(const Library& l) { std::lock_guard<std::mutex> g(m); lib = l; }

    // ---- the conversation. tick() belongs to one thread; the rest can be called from any.
    std::function<void(const uint8_t*, int)> out; std::atomic<bool> canSend{false}, canReceive{false}, hold{false}; std::atomic<int> unit{17}; std::atomic<bool> tuneKnown{false};    // never overwrite a master tune we have not read
    void received(const uint8_t* d, int n);
    void tick(double ms);
    void getCurrent();  void getAll();  void sendAll();  void cancel();
    enum What { Tone, Timbre, Patch };  void store(What, int part, int slot);
    void connected();                                        // ports changed: forget what we knew about the other side
    bool busy() const { std::lock_guard<std::mutex> g(m); return !jobs.empty(); }  float progress() const { std::lock_guard<std::mutex> g(m); return total ? 1.f - float(jobs.size())/float(total) : 1.f; }
    enum State { NoPorts, SendOnly, Waiting, Online, NoReply }; State state() const;
    std::string takeMessage();
private:
    using Cells = std::array<std::atomic<uint8_t>,kRhythmLen>; Cells& cur() { return tones[size_t(part())].live; } const Cells& cur() const { return tones[size_t(part())].live; }
    static int maxOf(int i); static constexpr int partialBase(int l) { return kCommon + l * kPartial; }
    std::atomic<int> editPart{0}; std::array<std::array<uint8_t,kTone>,8> base{};
    struct Job { enum Kind { Read, Data, Store, Say } kind = Read; uint32_t addr = 0; int len = 0; Bytes data; bool check = false; int tries = 0; What what = Tone; int part = 0, slot = 0; std::string text; };
    mutable std::mutex m; Library lib; std::deque<Job> jobs; size_t total = 0; std::deque<Bytes> in; std::string msg; std::vector<bool> got; Bytes answer; bool waiting = false; double deadline = 0, next = 0; int result = -1, failed = 0, replies = 0, silent = 0; bool lastOk = false; std::array<double,8> readTone{};
    Block* find(uint32_t addr, int& off); void apply(uint32_t addr, const Bytes&); bool sync(double ms); bool syncBlock(Block&, double ms); void transmit(const Bytes&, double ms); void add(Job j) { jobs.push_back(std::move(j)); total = jobs.size() > total ? jobs.size() : total; } void addRead(uint32_t a, int n) { Job j; j.addr = a; j.len = n; add(j); } void finishRead(bool ok); void rebase(int q); void done(); void say(const std::string& s) { msg = s; }
};
}
