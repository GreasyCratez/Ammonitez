// Ammonitez's own checks. MIT (c) 2026 GreasyCratez.
#include "common.h"
static int fails = 0, checks = 0;
static void check(bool ok, const char* what, double v = 0)
{
    checks++; if (!ok) fails++;
    std::printf("%s %-78s %.4f\n", ok ? "  ok  " : " FAIL ", what, v);
}
typedef std::vector<std::pair<int, float>> Sets;
static void setAll(Host& h, const Sets& s) { for (auto& p : s) h.set(p.first, p.second); }
static double rms(const Stereo& s, double from, double to)
{
    double e = 0; size_t n = 0;
    for (size_t i = size_t(from * SR); i < size_t(to * SR) && i < s.l.size(); i++) { e += double(s.l[i]) * s.l[i] + double(s.r[i]) * s.r[i]; n += 2; }
    return std::sqrt(e / std::max<size_t>(1, n));
}
static double db(double v) { return 20 * std::log10(v + 1e-12); }
static double tone(const Buf& b, double f, double from, double to)
{
    const size_t a = size_t(from * SR), z = std::min(b.size(), size_t(to * SR));
    double re = 0, im = 0;
    for (size_t i = a; i < z; i++) { const double w = .5 - .5 * std::cos(2 * M_PI * double(i - a) / double(z - a)); re += b[i] * w * std::cos(2 * M_PI * f * i / SR); im += b[i] * w * std::sin(2 * M_PI * f * i / SR); }
    return 4 * std::sqrt(re * re + im * im) / double(z - a);
}
// mean frequency over a stretch, from rising zero crossings
static double pitch(const Buf& b, double from, double to)
{
    double first = -1, last = -1; int n = 0;
    for (size_t i = size_t(from * SR) + 1; i < size_t(to * SR); i++) if (b[i - 1] <= 0 && b[i] > 0) { const double x = i - 1 + b[i - 1] / double(b[i - 1] - b[i]); if (first < 0) first = x; else n++; last = x; }
    return n > 0 ? SR * n / (last - first) : 0;
}
static Stereo burst(float f, float amp, float at, float len, float total)
{
    Stereo s = sine(f, amp, total);
    for (size_t i = 0; i < s.l.size(); i++) { const float t = i / SR - at; const float g = t < 0 || t > len ? 0.f : std::min(1.f, std::min(t * 500.f, (len - t) * 500.f)); s.l[i] *= g; s.r[i] *= g; }
    return s;
}
// the period at which a signal repeats itself (autocorrelation peak), in seconds
static double period(const Buf& b, double from, double to, double lo, double hi)
{
    const size_t a = size_t(from * SR), z = size_t(to * SR); double best = 0, bv = -1;
    std::vector<double> c;
    for (size_t lag = size_t(lo * SR); lag <= size_t(hi * SR); lag++) { double s = 0, e = 0, f = 0; for (size_t i = a; i + lag < z; i += 3) { s += double(b[i]) * b[i + lag]; e += double(b[i]) * b[i]; f += double(b[i + lag]) * b[i + lag]; } const double v = s / std::sqrt(e * f + 1e-20); if (v > bv + .01) { bv = v; best = lag / double(SR); } }
    return best;
}
static double jolt(const Stereo& s, size_t from, size_t to)
{
    double m = 0;
    for (size_t i = std::max<size_t>(from, 2); i < to && i < s.l.size(); i++) m = std::max(m, std::max(std::fabs(double(s.l[i]) - 2.0 * s.l[i - 1] + s.l[i - 2]), std::fabs(double(s.r[i]) - 2.0 * s.r[i - 1] + s.r[i - 2])));
    return m;
}
static const Sets kWet = {{pBlend, 100}, {pGlitch, 0}, {pDirection, 0}, {pFade, 100}, {pWindow, 100}};     // the bare loop, held

// The lone-step test: every second difference against the median of the 440 samples around it.
struct Lone { double ratio = 0; size_t at = 0; };
static Lone lone(const Buf& b, size_t from, size_t to)
{
    Lone w; std::vector<double> d; d.reserve(b.size());
    d.assign(b.size(), 0); for (size_t i = 2; i < b.size(); i++) d[i] = std::fabs(double(b[i]) - 2.0 * b[i - 1] + b[i - 2]);
    std::vector<double> m;
    for (size_t i = std::max<size_t>(from, 230); i + 230 < std::min(to, b.size()); i++) {
        if (d[i] < .0006 * 3) continue;
        m.assign(d.begin() + long(i) - 220, d.begin() + long(i) + 220);
        std::nth_element(m.begin(), m.begin() + 220, m.end());
        const double r = d[i] / (m[220] + 1e-9 + .0003);
        if (r > w.ratio) { w.ratio = r; w.at = i; }
    }
    return w;
}
static void clickTest(const char* name, const Sets& base, int param, float a, float b, double limit = 6.0)
{
    Stereo in = sine(220.f, .2f, 6.f);
    for (size_t i = 0; i < 6615; i++) { const float g = .5f - .5f * std::cos(3.14159265f * i / 6615.f); in.l[i] *= g; in.r[i] *= g; }      // no corner of its own on the tape
    auto go = [&](bool move, float v) {
        Host h; setAll(h, base); h.set(param, v);
        return h.run(in, 64, [&](size_t s) { if (move && s > 44100) h.set(param, ((s / 11008) & 1) ? b : a); });
    };
    const Lone moved = lone(go(true, a).l, 3000, 1 << 30), sa = lone(go(false, a).l, 3000, 1 << 30), sb = lone(go(false, b).l, 3000, 1 << 30);
    const double still = std::max(sa.ratio, sb.ratio);
    double loud = 0; { Host h; setAll(h, base); loud = rms(h.run(in), 1, 6); }
    if (loud < .01) { check(false, "click test is silent", loud); return; }
    char what[110]; std::snprintf(what, sizeof what, "click: %s (standing still %.1f, at %.3f s)", name, still, moved.at / SR);
    if (still > 6) std::printf("       still: %.1f at %.4f, %.1f at %.4f\n", sa.ratio, sa.at / SR, sb.ratio, sb.at / SR);
    check(moved.ratio < std::max(limit, still * 1.35), what, moved.ratio);
}

int main()
{
    mpc::ScopedDenormalsOff noDenormals;
    std::printf("== dry path\n");
    {
        const Stereo in = guitar(2.f);
        Host h; h.set(pEngage, 0); h.run(silence(.1f)); const Stereo o = h.run(in, 97);
        check(o.l == in.l && o.r == in.r, "bypassed: bit-exact");
        Host z; z.set(pBlend, 0); z.set(pDuck, 0); z.run(silence(1.f)); const Stereo o2 = z.run(in, 301);
        double d = 0; for (size_t i = 0; i < in.l.size(); i++) d = std::max(d, std::fabs(double(o2.l[i]) - in.l[i]));
        check(d < 1e-5, "Blend 0: the dry sound (largest difference)", d);
        Host q; check(peak(q.run(silence(3.f))) == 0.f, "silent input: silence");
    }
    std::printf("== threshold and grabbing\n");
    {
        for (float th : {-40.f, -20.f, -6.f}) for (float amp : {.05f, .25f, .8f}) {
            Host h; setAll(h, kWet); h.set(pThreshold, th);
            h.run(burst(300, amp, .1f, .5f, 1.f));
            const bool want = 20 * std::log10(amp) > th;
            char what[96]; std::snprintf(what, sizeof what, "threshold %.0f dB, input %.0f dB: %s", th, 20 * std::log10(amp), want ? "grabs" : "stays quiet");
            check((h.p->core().grabs() > 0) == want, what, h.p->core().grabs());
        }
        Host o; setAll(o, kWet); o.set(pThreshold, -60); o.run(burst(300, .0008f, .1f, .5f, 1.f));
        check(o.p->core().grabs() > 0, "Threshold Open grabs a whisper", o.p->core().grabs());
        Host n; setAll(n, kWet); n.set(pThreshold, 0); n.run(burst(300, .4f, .1f, .5f, 1.f));
        const uint32_t g0 = n.p->core().grabs(); n.set(pGrab, 1); n.run(burst(300, .4f, 0, .9f, 1.f));
        check(g0 == 0 && n.p->core().grabs() == 1, "Grab key takes a piece by hand", n.p->core().grabs());
        Host d; d.run(drums(4.f)); check(d.p->core().grabs() >= 7 && d.p->core().grabs() <= 20, "drums, 4 s: a grab on the hits", d.p->core().grabs());
        // from the hit / from just before it
        auto first = [&](float from) { Host h; setAll(h, kWet); h.set(pThreshold, -10); h.set(pFrom, from); Stereo in = burst(300, .1f, 0, 1.f, 3.f); const Stereo b = burst(700, .5f, 1.f, 1.f, 3.f); for (size_t i = 0; i < in.l.size(); i++) { in.l[i] += b.l[i]; in.r[i] += b.r[i]; } const Stereo o = h.run(in); return std::make_pair(tone(o.l, 300, 2.2, 2.9), tone(o.l, 700, 2.2, 2.9)); };
        const auto hit = first(0), bef = first(1);
        check(hit.second > hit.first * 20, "Grab From The Hit: the new sound loops", hit.second);
        check(bef.first > bef.second * 20 && bef.first > .02, "Grab From Just Before: what came before it loops", bef.first);
        for (bool playing : {true, false}) {
            Host g; setAll(g, kWet); g.bpm = 120; g.playing = playing; g.set(pGrid, 4); g.set(pTape, 50); g.run(sine(200, .3f, 8.2f));
            check(std::abs(int(g.p->core().grabs()) - 16) <= 1, playing ? "Auto Grab 1/4 at 120, playing: 16 grabs in 8 s" : "Auto Grab 1/4 at 120, stopped: 16 grabs in 8 s", g.p->core().grabs());
        }
    }
    std::printf("== window, seek, tape, rate\n");
    {
        // noise on the tape: the loop's period is the window
        Buf nb(size_t(6 * SR), 0.f); unsigned s = 7; for (size_t i = 4410; i < 88200; i++) { s = s * 1103515245u + 12345u; nb[i] = .4f * (float((s >> 9) & 0xffff) / 32768.f - 1.f); }
        const Stereo noise = mono(nb);
        const double T = am::tapeSeconds(.8f);
        for (float w : {0.f, 50.f, 100.f}) {
            Host h; setAll(h, kWet); h.set(pWindow, w);
            const Stereo o = h.run(noise); const double want = T * (.25 + .75 * w * .01), got = period(o.l, 3, 4.5, .03, .4);
            char what[96]; std::snprintf(what, sizeof what, "Window %.0f: loop length (want %.4f s)", w, want);
            check(std::fabs(got - want) < .0006 || std::fabs(got - 2 * want) < .0006, what, got);
        }
        for (int r = 0; r < 3; r++) {
            Host h; setAll(h, kWet); h.set(pWindow, 0); h.set(pRate, float(r)); h.set(pTape, 70);
            const Stereo o = h.run(noise); const double want = am::tapeSeconds(.7f) * .25 * (1 << r), got = period(o.l, 3, 4.5, want * .6, want * 1.5);
            char what[96]; std::snprintf(what, sizeof what, "Rate %s: %dx the tape time (want %.4f s)", r == 0 ? "48" : r == 1 ? "24" : "12", 1 << r, want);
            check(std::fabs(got - want) < .0012, what, got);
        }
        for (int k = 1; k < am::kSyncs; k++) {
            Host h; setAll(h, kWet); h.bpm = 125; h.set(pSync, float(k)); const Stereo o = h.run(noise);
            double want = am::syncBeats(k) * 60 / 125; while (want * SR > am::kCells) want *= .5;
            const double got = want > .02 ? period(o.l, 3, 5.5, want * .7, want * 1.3) : period(o.l, 3, 4, want * .7, want * 1.3);
            char what[96]; std::snprintf(what, sizeof what, "Tape Sync %d at 125 bpm (want %.4f s)", k, want);
            check(std::fabs(got - want) < .001, what, got);
        }
        // seek: a rising row of tones on the tape, the window picks one
        double prev = 0; bool up = true; double lo = 0;
        for (float k : {0.f, 50.f, 100.f}) {
            Host h; setAll(h, kWet); h.set(pSeek, k); h.set(pWindow, 0); h.set(pTape, 95);
            Stereo in = silence(4.f); double ph = 0; for (size_t i = 4410; i < 66150; i++) { const double t = (i - 4410) / SR; ph += (300 + 900 * t) / SR; in.l[i] = in.r[i] = .4f * float(std::sin(6.283185307 * ph)); }
            const double f = pitch(h.run(in).l, 2.5, 3.9); if (f < prev * 1.15) up = false; prev = f; if (k == 0) lo = f;
        }
        check(up, "Seek moves the window along the tape (pitch at the end / start)", prev / lo);
        for (int m = 1; m < 3; m++) {
            Host h; setAll(h, kWet); h.set(pMode, float(m)); h.set(pWindow, 0); h.set(pTape, 80); h.set(pSeek, 50); h.set(pSweep, 45);
            int lowest = 1 << 30, highest = 0; h.run(noise, 256, [&](size_t) { if (auto* v = h.p->core().playing()) { lowest = std::min(lowest, v->start); highest = std::max(highest, v->start); } });
            const double span = double(highest - lowest) / (T * SR * .75);
            check(span > .8, m == 1 ? "Mode Sweep: the window travels (share of the tape)" : "Mode Random: the window lands anywhere (share of the tape)", span);
            Host f; setAll(f, kWet); f.set(pMode, float(m)); f.set(pRoam, 0); f.set(pWindow, 0); f.set(pSeek, 50); int a = -1; bool same = true;
            f.run(noise, 256, [&](size_t) { if (auto* v = f.p->core().playing()) { if (a >= 0 && v->start != a) same = false; a = v->start; } });
            check(same, "  Roam 0: it stays at Seek", a);
        }
    }
    std::printf("== direction, bend, speed\n");
    {
        // a rising sweep on the tape: forward rises, reverse falls, both ways does both
        Stereo in = silence(4.f); double ph = 0; for (size_t i = 4410; i < 48510; i++) { const double t = (i - 4410) / SR; ph += (300 + 1600 * t) / SR; in.l[i] = in.r[i] = .4f * float(std::sin(6.283185307 * ph)); }
        for (int d = 0; d < 3; d++) {
            Host h; setAll(h, kWet); h.set(pDirection, float(d)); h.set(pTape, 86);
            const Stereo o = h.run(in); int up = 0, down = 0; double last = 0;
            for (double t = 1.5; t < 3.9; t += .03) { const double f = pitch(o.l, t, t + .03); if (last > 0) { if (f > last + 8) up++; else if (f < last - 8) down++; } last = f; }
            const double share = double(up) / std::max(1, up + down);
            check(d == 0 ? share > .8 : d == 1 ? share < .2 : share > .3 && share < .7, d == 0 ? "Forward (share of rising steps)" : d == 1 ? "Reverse" : "Both Ways", share);
        }
        for (int k = 0; k < 5; k++) {
            Host h; setAll(h, kWet); h.set(pSpeed, float(k)); const Stereo o = h.run(burst(400, .4f, .1f, 2.f, 4.f));
            const double f = pitch(o.l, 2.6, 3.9), want = 400 * am::speedOf(k);
            check(std::fabs(f / want - 1) < .06, "Speed x1/4 .. x4 (pitch in Hz)", f);
        }
        for (int o = -6; o <= 6; o++) {
            if (o == 0 || o < -3) continue;
            // the end of the climb: seven rungs, the last one is the whole interval
            float knob = 0; for (float b = -1; b <= 1; b += .001f) if (std::fabs(am::bendOctaves(b) - o) < std::fabs(am::bendOctaves(knob) - o)) knob = b;
            Host h; setAll(h, kWet); h.set(pShape, 2); h.set(pBend, knob * 100); h.set(pTape, 84); double top = 0;
            h.run(burst(100, .4f, .1f, 2.f, 6.f), 64, [&](size_t) { if (auto* v = h.p->core().playing()) top = o > 0 ? std::max(top, v->speed) : (top == 0 ? v->speed : std::min(top, v->speed)); });
            char what[80]; std::snprintf(what, sizeof what, "Bend %+d octaves: tape speed at the end", o);
            check(std::fabs(std::log2(top) - o) < .02, what, top);
        }
        check(std::fabs(am::bendOctaves(1) - 6) < 1e-6 && std::fabs(am::bendOctaves(-1) + 6) < 1e-6 && am::bendOctaves(0) == 0, "Bend reaches 6 octaves both ways, none at noon", am::bendOctaves(1));
        for (int shape = 0; shape < 3; shape++) {
            Host h; setAll(h, kWet); h.set(pBend, 60); h.set(pLock, 1); h.set(pShape, float(shape)); h.set(pTape, 90); bool whole = true; double most = 0; int n = 0;
            h.run(burst(200, .4f, .1f, 2.f, 6.f), 16, [&](size_t) { if (auto* v = h.p->core().playing()) { const double c = std::log2(v->speed), off = std::fabs(c - std::floor(c + .5)); if (v->speedMul == 1.0 || std::fabs(v->speedMul - 1) < 1e-9) { n++; if (off > .01) whole = false; } most = std::max(most, c); } });
            check(whole && n > 200 && most > 1.9, "Bend Lock Octaves: the tape only stands on whole octaves (highest)", most);
        }
    }
    std::printf("== glitch, erode, fade, freeze\n");
    {
        auto diff = [](const Stereo& a, const Stereo& b) { double e = 0, r = 0; for (size_t i = 0; i < a.l.size(); i++) { e += double(a.l[i] - b.l[i]) * (a.l[i] - b.l[i]); r += double(a.l[i]) * a.l[i]; } return 10 * std::log10(e / (r + 1e-20) + 1e-20); };
        const Stereo in = guitar(6.f);
        double prev = 1; bool more = true;
        for (float g : {0.f, 25.f, 100.f}) {                        // how well the loop still repeats itself
            Host h; setAll(h, kWet); h.set(pGlitch, g); h.set(pFreeze, 0); h.set(pThreshold, -20); h.set(pTape, 80);
            Stereo one = guitar(.5f); Stereo pad = silence(5.f); one.l.insert(one.l.end(), pad.l.begin(), pad.l.end()); one.r.insert(one.r.end(), pad.r.begin(), pad.r.end());
            const Stereo o = h.run(one); const size_t lag = size_t(std::floor(h.p->core().playing() ? h.p->core().playing()->passLen + .5 : 1));
            double c = 0, a = 0, b = 0; for (size_t i = 88200; i + lag < o.l.size(); i++) { c += double(o.l[i]) * o.l[i + lag]; a += double(o.l[i]) * o.l[i]; b += double(o.l[i + lag]) * o.l[i + lag]; }
            const double k = c / std::sqrt(a * b + 1e-20); if (k > prev - (g > 0 ? .02 : -.1)) more = false; prev = k;
            std::printf("       glitch %.0f: likeness of one pass to the next %.3f\n", g, k);
            if (g == 0) check(k > .99, "Glitch 0: every pass is the same", k);
        }
        check(more, "more Glitch, less repetition", prev);
        for (int ty = 0; ty < 3; ty++) {
            Host a; setAll(a, kWet); a.set(pThreshold, -20); Host b; setAll(b, kWet); b.set(pThreshold, -20); b.set(pErode, 60); b.set(pRot, float(ty));
            Stereo one = guitar(.5f); Stereo pad = silence(9.f); one.l.insert(one.l.end(), pad.l.begin(), pad.l.end()); one.r.insert(one.r.end(), pad.r.begin(), pad.r.end());
            const Stereo x = a.run(one), y = b.run(one);
            auto part = [&](double from) { double e = 0, r = 0; for (size_t i = size_t(from * SR); i < size_t((from + 1) * SR); i++) { e += double(x.l[i] - y.l[i]) * (x.l[i] - y.l[i]); r += double(x.l[i]) * x.l[i]; } return 10 * std::log10(e / r + 1e-20); };
            const double early = part(.6), late = part(8);
            check(late > early + 3 && late > -25 && rms(y, 8, 9) > .003, ty == 0 ? "Erode Both: worse with every pass (difference dB, late)" : ty == 1 ? "Erode Bits" : "Erode Wear", late);
            std::printf("       early %.1f dB, late %.1f dB; level late %.4f of %.4f\n", early, late, rms(y, 8, 9), rms(x, 8, 9));
        }
        for (float f : {0.f, 30.f, 60.f}) {
            Host h; setAll(h, kWet); h.set(pFade, f); h.set(pTape, 70); const Stereo o = h.run(burst(400, .4f, .1f, .4f, 12.f));
            size_t start = 0; for (size_t i = 0; i < o.l.size(); i++) if (std::fabs(o.l[i]) > .1f) { start = i; break; }
            size_t end = start; for (size_t i = start; i < o.l.size(); i++) if (std::fabs(o.l[i]) > .4f * .001f) end = i;
            const double want = am::fadeSeconds(f * .01f) + .8 * am::tapeSeconds(.7f); char what[80]; std::snprintf(what, sizeof what, "Fade %.0f: time to -60 dB (want %.2f s)", f, want);
            check(std::fabs((end - start) / SR / want - 1) < .15, what, (end - start) / SR);
        }
        Host h; setAll(h, kWet); const Stereo o = h.run(burst(400, .4f, .1f, .6f, 60.f));
        check(std::fabs(db(rms(o, 55, 60)) - db(rms(o, 2, 5))) < .3, "Fade full: the loop holds for a minute (dB change)", db(rms(o, 55, 60)) - db(rms(o, 2, 5)));
        Host z; setAll(z, kWet); z.set(pThreshold, -20); z.set(pFade, 30); Stereo two = burst(400, .4f, .1f, .6f, 6.f); const Stereo later = burst(900, .4f, 3.f, .6f, 6.f); for (size_t i = 0; i < two.l.size(); i++) { two.l[i] += later.l[i]; two.r[i] += later.r[i]; }
        const Stereo fz = z.run(two, 64, [&](size_t s) { if (s >= 26460 && s < 26530) z.set(pFreeze, 1); });
        check(rms(fz, 4, 5.9) > .15 && std::fabs(pitch(fz.l, 4, 5.9) / 400 - 1) < .03, "Freeze keeps its loop and lets nothing new in (pitch)", pitch(fz.l, 4, 5.9));
        Host y; setAll(y, kWet); y.set(pThreshold, 0); const Stereo yo = y.run(sine(500, .3f, 3.f), 64, [&](size_t s) { if (s >= 44100 && s < 44170) y.set(pFreeze, 1); });
        check(rms(yo, 0, 1) < 1e-4 && rms(yo, 1.5, 2.9) > .1 && std::fabs(pitch(yo.l, 1.5, 2.9) / 500 - 1) < .05, "Freeze with nothing sounding takes what was just played (pitch)", pitch(yo.l, 1.5, 2.9));
        (void)diff; (void)in;
    }
    std::printf("== more\n");
    {
        const Stereo in = guitar(4.f);
        Host a; setAll(a, kWet); Host b; setAll(b, kWet); b.set(pTone, 20); const Stereo x = a.run(in), y = b.run(in);
        double hx = 0, hy = 0; for (double f = 1500; f < 5000; f *= 1.07) { hx += tone(x.l, f, 1, 4); hy += tone(y.l, f, 1, 4); }
        check(hy < hx * .3, "Tone darkens the loop (highs, against open)", hy / hx);
        Host w; setAll(w, kWet); w.set(pWidth, 100); const Stereo wo = w.run(in); double lr = 0, ll = 0, rr = 0; for (size_t i = 44100; i < wo.l.size(); i++) { lr += double(wo.l[i]) * wo.r[i]; ll += double(wo.l[i]) * wo.l[i]; rr += double(wo.r[i]) * wo.r[i]; }
        check(lr / std::sqrt(ll * rr) < .8 && std::fabs(10 * std::log10(ll / rr)) < 1.5, "Width parts left from right (likeness)", lr / std::sqrt(ll * rr)); check(std::fabs(10 * std::log10(ll / rr)) < 1.5, "  and keeps them level (dB)", 10 * std::log10(ll / rr));
        check(x.l == x.r, "Width 0, mono in: mono out");
        Host d; d.set(pBlend, 50); d.set(pDuck, 100); d.set(pGlitch, 0); d.set(pFade, 100); d.set(pTone, 0); d.set(pFrom, 0); d.set(pTape, 70); const Stereo dk = d.run(sine(3000, .3f, 3.f));
        check(tone(dk.l, 3000, 2, 3) < .06, "Duck 100: the loop takes the dry sound's place", tone(dk.l, 3000, 2, 3));
    }
    std::printf("== bends\n");
    for (int prog : {0, 4, 14, 26}) {
        const Stereo in = guitar(4.f);
        Host a; a.program(prog); Host b; b.program(prog); for (int i = bSplice; i < bBend; i++) b.set(i, 100);
        const Stereo x = a.run(in), y = b.run(in);
        check(x.l == y.l && x.r == y.r, "Bend off: bit-identical with every bend knob up (program)", prog);
    }
    for (int i = bSplice; i < bBend; i++) {
        const Stereo in = guitar(4.f); const Sets base = {{pBlend, 100}, {pGlitch, 0}, {pFade, 80}};
        Host a; setAll(a, base); Host b; setAll(b, base); b.set(bBend, 1); b.set(i, 80);
        const Stereo x = a.run(in), y = b.run(in); double e = 0, r = 0; for (size_t k = 0; k < x.l.size(); k++) { e += double(x.l[k] - y.l[k]) * (x.l[k] - y.l[k]); r += double(x.l[k]) * x.l[k]; }
        char what[64]; std::snprintf(what, sizeof what, "bend %d is heard (difference dB)", i - bSplice + 1);
        check(10 * std::log10(e / r + 1e-20) > -30 && finite(y), what, 10 * std::log10(e / r + 1e-20));
    }
    std::printf("== every program, extremes, robustness\n");
    {
        const int n = Host().p->numPrograms(); check(n >= 36, "programs", n);
        float worst = 0; bool ok = true; double quietest = 0; int qi = 0;
        for (int k = 0; k < n; k++) {
            Stereo in = guitar(6.f); const Stereo dr = drums(6.f); for (size_t i = 0; i < in.l.size(); i++) { in.l[i] = clampf2(in.l[i] + dr.l[i] * .7f); in.r[i] = in.l[i]; }
            Host h; h.bpm = 92; h.playing = true; h.program(k); const Stereo o = h.run(in); ok = ok && finite(o); worst = std::max(worst, peak(o)); const double l = db(rms(o, 1, 6)); if (l < quietest) { quietest = l; qi = k; }
        }
        check(ok && worst <= .991f, "every program finite and under full scale (highest peak)", worst); check(quietest > -30, "no program is silent (quietest, dB)", quietest); (void)qi;
        for (int k = 0; k < 8; k++) {
            unsigned s = 991u * unsigned(k + 1); auto rnd = [&]() { s = s * 1103515245u + 12345u; return float((s >> 9) & 0xffff) / 65536.f; };
            Host h; h.bpm = 137; h.playing = k & 1;
            Stereo in = guitar(60.f); const Stereo dr = drums(60.f); for (size_t i = 0; i < in.l.size(); i++) { in.l[i] = clampf2(in.l[i] + dr.l[i]); in.r[i] = in.l[i]; }
            const Stereo o = h.run(in, 160, [&](size_t at) { if (at % 8000 == 0) for (int p = 0; p < kCount; p++) if (p != pEngage && (k > 1 || rnd() < .3f)) { const auto& q = h.p->param(p); const float r = rnd(); h.set(p, q.min + (q.max - q.min) * (k < 4 ? r : r < .4f ? 0.f : r > .6f ? 1.f : r)); } });
            char what[64]; std::snprintf(what, sizeof what, "60 s of random knobs, seed %d: finite, peak", k); check(finite(o) && peak(o) <= .991f, what, peak(o));
        }
        Host h; Stereo in = guitar(1.f); in.l[500] = std::nanf(""); in.r[900] = INFINITY; in.l[1500] = 1e30f; h.run(in);
        check(finite(h.run(guitar(1.f))), "NaN / Inf / huge input does not stick");
        Host a, b; const Stereo g = guitar(3.f); const Stereo x = a.run(g, 32), y = b.run(g, 512), z = Host().run(g, 77); double d = 0; for (size_t i = 0; i < x.l.size(); i++) d = std::max(d, std::max(std::fabs(double(x.l[i]) - y.l[i]), std::fabs(double(x.l[i]) - z.l[i])));
        check(d == 0, "same sound at 32, 77 and 512 frame blocks (largest difference)", d);
        Host r1, r2; const Stereo q1 = r1.run(g, 64), q2 = r2.run(g, 64, [&](size_t s) { if (s % 20000 < 64) r2.p->reset(); }); check(q1.l == q2.l, "reset() changes nothing that sounds");
    }
    std::printf("== clicks (lone steps on a quiet sine, limit 6 or what the setting does standing still)\n");
    {
        const Sets b = {{pBlend, 60}, {pGlitch, 0}, {pFade, 70}, {pTape, 72}};
        const Sets held = {{pBlend, 100}, {pGlitch, 0}, {pFade, 100}, {pTape, 72}, {pFreeze, 1}};
        clickTest("nothing, tape running", b, pTone, 100, 100);
        clickTest("Output", b, pOutput, 0, -12); clickTest("Window", b, pWindow, 0, 100); clickTest("Window, held", held, pWindow, 0, 100);
        clickTest("Glitch", b, pGlitch, 0, 100); clickTest("Glitch full", held, pGlitch, 100, 90); clickTest("Bend", b, pBend, -40, 40); clickTest("Bend held", held, pBend, 0, 30);
        clickTest("Erode", b, pErode, 0, 30, 12); clickTest("Seek", held, pSeek, 0, 100);
        clickTest("Mode", held, pMode, 0, 2); clickTest("Mode sweep", held, pMode, 0, 1); clickTest("Fade", b, pFade, 0, 100); clickTest("Threshold", b, pThreshold, 0, -40); clickTest("Rate", b, pRate, 0, 1); clickTest("Rate 12", held, pRate, 0, 2, 9);
        clickTest("Input", b, pInput, -12, 12); clickTest("Blend", b, pBlend, 0, 100); clickTest("Engage", b, pEngage, 1, 0); clickTest("Freeze", b, pFreeze, 0, 1);
        clickTest("Bend Lock", {{pBlend, 60}, {pGlitch, 0}, {pBend, 40}, {pFade, 80}}, pLock, 0, 1); clickTest("Direction", held, pDirection, 0, 1); clickTest("Direction both", held, pDirection, 0, 2); clickTest("Grab", b, pGrab, 0, 1);
        clickTest("Tape", held, pTape, 60, 80); clickTest("Tape Sync", held, pSync, 5, 7); clickTest("Grab From", b, pFrom, 0, 1); clickTest("Auto Grab", b, pGrid, 0, 6); clickTest("Sweep Time", {{pMode, 1}, {pBlend, 100}, {pGlitch, 0}, {pFade, 100}}, pSweep, 0, 60);
        clickTest("Roam", {{pMode, 2}, {pBlend, 100}, {pGlitch, 0}, {pFade, 100}}, pRoam, 0, 100); clickTest("Bend Shape", {{pBend, 20}, {pBlend, 100}, {pGlitch, 0}, {pFade, 100}}, pShape, 0, 1); clickTest("Speed", held, pSpeed, 1, 3);
        clickTest("Tone", held, pTone, 100, 20); clickTest("Width", held, pWidth, 0, 100); clickTest("Duck", b, pDuck, 0, 100);
        const Sets bent = {{bBend, 1}, {pBlend, 100}, {pGlitch, 0}, {pFade, 100}, {pTape, 76}};
        clickTest("Bent", {{bStretch, 50}, {bMagnet, 50}, {pBlend, 100}, {pGlitch, 0}, {pFade, 100}}, bBend, 0, 1);
        clickTest("Magnet", bent, bMagnet, 0, 80); clickTest("Stretch", bent, bStretch, 0, 80); clickTest("Crosstalk", bent, bCross, 0, 80); clickTest("Pinch", bent, bPinch, 0, 80); clickTest("Leak", bent, bLeak, 0, 80);
    }
    std::printf("\n%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
