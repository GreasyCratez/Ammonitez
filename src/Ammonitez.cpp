// Ammonitez - an automatic glitcher: it always records, grabs what crosses a threshold and winds through that piece of
// tape back and forth, bending, stuttering and wearing it out. The sound is made in am_engine.h (signal flow there); this
// file is the front panel: parameters, read-outs and programs.
//
// SPDX-License-Identifier: MIT, (c) 2026 GreasyCratez.
#include "mpc_plugin.h"
#include "gc_preset_report.h"
#include "am_engine.h"

#include <cstdio>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace {
// Order and ids are permanent once released.
enum P {
    pOutput, pWindow, pGlitch, pBend, pErode, pSeek, pMode, pFade, pThreshold, pRate, pInput, pBlend,     // the pedal's face
    pEngage, pFreeze, pLock, pDirection, pGrab,                                                          // the deck
    pTape, pSync, pFrom, pGrid, pSweep, pRoam, pShape, pSpeed, pRot, pTone, pWidth, pDuck,               // MORE
    bSplice, bMagnet, bStretch, bCross, bPinch, bAddress, bLeak, bBend, kCount
};
}

class Ammonitez : public mpc::Plugin {
    am::Engine engine;
public:
    static mpc::PluginInfo info()
    {
        mpc::PluginInfo i;
        i.name = "Ammonitez"; i.vendor = "GreasyCratez"; i.uniqueId = MPC_FOURCC('A', 'm', 'n', 'z');   // == "uid" in plugin.json
        i.version = 1000; i.isInstrument = false; i.numInputs = 2; i.numOutputs = 2; i.sendsMidi = false; i.wantsMidi = false;
        i.tailSamples = 0;
        return i;
    }

    Ammonitez() : mpc::Plugin(info())
    {
        auto pct = [&](const char* id, const char* name, float def) { addParam(mpc::floatParam(id, name, 0, 100, def, "", 1)); };
        auto key = [&](const char* id, const char* name, bool def) { addParam(mpc::boolParam(id, name, def)); };
        addParam(mpc::floatParam("output", "Output", -24, 12, 0, "", 1));
        pct("window", "Window", 45);
        pct("glitch", "Glitch", 22);
        addParam(mpc::floatParam("bend", "Bend", -100, 100, 0, "", 1));
        pct("erode", "Erode", 0);
        pct("seek", "Seek", 0);
        addParam(mpc::choiceParam("mode", "Mode", {"Fixed", "Sweep", "Random"}, 0));
        pct("fade", "Fade", 48);
        addParam(mpc::floatParam("threshold", "Threshold", -60, 0, -30, "", 1));
        addParam(mpc::choiceParam("rate", "Rate", {"48", "24", "12"}, 0));
        addParam(mpc::floatParam("input", "Input", -12, 24, 0, "", 1));
        pct("blend", "Blend", 50);
        key("engage", "Engage", true);
        key("freeze", "Freeze", false);
        addParam(mpc::choiceParam("bend_lock", "Bend Lock", {"Free", "Octaves"}, 0));
        addParam(mpc::choiceParam("direction", "Direction", {"Forward", "Reverse", "Both Ways"}, 2));
        key("grab", "Grab", false);
        pct("tape", "Tape", 80);
        addParam(mpc::choiceParam("tape_sync", "Tape Sync", {"Free", "1/2", "1/4 dot", "1/4", "1/8 dot", "1/8", "1/8 trip", "1/16", "1/16 trip", "1/32", "1/64"}, 0));
        addParam(mpc::choiceParam("grab_from", "Grab From", {"The Hit", "Just Before"}, 0));
        addParam(mpc::choiceParam("auto_grab", "Auto Grab", {"On Hits", "2 Bars", "1 Bar", "1/2", "1/4", "1/8 dot", "1/8", "1/16"}, 0));
        pct("sweep_time", "Sweep Time", 50);
        pct("roam", "Roam", 100);
        addParam(mpc::choiceParam("bend_shape", "Bend Shape", {"Each Pass", "Long Slide", "Climb"}, 0));
        addParam(mpc::choiceParam("speed", "Speed", {"x1/4", "x1/2", "x1", "x2", "x4"}, 2));
        addParam(mpc::choiceParam("erode_type", "Erode Type", {"Both", "Bits", "Wear"}, 0));
        pct("tone", "Tone", 100);
        pct("width", "Width", 0);
        pct("duck", "Duck", 45);
        pct("b_splice", "Splice", 0);
        pct("b_magnet", "Magnet", 0);
        pct("b_stretch", "Stretch", 0);
        pct("b_cross", "Crosstalk", 0);
        pct("b_pinch", "Pinch", 0);
        pct("b_address", "Address", 0);
        pct("b_leak", "Leak", 0);
        key("b_bend", "Bent", false);
        programs();
    }

    void prepare(double rate, int) override { rate_ = rate > 0 ? rate : 44100.0; engine.prepare(float(rate_)); }
    void reset() override { engine.reset(); }

    static const char* time(char* s, size_t n, double sec)
    {
        if (sec >= 1) std::snprintf(s, n, "%.2f s", sec);
        else std::snprintf(s, n, sec >= .0995 ? "%.0f ms" : "%.1f ms", sec * 1000);
        return s;
    }
    bool formatValue(int i, float v, std::string& out) override
    {
        char s[40];
        const int n = int(std::floor(v + .5f));
        switch (i)
        {
        case pOutput: case pInput: std::snprintf(s, sizeof s, v > .04f ? "+%.1f dB" : v < -.04f ? "%.1f dB" : "0.0 dB", double(v)); break;
        case pWindow: std::snprintf(s, sizeof s, "%.1f of 8", 2.0 + .06 * double(v)); break;                       // how many of the eight lamps
        case pBend:
        {
            const double o = am::bendOctaves(v * .01f);
            if (std::fabs(o) < .02) std::snprintf(s, sizeof s, "Off"); else std::snprintf(s, sizeof s, "%+.2f oct", o);
            break;
        }
        case pFade: if (v >= 98.5f) std::snprintf(s, sizeof s, "Forever"); else time(s, sizeof s, am::fadeSeconds(v * .01f)); break;
        case pThreshold: if (v <= -59.5f) std::snprintf(s, sizeof s, "Open"); else std::snprintf(s, sizeof s, "%.0f dB", double(v)); break;
        case pTape: time(s, sizeof s, am::tapeSeconds(v * .01f)); break;
        case pSweep: time(s, sizeof s, am::sweepSeconds(v * .01f)); break;
        case pRate: std::snprintf(s, sizeof s, n <= 0 ? "48 kHz" : n == 1 ? "24 kHz" : "12 kHz"); break;
        case pBlend: if (n <= 0) std::snprintf(s, sizeof s, "Dry"); else if (n >= 100) std::snprintf(s, sizeof s, "Wet"); else std::snprintf(s, sizeof s, "%d %%", n); break;
        case pTone: if (v >= 99.5f) std::snprintf(s, sizeof s, "Open"); else std::snprintf(s, sizeof s, "%.0f Hz", 250.0 * std::pow(72.0, v * .01)); break;
        case pGlitch: case pErode: case pSeek: case pRoam: case pWidth: case pDuck: std::snprintf(s, sizeof s, "%d %%", n); break;
        default:
            if (i >= bSplice && i < bBend) { if (n == 0) std::snprintf(s, sizeof s, "Off"); else std::snprintf(s, sizeof s, "%d %%", n); break; }
            return false;
        }
        out = s;
        return true;
    }

    am::Settings settings() const
    {
        auto U = [&](int i) { return get(i) * .01f; };
        auto dB = [&](int i) { return std::fabs(get(i)) < .02f ? 1.f : std::pow(10.f, get(i) * .05f); };
        am::Settings s;
        s.out = dB(pOutput); s.input = dB(pInput); s.threshDb = get(pThreshold);
        s.window = U(pWindow); s.glitch = U(pGlitch); s.bend = U(pBend); s.erode = U(pErode); s.seek = U(pSeek); s.fade = U(pFade); s.blend = U(pBlend);
        s.tape = U(pTape); s.sweep = U(pSweep); s.roam = U(pRoam); s.tone = U(pTone); s.width = U(pWidth); s.duck = U(pDuck);
        s.mode = getInt(pMode); s.rate = getInt(pRate); s.dir = getInt(pDirection); s.sync = getInt(pSync); s.from = getInt(pFrom); s.grid = getInt(pGrid);
        s.shape = getInt(pShape); s.speed = getInt(pSpeed); s.rot = getInt(pRot);
        s.engage = getBool(pEngage); s.freeze = getBool(pFreeze); s.grab = getBool(pGrab); s.lock = getInt(pLock) == 1;
        if (getBool(bBend))
        {
            s.splice = U(bSplice); s.magnet = U(bMagnet); s.stretch = U(bStretch); s.cross = U(bCross);
            s.pinch = U(bPinch); s.address = U(bAddress); s.leak = U(bLeak);
        }
        return s;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int n = ctx.numFrames;
        if (n <= 0 || ctx.numInputs < 1 || ctx.numOutputs < 1 || !ctx.inputs || !ctx.outputs) return;
        am::Settings s = settings();
        s.tempoValid = ctx.transport.tempoValid;
        s.ppqValid = ctx.transport.ppqValid;
        s.playing = ctx.transport.playing;
        s.bpm = s.tempoValid && ctx.transport.bpm > 20 && ctx.transport.bpm < 400 ? ctx.transport.bpm : 120.0;
        s.ppq = ctx.transport.ppqPos;
        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 && ctx.inputs[1] ? ctx.inputs[1] : inL;
        if (ctx.numOutputs > 1 && ctx.outputs[1]) engine.process(s, inL, inR, ctx.outputs[0], ctx.outputs[1], n);
        else
        {
            float spare[64];
            for (int at = 0; at < n; at += 64)
            {
                engine.process(s, inL + at, inR + at, ctx.outputs[0] + at, spare, std::min(64, n - at));
                s.ppq += 64.0 / sampleRateOr(44100.0) * s.bpm / 60.0;
            }
        }
    }
    double sampleRateOr(double d) const { return rate_ > 0 ? rate_ : d; }

    am::Engine& core() { return engine; }      // for the tests

private:
    double rate_ = 0;
    using Set = std::initializer_list<std::pair<int, float>>;
    void prog(const char* name, Set set)
    {
        std::vector<float> v((size_t)numParams(), 0.f);
        for (int i = 0; i < numParams(); i++) v[(size_t)i] = param(i).def;
        for (auto& p : set) v[(size_t)p.first] = p.second;
        addProgram(name, v);
    }
#include "am_programs.inc"
};
#ifndef AMMONITEZ_NO_ENTRY
GC_PLUGIN_ENTRY(Ammonitez)
#endif
