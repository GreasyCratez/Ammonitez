// am_engine.h - Ammonitez's sound: a virtual tape that grabs what you play and winds through it.
//
//   in --+--> INPUT gain -> soft limit -> RATE (anti-alias, 1/1, 1/2, 1/4 of the host rate, fewer bits) -> history ring
//        |                      |
//        |                 THRESHOLD: a hit (or the grid, or the Grab key) takes a piece of the ring onto a tape voice
//        |                      |
//        |      tape voice:  WINDOW + SEEK choose the stretch that loops (MODE: fixed / sweep / random)
//        |                   DIRECTION forward / reverse / back and forth, each seam cross-faded between two heads
//        |                   BEND     pitch slides while it loops (locked to octaves on request)
//        |                   GLITCH   dice at every eighth of a pass: stutter, jump, skip, flip, half or double speed
//        |                   ERODE    every cell a head passes is written back a little worse
//        |                   FADE     how long the loop lives (full = for ever)
//        |                      |
//        |                   TONE, DC blocker, soft ceiling, a slow leveller
//        +--> dry, ducked while a loop sounds --> BLEND --> OUTPUT
//
// Real time: every buffer is made in the constructor. Settings are read every kTick samples on the engine's own counter, so
// the sound does not depend on the host's block size. Everything random comes from seeded generators.
// SPDX-License-Identifier: MIT, (c) 2026 GreasyCratez.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace am {
constexpr int kCells = 48000;           // one tape: a second at full rate, two at half, four at a quarter
constexpr int kLead = 640;               // tape left before and after the longest window, so that a fading head never runs off it
constexpr int kTape = kCells + 2 * kLead;
constexpr int kRing = 1 << 16;
constexpr int kTick = 32;
constexpr int kHeads = 5;
constexpr int kVoices = 4;
enum Mode { kFixed, kSweep, kRandom };
enum Dir { kForward, kReverse, kBackForth };
enum Shape { kPerPass, kGlide, kClimb };
enum From { kHit, kLast };
enum Rot { kBoth, kBits, kWear };

inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float soft(float x)                                            // unity slope, ceiling 1
{
    const float a = std::fabs(x);
    if (a <= .6f) return x;
    const float y = 1.f - .16f / (a - .2f);
    return x < 0 ? -y : y;
}
inline double tapeSeconds(float v) { return .001 * std::pow(1000.0, double(clampf(v, 0, 1))); }      // 1 ms .. 1 s
inline double fadeSeconds(float v) { return .12 * std::pow(250.0, double(clampf(v, 0, 1))); }        // 0.12 .. 30 s to -60 dB
inline double sweepSeconds(float v) { return .25 * std::pow(120.0, double(clampf(v, 0, 1))); }       // 0.25 .. 30 s
constexpr int kSyncs = 11;
inline double syncBeats(int i) { static const double b[kSyncs] = {0, 2, 1.5, 1, .75, .5, 1.0 / 3, .25, 1.0 / 6, .125, .0625}; return b[i < 0 ? 0 : i >= kSyncs ? kSyncs - 1 : i]; }
constexpr int kGrids = 8;
inline double gridBeats(int i) { static const double b[kGrids] = {0, 8, 4, 2, 1, .75, .5, .25}; return b[i < 0 ? 0 : i >= kGrids ? kGrids - 1 : i]; }
inline double speedOf(int i) { static const double s[5] = {.25, .5, 1, 2, 4}; return s[i < 0 ? 0 : i > 4 ? 4 : i]; }
inline double bendOctaves(float b) { return 6.0 * double(b) * std::fabs(double(b)) * .5 + 3.0 * double(b); }   // -1..1 -> -6..+6, finer round noon

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return float(next() >> 8) * (1.f / 16777216.f); }
    float bi() { return uni() * 2.f - 1.f; }
};

struct Settings {
    float out = 1, window = 1, glitch = 0, bend = 0, erode = 0, seek = 0, fade = .6f, threshDb = -36, input = 1, blend = .5f;
    float tape = .8f, sweep = .5f, roam = 1, tone = 1, width = 0, duck = .5f;
    int mode = 0, rate = 0, dir = 2, sync = 0, from = 0, grid = 0, shape = 0, speed = 2, rot = 0;
    bool engage = true, freeze = false, grab = false, lock = false;
    float splice = 0, magnet = 0, stretch = 0, cross = 0, pinch = 0, address = 0, leak = 0;      // all 0 while Bend is off
    bool tempoValid = false, ppqValid = false, playing = false;
    double bpm = 120, ppq = 0;
};

// one play head: where it is, which way it goes, how loud it is
struct Head { double pos = 0; float dir = 1, g = 0, dg = 0; double off = 0, own = 0; };   // own: a leaving head keeps the speed it had; off: left and right read this far apart (Width)

struct Voice {
    std::vector<float> l, r;
    enum State { kFree, kWaiting, kPlaying, kLeaving } state = kFree;
    int64_t src = 0;                    // where its tape begins in the history
    int filled = 0, div = 1;
    float amp = 0, vg = 0, live = 0;    // decay, voice cross-fade, how present it is (for the ducking)
    Head h[kHeads]; int cur = 0;
    int start = 0, len = 1;             // the window, in cells
    double passPos = 0, passLen = 1;    // time inside a pass, in samples
    int pass = 0; bool backward = false, fresh = true;
    double speed = 1, speedMul = 1; int segLeft = 0;
    float age = 0;
    int sliceLeft = 0, stLeft = 0, stLen = 0; double stPos = 0; float stDir = 1; double hop = 1;
    float gate = 1, gateTo = 1;
    int dropLeft = 0; float drop = 1; int lastCell = -1; float smL = 0, smR = 0, qstep = 0;
};

class Engine {
public:
    Engine()
    {
        ringL_.assign(kRing, 0.f); ringR_.assign(kRing, 0.f);
        for (auto& v : v_) { v.l.assign(kTape + 4, 0.f); v.r.assign(kTape + 4, 0.f); }
        setRate(44100.f);
    }
    // the host may call these on its own thread: only leave a note
    void prepare(float fs) { if (fs >= 8000.f && fs <= 400000.f) wantFs_ = fs; }
    void reset() {}                                                  // called after every program pick: the tape keeps turning

    void process(const Settings& s, const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        s_ = s;
        if (wantFs_ != fs_) setRate(wantFs_);
        if (s.grab != grabWas_ && seen_) manual_ = true;
        grabWas_ = s.grab; seen_ = true;
        ppqAt_ = s.ppq;
        for (int i = 0; i < n; i++) {
            if (tick_ == 0) control();
            tick_ = (tick_ + 1) & (kTick - 1);
            ppqAt_ += s.bpm / 60.0 / fs_;
            float a = inL[i], b = inR[i];
            const float da = a, db = b;
            if (!(std::fabs(a) < 8.f)) a = 0;                        // NaN, Inf or nonsense never reaches the tape
            if (!(std::fabs(b) < 8.f)) b = 0;
            inputA_ += .004f * (inputTo_ - inputA_); input_ += .006f * (inputA_ - input_);
            record(a * input_, b * input_);
            ease(cross_, s.cross); ease(magnet_, s.magnet);
            float wl = 0, wr = 0, pres = 0;
            for (auto& v : v_) if (v.state >= Voice::kPlaying) play(v, wl, wr, pres);
            // tone, DC, ceiling
            tone_ += .003f * (toneTo_ - tone_); toneMix_ += .003f * (toneMixTo_ - toneMix_);
            t1l_ += tone_ * (wl - t1l_); t1r_ += tone_ * (wr - t1r_);
            t2l_ += tone_ * (t1l_ - t2l_); t2r_ += tone_ * (t1r_ - t2r_);
            wl += toneMix_ * (t2l_ - wl); wr += toneMix_ * (t2r_ - wr);
            dcl_ += dcK_ * (wl - dcl_); dcr_ += dcK_ * (wr - dcr_);
            wl = soft(wl - dcl_); wr = soft(wr - dcr_);
            leakL_ = wl; leakR_ = wr;
            // how loud the playing and the tape are, bass counted less, as the ear does; control() works out gov_ from it
            { const float pa = a, pb = b, ma = .5f * (pa + pb), mb = .5f * (wl + wr);
              lowI_ += lowK_ * (ma - lowI_); lowW_ += lowK_ * (mb - lowW_);
              const float ha = pa - .6f * lowI_, hb = pb - .6f * lowI_, hc = wl - .6f * lowW_, hd = wr - .6f * lowW_;
              inPow_ += powK_ * (.5f * (ha * ha + hb * hb) - inPow_) + 1e-24f; wetPow_ += powK_ * (.5f * (hc * hc + hd * hd) - wetPow_) + 1e-24f; }
            govA_ += .0015f * (gov_ - govA_); wl *= govA_; wr *= govA_;
            pres_ += .006f * (std::min(1.f, pres) - pres_);
            // mix
            dry_ += .004f * (dryTo_ - dry_); wet_ += .004f * (wetTo_ - wet_); duck_ += .004f * (duckTo_ - duck_); outA_ += .004f * (outTo_ - outA_); out_ += .006f * (outA_ - out_);
            const float dg = dry_ * (1.f - duck_ * pres_);
            on_ = s.engage ? std::min(1.f, on_ + onStep_) : std::max(0.f, on_ - onStep_);
            if (on_ <= 0.f) { outL[i] = da; outR[i] = db; continue; }
            const float yl = ceiling((a * dg + wl * wet_) * out_), yr = ceiling((b * dg + wr * wet_) * out_);
            outL[i] = on_ >= 1.f ? yl : a + (yl - a) * on_;
            outR[i] = on_ >= 1.f ? yr : b + (yr - b) * on_;
        }
    }

    // for the tests
    uint32_t grabs() const { return grabs_; }
    int voicesPlaying() const { int n = 0; for (auto& v : v_) n += v.state == Voice::kPlaying; return n; }
    const Voice* playing() const { return cur_ >= 0 ? &v_[cur_] : nullptr; }

private:
    // ---- settings ------------------------------------------------------------------------------------------------
    void setRate(float fs)
    {
        fs_ = wantFs_ = fs;
        dcK_ = 1.f - std::exp(-6.2831853f * 16.f / fs);
        onStep_ = 1.f / (.006f * fs);
        lowK_ = 1.f - std::exp(-6.2831853f * 180.f / fs); powK_ = 1.f - std::exp(-1.f / (.015f * fs));
        base_ = std::max(1, int(fs / 48000.f + .5f));                // 88.2 / 96 kHz hosts: the tape still runs at 44.1 / 48
        relK_ = std::exp(-1.f / (.030f * fs)); slowK_ = 1.f - std::exp(-1.f / (.080f * fs));
        div_ = 0;
    }
    static float ceiling(float x)                                    // transparent up to 0.9, never above 0.99
    {
        const float a = std::fabs(x);
        if (a <= .9f) return x;
        const float y = .99f - .0081f / (a - .81f);
        return x < 0 ? -y : y;
    }

    void control()
    {
        const Settings& s = s_;
        inputTo_ = s.input; outTo_ = s.out;
        dryTo_ = std::min(1.f, 2.f - 2.f * s.blend); wetTo_ = std::min(1.f, 2.f * s.blend); duckTo_ = s.duck;
        const float hz = 250.f * std::pow(72.f, s.tone);
        toneTo_ = 1.f - std::exp(-6.2831853f * std::min(hz, fs_ * .45f) / fs_);
        toneMixTo_ = s.tone >= .995f ? 0.f : 1.f;
        if (!begun_) {                                               // the very first moment: no glide from settings nobody chose
            begun_ = true; inputA_ = input_ = inputTo_; outA_ = out_ = outTo_; dry_ = dryTo_; wet_ = wetTo_; duck_ = duckTo_; tone_ = toneTo_; toneMix_ = toneMixTo_;
            cross_ = s.cross; magnet_ = s.magnet; on_ = s.engage ? 1.f : 0.f;
        }
        const int d = base_ * (s.rate <= 0 ? 1 : s.rate == 1 ? 2 : 4);
        if (d != div_) {                                             // another tape speed: the history starts afresh
            histFrom_ = div_ ? wr_ : -int64_t(kRing); div_ = d; phase_ = 0;
            const float c = std::tan(3.14159265f * std::min(.45f, .40f / float(d)));
            aaG_ = c; aaK_ = 1.414f;
            bits_ = d == base_ ? 0.f : d == base_ * 2 ? 1.f / 4096.f : 1.f / 512.f;
        }
        level();
        tapeLen_ = tapeCells();
        sweepPh_ += double(kTick) / fs_ / sweepSeconds(s.sweep);
        if (sweepPh_ >= 1) sweepPh_ -= 1;
        // bends that move by themselves
        float sp = 1;
        if (s.stretch > 0) {
            stA_ += kTick / fs_ * .37f; stB_ += kTick / fs_ * 1.13f; if (stA_ >= 1) stA_ -= 1; if (stB_ >= 1) stB_ -= 1;
            const float w = .6f * std::sin(6.2831853f * stA_) + .4f * std::sin(6.2831853f * stB_);
            sp *= std::exp2f(s.stretch * s.stretch * w * .5f);
        }
        if (s.pinch > 0) {
            if (--pinchWait_ <= 0) { pinching_ = !pinching_; pinchWait_ = int(fs_ / kTick * (pinching_ ? .05f + .30f * s.pinch * bend_.uni() : .15f + 1.1f * bend_.uni() * (1.2f - s.pinch))); }
            pinch_ += .22f * ((pinching_ ? 1.f - .93f * s.pinch : 1.f) - pinch_);
            sp *= pinch_;
        } else pinch_ = 1;
        wander_ = sp;
        if (s.magnet > 0) { magPh_ += kTick / fs_ * .31f; if (magPh_ >= 1) magPh_ -= 1; }
        // the grid
        bool grid = false;
        if (s.grid > 0) {
            const double beats = gridBeats(s.grid);
            if (s.playing && s.ppqValid) { const int64_t k = int64_t(std::floor(ppqAt_ / beats + 1e-6)); if (k != gridK_) { grid = gridOn_; gridK_ = k; } gridOn_ = true; gridFree_ = 0; }
            else { gridOn_ = false; gridFree_ += kTick / fs_ * bpm() / 60.0 / beats; if (gridFree_ >= 1) { gridFree_ -= std::floor(gridFree_); grid = true; } }
        } else { gridOn_ = false; gridFree_ = 1; }
        // grab?
        const float th = thr();
        const bool loud = envPk_ > th;
        const bool open = s.threshDb <= -59.5f;
        bool go = false;
        if (s.grid > 0) go = grid && (loud || open);
        else if (hit_) go = true;
        hit_ = false; envPk_ = env_;
        if (s.freeze) {
            Voice* v = cur_ >= 0 ? &v_[cur_] : nullptr;              // freeze what sounds; if nothing does, what was just played;
            if (!frozeWas_) wantFreeze_ = pend_ < 0 && (!v || v->state != Voice::kPlaying || v->amp < .05f);      // and if that was silence, wait
            if (wantFreeze_ && wr_ - lastLoud_ < tapeLen_ / 2 && (!frozeWas_ || wr_ - firstLoud_ >= tapeLen_)) { grab(kLast); wantFreeze_ = false; }
            go = false;
        }
        frozeWas_ = s.freeze;
        if (manual_) { grab(s.from); manual_ = false; }
        else if (go) grab(s.from);
        // tapes fill from the history, a piece at a time; a waiting voice starts once its window is there
        for (int i = 0; i < kVoices; i++) {
            Voice& v = v_[i];
            if (v.state == Voice::kFree) continue;
            if (v.state == Voice::kWaiting && v.div != div_) { v.state = Voice::kFree; pend_ = -1; continue; }
            fill(v);
            if (v.state == Voice::kWaiting) {
                region(v);
                if (v.filled >= std::min(kTape, v.start + v.len + kLead)) begin(i);
            }
        }
    }
    // The leveller: a loop holds the loudest moment of a note, so left alone it grows louder than the playing it came from.
    // Both are averaged over about a second, only while there is something to hear (a loop keeps its level when you stop),
    // and the tape is turned down, never up, until dry and tape together stay near the playing.
    void level()
    {
        const float dt = kTick / fs_, k = dt / .6f;
        if (inPow_ > 1e-7f && inPow_ > .02f * refIn_) { inW_ += (1 - inW_) * k; inAcc_ += (inPow_ - inAcc_) * k; refIn_ = inAcc_ / inW_; }
        if (wetPow_ > 1e-7f && wetPow_ > .02f * refWet_) { wetW_ += (1 - wetW_) * k; wetAcc_ += (wetPow_ - wetAcc_) * k; refWet_ = wetAcc_ / wetW_; }
        const float d = dryTo_ * (1.f - duckTo_ * pres_);
        const float room = (.98f - .70f * std::min(1.f, d * d)) * std::max(1.f, std::min(2.f, input_));        // Input up: the tape may be somewhat hotter than the dry
        const float to = refIn_ > 0 && refWet_ > refIn_ * room ? std::max(.35f, std::sqrt(refIn_ * room / refWet_)) : 1.f;
        gov_ += (to - gov_) * (1.f - std::exp(-dt / .12f));
    }
    double bpm() const { return s_.tempoValid && s_.bpm > 20 && s_.bpm < 400 ? s_.bpm : 120.0; }
    float thr() const { return std::pow(10.f, std::max(-72.f, s_.threshDb <= -59.5f ? -72.f : s_.threshDb) * .05f); }
    int tapeCells() const
    {
        const double rate = double(fs_) / base_;
        double c;
        if (s_.sync > 0) { c = syncBeats(s_.sync) * 60.0 / bpm() * double(fs_) / div_; while (c > kCells) c *= .5; }
        else c = tapeSeconds(s_.tape) * rate;
        return int(clampf(float(c), 48.f, float(kCells)));
    }

    // ---- recording -------------------------------------------------------------------------------------------------
    struct Svf { float a = 0, b = 0; float lp(float x, float g, float k) { const float h = (x - (k + g) * a - b) / (1 + g * (k + g)); const float v = g * h; const float bp = v + a; a = bp + v; const float w = g * bp; const float y = w + b; b = y + w; return y; } };
    void record(float a, float b)
    {
        a = soft(a); b = soft(b);
        // a hit: louder than the threshold after being quieter, or a new attack over what still rings
        const float x = std::max(std::fabs(a), std::fabs(b));
        env_ = x > env_ ? x : env_ * relK_;
        envPk_ = std::max(envPk_, env_);
        slow_ += slowK_ * (env_ - slow_);
        if (env_ > .003f) { if (wr_ - lastLoud_ > 2000) firstLoud_ = wr_; lastLoud_ = wr_; }
        const float th = thrNow_;
        if (since_ < 1 << 28) since_++;
        if (env_ < th * .6f) armed_ = true;
        if (env_ > th && since_ > int(fs_ * .045f) && (armed_ || env_ > slow_ * 1.9f)) { hit_ = true; armed_ = false; since_ = 0; hitAt_ = wr_; }
        if ((wr_ & 31) == 0 && phase_ == 0) thrNow_ = thr();
        if (s_.leak > 0) { a = soft(a + s_.leak * .72f * leakL_); b = soft(b + s_.leak * .72f * leakR_); }
        if (div_ > 1) {
            a = f2l_.lp(f1l_.lp(a, aaG_, 1.85f), aaG_, .77f); b = f2r_.lp(f1r_.lp(b, aaG_, 1.85f), aaG_, .77f);
            if (++phase_ < div_) return;
            phase_ = 0;
        }
        if (bits_ > 0) { a = quant(a, bits_); b = quant(b, bits_); }
        ringL_[size_t(wr_ & (kRing - 1))] = a; ringR_[size_t(wr_ & (kRing - 1))] = b;
        wr_++;
    }
    static void ease(float& v, float to) { v += .003f * (to - v); if (std::fabs(to - v) < 1e-5f) v = to; }
    static float quant(float x, float q) { return q * std::floor(x / q + .5f); }

    // ---- grabbing --------------------------------------------------------------------------------------------------
    void grab(int from)
    {
        if (pend_ >= 0) { if (!manual_) return; v_[pend_].state = Voice::kFree; pend_ = -1; }
        int k = -1;
        for (int i = 0; i < kVoices; i++) if (v_[i].state == Voice::kFree) { k = i; break; }
        if (k < 0) return;
        Voice& v = v_[k];
        const int pre = std::max(16, 160 * base_ / div_);            // the attack itself is on the tape
        const bool onHit = from == kHit;
        int64_t at = onHit ? (since_ < 4 * kTick ? hitAt_ : wr_) - pre - kLead : wr_ - tapeLen_ - 2 * kLead;
        at = std::max(at, std::max(histFrom_, wr_ - kRing + 4096));
        v.src = at;                                                  // before the very first sample the ring holds silence
        v.filled = 0; v.div = div_; v.age = 0; v.pass = 0; v.lastCell = -1; v.dropLeft = 0; v.drop = 1; v.qstep = 0;
        v.state = Voice::kWaiting; pend_ = k; grabs_++;
        fill(v);
    }
    void fill(Voice& v)
    {
        if (v.div != div_ && v.filled) return;                       // recorded at another speed: this tape is complete
        const int64_t have = wr_ - v.src;
        if (have > kRing - 64) return;
        const int to = int(std::min<int64_t>(std::min<int64_t>(have, kTape), v.filled + 8192));
        for (int i = v.filled; i < to; i++) { const size_t q = size_t((v.src + i) & (kRing - 1)); v.l[size_t(i)] = ringL_[q]; v.r[size_t(i)] = ringR_[q]; }
        v.filled = std::max(v.filled, to);
    }

    // ---- the window --------------------------------------------------------------------------------------------------
    float place()
    {
        float p = s_.seek;
        if (s_.mode == kSweep) p += s_.roam * (std::fabs(float(sweepPh_) * 2.f - 1.f) - .5f) * 1.6f;
        else if (s_.mode == kRandom) p += s_.roam * dice_.bi() * .8f;
        p = std::fabs(p); p = std::fmod(p, 2.f); if (p > 1) p = 2 - p;      // folds back at the ends of the tape
        return p;
    }
    void region(Voice& v)
    {
        const int t = tapeLen_, have = v.state == Voice::kWaiting ? kCells : std::max(64, v.filled - 2 - kLead);
        const int least = std::max(24, 48 * base_ / v.div);
        v.len = std::min(t, std::max(least, int(float(t) * (.25f + .75f * s_.window))));
        v.len = std::min(v.len, have);
        v.start = kLead + std::min(int(place() * float(std::max(0, t - v.len))), have - v.len);       // never past what is on the tape
        v.passLen = std::max(48.0, double(v.len) * div_ / speedOf(s_.speed));
    }
    void begin(int i)
    {
        Voice& v = v_[i];
        if (cur_ >= 0 && v_[cur_].state == Voice::kPlaying) v_[cur_].state = Voice::kLeaving;
        cur_ = i; pend_ = -1;
        v.state = Voice::kPlaying; v.amp = 1; v.vg = 0; v.gate = v.gateTo = 1; v.pass = 0; v.passPos = 0; v.hop = 1; v.stLeft = 0;
        for (auto& h : v.h) h.g = h.dg = 0;
        v.backward = s_.dir == kReverse;
        v.cur = 0; v.h[0].g = 1; v.h[0].dg = 0; v.h[0].own = 0; v.h[0].off = s_.width * .11 * v.len; v.h[0].dir = v.backward ? -1.f : 1.f;
        v.h[0].pos = v.backward ? v.start + v.len - 1 : v.start;
        v.sliceLeft = slice(v); v.segLeft = 0; v.speedMul = 1; v.fresh = true;
    }
    int slice(const Voice& v) const { return std::max(64, int(v.passLen * .125)); }

    // a head jumps: a second one takes over while the first runs on and fades
    void jump(Voice& v, double pos, float dir, double room)
    {
        int k = -1; float low = 9;
        for (int i = 0; i < kHeads; i++) if (i != v.cur && v.h[i].g < low) { low = v.h[i].g; k = i; }
        const float full = s_.splice > 0 ? .0035f * (1 - s_.splice) + .0001f : .0035f;
        const float xf = float(std::max(4.0, std::min({double(full * fs_), room * .4, 600.0 / std::max(.01, v.speed)})));
        for (auto& h : v.h) { h.dg = -h.g / xf; if (h.own == 0) h.own = v.speed; }
        Head& h = v.h[k];
        h.pos = clampd(pos, 0, v.filled - 2); h.dir = dir; h.g = 0; h.dg = 1.f / xf; h.own = 0; h.off = s_.width * .11 * v.len;
        v.cur = k;
    }
    static double clampd(double x, double a, double b) { return x < a ? a : x > b ? b : x; }

    bool slides() const { return s_.shape == kGlide && s_.dir != kBackForth && std::fabs(s_.bend) > .005f; }
    void newPass(Voice& v)
    {
        v.pass++; v.passPos -= v.passLen;
        if (v.passPos < 0 || v.passPos >= v.passLen) v.passPos = 0;
        if (v.age < 1000) v.age += 1;
        const int st = v.start, ln = v.len;
        region(v);
        const bool moved = st != v.start || ln != v.len;
        if (slides() && !moved && v.stLeft == 0) return;     // one long slide: no reset at the seam
        v.backward = s_.dir == kReverse ? true : s_.dir == kForward ? false : !v.backward;
        jump(v, v.backward ? v.start + v.len - 1 : v.start, v.backward ? -1.f : 1.f, v.passLen);
        v.stLeft = 0; v.hop = 1; v.segLeft = 0; v.fresh = true;
        v.sliceLeft = slice(v);
        v.gateTo = 1;
        if (s_.splice > 0 && bend_.uni() < s_.splice) { v.gate *= 1 - s_.splice; }       // a bad splice: the sound drops in
    }

    void glitch(Voice& v)                                            // at every eighth of a pass
    {
        v.sliceLeft = slice(v);
        v.gateTo = 1; v.hop = 1;
        const float g = s_.glitch;
        if (g <= 0 || v.stLeft > 0) return;
        if (dice_.uni() > g * .9f) return;
        const Head& h = v.h[v.cur];
        const float w = dice_.uni();
        if (w < .40f) {                                              // stutter: a crumb of the slice again and again
            static const int cut[4] = {1, 2, 3, 4};
            v.stLen = std::max(56, v.sliceLeft / cut[dice_.next() >> 30]);
            v.stLeft = 2 + int(dice_.uni() * (2 + 8 * g));
            v.stPos = h.pos; v.stDir = h.dir; v.sliceLeft = v.stLen;
        } else if (w < .66f) {                                       // the head lands somewhere else on the tape
            const double p = v.start + dice_.uni() * float(v.len - 1);
            jump(v, g > .6f && dice_.uni() < g - .5f ? kLead + dice_.uni() * float(std::max(1, std::min(tapeLen_, v.filled - 2 * kLead))) : p, dice_.uni() < .3f ? -h.dir : h.dir, v.sliceLeft);
        } else if (w < .78f) v.gateTo = .0f;                         // lifted off
        else if (w < .88f) jump(v, h.pos, -h.dir, v.sliceLeft);      // turned round
        else { v.hop = dice_.uni() < .5f ? .5 : 2; v.segLeft = 0; }
    }

    // ---- playing ----------------------------------------------------------------------------------------------------
    double wantedSpeed(const Voice& v) const
    {
        const double oct = bendOctaves(s_.bend);
        double u;
        if (s_.shape == kPerPass) u = v.passPos / v.passLen;
        else if (s_.shape == kGlide) u = std::min(1.0, (double(v.pass) * v.passLen + v.passPos) / (1.5 * fs_));
        else u = double(v.pass % 7) / 6.0;                             // seven rungs, then from the bottom again
        double o = oct * u;
        if (s_.lock) { const double top = std::floor(std::fabs(oct) + .5), st = s_.shape == kPerPass ? std::min(top, std::floor((top + 1) * u)) : std::floor(top * u + .5); o = oct < 0 ? -st : st; }
        o = clampd(o, -6, 6);
        double sp = std::exp2(o) * speedOf(s_.speed) / div_ * v.hop * wander_;      // div_, not v.div: Rate is the tape's speed too
        return std::min(sp, v.len / 26.0);                            // the smallest whirl is about 1.7 kHz
    }

    float cell(const std::vector<float>& b, int i, int top) const { return b[size_t(i < 0 ? 0 : i > top ? top : i)]; }
    void read(const Voice& v, double pos, double off, double sp, float& a, float& b) const
    {
        const int top = v.filled - 2;
        readOne(v.l, clampd(pos, 0, top), top, sp, v.div, a);
        readOne(v.r, clampd(pos + off, 0, top), top, sp, v.div, b);
    }
    void readOne(const std::vector<float>& t, double p, int top, double sp, int d, float& y) const
    {
        int i = int(p); float f = float(p - i);
        if (s_.address > 0) {                                        // a wrong address comes in and leaves over 24 cells, not with a crack
            const int j = scramble(i, top), at = i & 511;
            if (j != i || scramble(at < 256 ? std::max(0, i - 256) : i + 256, top) != (at < 256 ? std::max(0, i - 256) : i + 256)) {
                readAt(t, j, f, top, sp, d, y); y *= std::min(1.f, float(std::min(at, 511 - at)) / 24.f); return;
            }
        }
        readAt(t, i, f, top, sp, d, y);
    }
    void readAt(const std::vector<float>& t, int i, float f, int top, double sp, int d, float& y) const
    {
        if (sp > 1.6) {                                              // fast tape: the head's gap averages what flies past
            const int n = std::min(8, int(sp + .5)); const double st = sp / n;
            float a = 0;
            for (int k = 0; k < n; k++) { const double q = clampd(i + f + (k - (n - 1) * .5) * st, 0, top); const int j = int(q); const float g = float(q - j); a += t[size_t(j)] + g * (cell(t, j + 1, top) - t[size_t(j)]); }
            y = a / float(n); return;
        }
        const float x0 = cell(t, i, top), x1 = cell(t, i + 1, top);
        if (d >= base_ * 4) f = clampf((f - .5f) * 3.f + .5f, 0, 1);                  // the low rate keeps its stairs
        else if (d == base_) {
            const float xm = cell(t, i - 1, top), x2 = cell(t, i + 2, top);
            const float c1 = .5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2 * x1 - .5f * x2, c3 = .5f * (x2 - xm) + 1.5f * (x0 - x1);
            y = ((c3 * f + c2) * f + c1) * f + x0; return;
        }
        y = x0 + f * (x1 - x0);
    }
    int scramble(int i, int top) const                              // one address line leans on another
    {
        const int block = i >> 9;
        const uint32_t h = uint32_t(block) * 2654435761u;
        if (float(h >> 24) * (1.f / 256.f) >= s_.address * .9f) return i;
        const int j = i ^ (1 << (9 + int((h >> 16) & 3)));
        return j > top ? i : j;
    }

    void erode(Voice& v, int c)
    {
        if (c < 1 || c >= v.filled - 2) return;
        const float worse = v.div <= base_ ? 1.f : v.div == base_ * 2 ? 1.25f : 1.5f;
        const float e = std::min(1.f, s_.erode * worse);
        float& a = v.l[size_t(c)]; float& b = v.r[size_t(c)];
        if (s_.rot != kBits) {                                       // wear: highs smear, patches of oxide come off
            const float k = .02f + .30f * e * e;
            a += k * (.5f * (v.l[size_t(c - 1)] + v.l[size_t(c + 1)]) - a);
            b += k * (.5f * (v.r[size_t(c - 1)] + v.r[size_t(c + 1)]) - b);
            if (v.dropLeft > 0) v.dropLeft--;
            else if (dice_.uni() < .0012f * e * e) v.dropLeft = 40 + int(dice_.uni() * 500.f);
            v.drop += .04f * ((v.dropLeft > 0 ? 1.f - .75f * e : 1.f) - v.drop);
            a *= v.drop; b *= v.drop;
        }
        if (s_.rot != kWear) {                                       // bits: the steps get coarser with every pass
            const float bits = std::max(2.6f + 3.f * (1 - e), 13.f - e * (4.f + 1.1f * std::min(v.age, 40.f)));
            if (v.segLeft == 0 || v.qstep == 0) v.qstep = std::exp2f(1.f - bits);
            a = quant(a, v.qstep); b = quant(b, v.qstep);
        }
    }

    void play(Voice& v, float& wl, float& wr, float& pres)
    {
        if (v.segLeft <= 0) {                                        // the speed is worked out a few times a pass and glided between
            const int seg = int(clampf(float(v.passLen) * .1f, 8.f, float(kTick)));
            const double now = wantedSpeed(v);
            if (v.fresh || v.speed <= 0) { v.speed = now; v.fresh = false; }
            v.speedMul = std::exp2(std::log2(std::max(1e-6, now) / v.speed) / seg);
            v.segLeft = seg;
            if (s_.erode > 0 && s_.rot != kWear) v.qstep = 0;
        }
        v.segLeft--;
        v.speed *= v.speedMul;
        // the heads
        float a = 0, b = 0;
        for (int i = 0; i < kHeads; i++) {
            Head& h = v.h[i];
            if (h.g <= 0 && h.dg <= 0) continue;
            float x, y;
            const double sp = h.own > 0 ? h.own : v.speed;
            read(v, h.pos - h.off, 2 * h.off, sp, x, y);
            if (cross_ > 0) {                                        // the next head bleeds in, half a window away and from the other side
                float q, z; double p = h.pos + v.len * .5; if (p > v.start + v.len) p -= v.len;
                const float edge = float(std::min(1.0, std::max(0.0, std::min(std::fabs(p - v.start), std::fabs(v.start + v.len - p)) / 64.0)));
                read(v, p, 0, sp, q, z); x += .8f * cross_ * z * edge; y += .8f * cross_ * q * edge;
            }
            const float k = h.g * h.g * (3 - 2 * h.g);
            a += x * k; b += y * k;
            h.g += h.dg;
            if (h.g >= 1) { h.g = 1; h.dg = 0; } else if (h.g <= 0) { h.g = 0; h.dg = 0; }
            h.pos += h.dir * sp;
        }
        Head& h = v.h[v.cur];
        if (magnet_ > 0) {
            const double mid = double(v.start) + magPh_ * v.len; double d = std::fabs(h.pos - mid); d = std::min(d, v.len - d);
            const float m = 1.f - magnet_ * clampf(1.4f - float(d / (.05 + .26 * magnet_) / v.len), 0, 1);
            mag_ += .01f * (m - mag_); a *= mag_; b *= mag_;
        } else mag_ = 1;
        if (s_.erode > 0) {
            const int c = int(h.pos);
            if (v.lastCell >= 0 && std::abs(c - v.lastCell) <= 10) { const int st = c > v.lastCell ? 1 : -1; for (int q = v.lastCell; q != c; q += st) erode(v, q); }
            v.lastCell = c;
        }
        // how loud
        const bool hold = s_.freeze || s_.fade >= .985f;
        if (hold) v.amp += .0008f * (1.f - v.amp) * (s_.freeze ? 1.f : 0.f);
        else v.amp *= fadeK(v);
        const float up = 1.f / (.0025f * fs_), down = 1.f / (.012f * fs_);
        v.vg = v.state == Voice::kPlaying ? std::min(1.f, v.vg + up) : std::max(0.f, v.vg - down);
        v.gate += .012f * (v.gateTo - v.gate);
        const float g = v.amp * v.vg * v.vg * (3 - 2 * v.vg) * v.gate;
        wl += a * g; wr += b * g; pres += v.amp * v.vg;
        // turn, wrap, next pass
        v.passPos += 1;
        const double due = v.passLen - v.passPos;
        if (due <= 0) newPass(v);
        else {
            const double end = v.start + v.len - 1;
            const bool over = h.dir > 0 ? h.pos >= end : h.pos <= v.start;
            const double loop = v.len / std::max(1e-9, v.speed);
            if (over && v.stLeft == 0 && (slides() || due > std::min(.004 * fs_, loop * .5))) {
                if (s_.dir == kBackForth) jump(v, h.dir > 0 ? end : v.start, -h.dir, loop);
                else jump(v, h.dir > 0 ? v.start : end, h.dir, loop);
            }
            if (--v.sliceLeft <= 0) {
                if (v.stLeft > 0) {
                    v.stLeft--; v.sliceLeft = v.stLen;
                    if (v.stLeft > 0) jump(v, v.stPos, v.stDir, v.stLen); else v.sliceLeft = slice(v);
                } else glitch(v);
            }
        }
        if ((v.state == Voice::kLeaving && v.vg <= 0) || v.amp < 3e-5f) { v.state = Voice::kFree; if (cur_ == int(&v - v_)) cur_ = -1; }
    }
    float fadeK(const Voice& v)
    {
        if (fadeFor_ != s_.fade || fadePass_ != v.passLen) {
            fadeFor_ = s_.fade; fadePass_ = v.passLen;
            const double t60 = fadeSeconds(s_.fade) + .8 * v.passLen / fs_;
            fadeK_ = float(std::exp(-6.9078 / (t60 * fs_)));
        }
        return fadeK_;
    }

    Settings s_;
    std::vector<float> ringL_, ringR_;
    Voice v_[kVoices];
    int cur_ = -1, pend_ = -1, tick_ = 0, div_ = 0, base_ = 1, phase_ = 0, tapeLen_ = 1000, since_ = 1 << 20;
    int64_t wr_ = 0, histFrom_ = -kRing, hitAt_ = 0, gridK_ = 0, lastLoud_ = -(1 << 20), firstLoud_ = 0;
    float fs_ = 44100, wantFs_ = 44100, dcK_ = 0, onStep_ = 0, relK_ = 0, slowK_ = 0, aaG_ = 0, aaK_ = 0, bits_ = 0;
    float env_ = 0, envPk_ = 0, slow_ = 0, thrNow_ = .02f;
    bool begun_ = false, wantFreeze_ = false, armed_ = true, hit_ = false, manual_ = false, grabWas_ = false, seen_ = false, frozeWas_ = false, gridOn_ = false;
    double sweepPh_ = 0, gridFree_ = 1, ppqAt_ = 0, fadePass_ = -1;
    Svf f1l_, f1r_, f2l_, f2r_;
    float inputA_ = 1, outA_ = 1, input_ = 1, inputTo_ = 1, dry_ = 1, dryTo_ = 1, wet_ = 1, wetTo_ = 1, duck_ = 0, duckTo_ = 0, out_ = 1, outTo_ = 1, on_ = 1, pres_ = 0;
    float tone_ = 1, toneTo_ = 1, toneMix_ = 0, toneMixTo_ = 0, t1l_ = 0, t1r_ = 0, t2l_ = 0, t2r_ = 0, dcl_ = 0, dcr_ = 0, leakL_ = 0, leakR_ = 0;
    float fadeFor_ = -1, fadeK_ = 1, wander_ = 1, cross_ = 0, magnet_ = 0, stA_ = 0, stB_ = .3f, pinch_ = 1, mag_ = 1, magPh_ = 0; int pinchWait_ = 0; bool pinching_ = false;
    Rng dice_{0x41AC0DE5u}, bend_{0x9E3779B9u};
    uint32_t grabs_ = 0;
    float lowI_ = 0, lowW_ = 0, lowK_ = 0, powK_ = 0, inPow_ = 0, wetPow_ = 0, inAcc_ = 0, inW_ = 0, refIn_ = 0, wetAcc_ = 0, wetW_ = 0, refWet_ = 0, gov_ = 1, govA_ = 1;
};
}  // namespace am
