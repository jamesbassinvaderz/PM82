#include "Presets.h"

namespace pm
{
namespace
{
    // A small builder so each preset reads as one line of settings
    struct P
    {
        Preset p;
        P (const char* n, int cat, int g) { p.name = n; p.category = cat; p.genre = g; p.stabFriendly = cat == cStab || cat == cOrgan || cat == cPiano; }
        P& osc (int w1, int w2 = -1, float semi = 0, float fine = 0, float mix = 0.5f) { p.osc.w1 = w1; p.osc.w2 = w2; p.osc.semi2 = semi; p.osc.fine2 = fine; p.osc.mix = mix; return *this; }
        P& pw (float x) { p.osc.pw = x; return *this; }
        P& noise (float x) { p.osc.noise = x; return *this; }
        P& pitch (float semis, float ms) { p.osc.pitchEnv = semis; p.osc.pitchMs = ms; return *this; }
        P& amp (float a, float d, float s, float r) { p.synth.attack = a; p.synth.decay = d; p.synth.sustain = s; p.synth.release = r; return *this; }
        P& flt (float cut, float res, float env = 0, float key = 0.3f, int type = 0) { p.synth.cutoff = cut; p.synth.res = res; p.synth.fenv = env; p.synth.keyFollow = key; p.synth.filterType = type; return *this; }
        P& fenv (float a, float d, float s, float r) { p.synth.fA = a; p.synth.fD = d; p.synth.fS = s; p.synth.fR = r; return *this; }
        P& lfo (float rate, float depth, int dest) { p.synth.lfoRate = rate; p.synth.lfoDepth = depth; p.synth.lfoDest = dest; return *this; }
        P& sub (float x) { p.synth.sub = x; return *this; }
        P& drive (float x) { p.synth.drive = x; return *this; }
        P& mono (float glide) { p.synth.mono = true; p.synth.glide = glide; return *this; }
        P& uni (int n, float det) { p.synth.unison = n; p.synth.detune = det; return *this; }
        P& vel (float b) { p.synth.velBright = b; return *this; }
        P& lvl (float db) { p.synth.level = db; return *this; }
        P& dist (int t, float a) { p.fx.distType = t; p.fx.dist = a; return *this; }
        P& eq (float lo, float mid, float hi) { p.fx.eqLow = lo; p.fx.eqMid = mid; p.fx.eqHigh = hi; return *this; }
        P& comp (float x) { p.fx.comp = x; return *this; }
        P& chorus (float x) { p.fx.chorus = x; return *this; }
        P& phaser (float x) { p.fx.phaser = x; return *this; }
        P& flanger (float x) { p.fx.flanger = x; return *this; }
        P& delay (float mix, int time = 3, float fb = 0.35f) { p.fx.delay = mix; p.fx.delayTime = time; p.fx.feedback = fb; return *this; }
        P& width (float w) { p.fx.width = w; return *this; }
        P& space (float mix, float size = 0.5f) { p.fx.space = mix; p.fx.spaceSize = size; return *this; }
        P& stab (bool b) { p.stabFriendly = b; return *this; }
        operator Preset() const { return p; }
    };
    enum { LP = 0, BP = 1, HP = 2 };
    enum { PITCH = lfoPitch, FILT = lfoFilter, VOL = lfoVolume, PAN = lfoPan };
    enum { D116 = 0, D18T = 1, D18 = 2, D18D = 3, D14 = 4, D14D = 5, D12 = 6 };

    std::vector<Preset> build()
    {
        std::vector<Preset> v;
        auto add = [&] (const Preset& p) { v.push_back (p); };
        // ---------------- BASS ----------------
        add (P ("Garage Organ Bass", cBass, gUKG).osc (wHouseOrgan).amp (1, 260, 0.0f, 80).flt (2200, 0.2f, 0.25f).fenv (1, 180, 0, 80).sub (0.35f).mono (0).lvl (7.3f));
        add (P ("Speed Garage Wobble", cBass, gUKG).osc (wSaw, wSquare, -12, 0, 0.4f).amp (2, 300, 0.9f, 90).flt (420, 0.45f, 0.15f).lfo (4, 0.35f, FILT).sub (0.4f).drive (0.35f).mono (30).lvl (3.9f));
        add (P ("Bassline Wobble", cBass, gUKG).osc (wSquare, wSaw, 0, 7, 0.5f).amp (2, 300, 0.9f, 80).flt (500, 0.5f, 0.1f).lfo (6, 0.45f, FILT).drive (0.45f).dist (tubeDrive, 0.2f).mono (20).lvl (2.8f));
        add (P ("Garage Reese", cBass, gUKG).osc (wSaw, wSaw, 0, 14, 0.5f).uni (3, 10).amp (3, 300, 0.9f, 120).flt (700, 0.25f, 0.1f).sub (0.3f).mono (40).lvl (1.8f));
        add (P ("Sub Sine Bass", cBass, gUKG).osc (wSine).amp (2, 300, 1.0f, 80).flt (2000, 0.0f).sub (0.25f).mono (0).lvl (2.4f));
        add (P ("Niche Bass", cBass, gUKG).osc (wSaw, wSquare, 12, 0, 0.3f).amp (1, 220, 0.5f, 70).flt (900, 0.55f, 0.35f).fenv (1, 160, 0.2f, 70).drive (0.4f).dist (tubeDrive, 0.25f).mono (15).lvl (2.2f));
        add (P ("2-Step Pluck Bass", cBass, gUKG).osc (wTri, wSquare, 12, 0, 0.2f).amp (1, 180, 0.0f, 60).flt (1400, 0.3f, 0.3f).fenv (1, 120, 0, 60).sub (0.3f).lvl (-2.1f));
        add (P ("Deep House Bass", cBass, gHouse).osc (wSine, wTri, 12, 0, 0.25f).amp (2, 400, 0.6f, 100).flt (1200, 0.1f, 0.15f).fenv (1, 250, 0.2f, 80).sub (0.2f).mono (0).lvl (3.2f));
        add (P ("Tech House Rubber", cBass, gHouse).osc (wSquare).amp (1, 200, 0.2f, 60).flt (600, 0.55f, 0.45f).fenv (1, 90, 0, 60).sub (0.35f).mono (0).lvl (0.2f));
        add (P ("Acid Line", cBass, gHouse).osc (wSaw).amp (1, 250, 0.6f, 60).flt (350, 0.82f, 0.55f, 0.2f).fenv (1, 180, 0, 60).drive (0.3f).mono (60).dist (tubeDrive, 0.2f).delay (0.12f, D18D).lvl (-2.4f));
        add (P ("Piano House Bass", cBass, gHouse).osc (wHouseOrgan, wSine, -12, 0, 0.3f).amp (1, 350, 0.3f, 90).flt (1800, 0.15f, 0.2f).fenv (1, 220, 0, 80).mono (0).lvl (9.6f));
        add (P ("Rolling Trance Bass", cBass, gTrance).osc (wSaw).amp (1, 160, 0.1f, 50).flt (550, 0.35f, 0.35f).fenv (1, 110, 0, 50).sub (0.35f).lvl (-2.9f));
        add (P ("Hard House Donk", cBass, gTrance).osc (wTri, wSine, 12, 0, 0.3f).pitch (12, 25).amp (1, 160, 0.0f, 60).flt (900, 0.7f, 0.2f, 0.5f, BP).fenv (1, 100, 0, 60).drive (0.3f).lvl (2.3f));
        add (P ("Offbeat Saw Bass", cBass, gTrance).osc (wSaw, wSaw, 0, 9, 0.5f).amp (1, 200, 0.2f, 60).flt (800, 0.3f, 0.3f).fenv (1, 140, 0.1f, 60).sub (0.3f).lvl (-3.0f));
        add (P ("Reese Bass", cBass, gDnb).osc (wSaw, wSaw, 0, 24, 0.5f).uni (5, 18).amp (5, 300, 1.0f, 150).flt (650, 0.3f, 0.05f).lfo (0.3f, 0.15f, FILT).drive (0.35f).mono (30).width (1.2f).lvl (4.5f));
        add (P ("Neuro Growl", cBass, gDnb).osc (wSaw, wSquare, 12, 5, 0.5f).amp (2, 300, 1.0f, 100).flt (500, 0.6f, 0.1f).lfo (6, 0.55f, FILT).drive (0.6f).dist (foldDrive, 0.3f).mono (20).lvl (-0.7f));
        add (P ("Jungle Sub", cBass, gDnb).osc (wSine).pitch (4, 60).amp (1, 600, 0.5f, 200).flt (3000, 0.0f).drive (0.2f).mono (50).lvl (4.0f));
        add (P ("Liquid Bass", cBass, gDnb).osc (wTri, wSine, 12, 0, 0.3f).amp (3, 400, 0.7f, 150).flt (1500, 0.15f, 0.1f).sub (0.3f).mono (40).lvl (3.7f));

        // ---------------- STAB ----------------
        add (P ("Garage Organ Stab", cStab, gUKG).osc (wHouseOrgan).amp (1, 280, 0.0f, 120).flt (4000, 0.2f, 0.2f).fenv (1, 200, 0, 100).chorus (0.2f).space (0.15f).lvl (0.4f));
        add (P ("Speed Garage Stab", cStab, gUKG).osc (wSaw, wSquare, 12, 0, 0.3f).uni (4, 12).amp (1, 300, 0.0f, 150).flt (2500, 0.3f, 0.35f).fenv (1, 200, 0, 120).delay (0.15f, D18D).space (0.2f).lvl (-4.4f));
        add (P ("Bassline Chord Stab", cStab, gUKG).osc (wSquare, wSaw, 0, 8, 0.4f).uni (3, 10).amp (1, 250, 0.0f, 120).flt (3000, 0.25f, 0.3f).fenv (1, 160, 0, 100).drive (0.2f).lvl (-5.0f));
        add (P ("Sweet Garage Keys", cStab, gUKG).osc (wEPiano).amp (1, 600, 0.2f, 250).flt (6000, 0.1f).chorus (0.35f).space (0.25f).lvl (-4.8f));
        add (P ("Classic House Stab", cStab, gHouse).osc (wSaw, wSquare, 0, 6, 0.5f).uni (2, 8).amp (1, 320, 0.0f, 150).flt (1800, 0.3f, 0.4f).fenv (1, 220, 0, 120).chorus (0.2f).space (0.2f).lvl (-4.4f));
        add (P ("Rave Stab", cStab, gHouse).osc (wSaw).uni (7, 25).amp (1, 380, 0.0f, 200).flt (2600, 0.25f, 0.35f).fenv (1, 260, 0, 150).space (0.25f).width (1.3f).lvl (-5.5f));
        add (P ("Detroit Chord", cStab, gHouse).osc (wSaw, wTri, 12, 0, 0.3f).uni (3, 10).amp (3, 500, 0.2f, 300).flt (1500, 0.2f, 0.3f).fenv (2, 350, 0.1f, 200).chorus (0.4f).delay (0.15f, D18D).space (0.3f).lvl (-2.1f));
        add (P ("Tech Chord Stab", cStab, gHouse).osc (wSquare).amp (1, 200, 0.0f, 120).flt (1200, 0.45f, 0.3f, 0.3f, BP).fenv (1, 150, 0, 100).delay (0.25f, D18D, 0.45f).space (0.2f).lvl (0.5f));
        add (P ("Trance Supersaw Stab", cStab, gTrance).osc (wSaw).uni (7, 30).amp (1, 350, 0.1f, 250).flt (4000, 0.2f, 0.3f).fenv (1, 250, 0, 200).delay (0.2f, D18D).space (0.35f, 0.7f).width (1.4f).lvl (-6.1f));
        add (P ("Hard House Hoover Stab", cStab, gTrance).osc (wPulse, wSaw, -12, 0, 0.35f).pw (0.2f).pitch (-5, 160).uni (5, 25).amp (1, 400, 0.2f, 200).flt (3000, 0.3f, 0.2f).drive (0.3f).chorus (0.3f).lvl (-4.1f));
        add (P ("Euphoric Pluck Stab", cStab, gTrance).osc (wSaw, wSquare, 12, 0, 0.3f).uni (5, 18).amp (1, 250, 0.0f, 300).flt (2200, 0.3f, 0.5f).fenv (1, 180, 0, 150).delay (0.3f, D18D, 0.45f).space (0.35f, 0.75f).lvl (-3.7f));
        add (P ("Trance Gate Stab", cStab, gTrance).osc (wSaw).uni (5, 20).amp (1, 400, 0.6f, 150).flt (3200, 0.2f).lfo (8, 0.9f, VOL).space (0.3f).lvl (-3.1f));
        add (P ("Rave Hoover", cStab, gDnb).osc (wPulse, wPulse, -12, 12, 0.5f).pw (0.15f).pitch (-7, 220).uni (7, 30).amp (2, 600, 0.6f, 250).flt (3500, 0.2f).lfo (5, 0.03f, PITCH).chorus (0.4f).drive (0.2f).lvl (-6.3f));
        add (P ("Jungle Stab", cStab, gDnb).osc (wSquare, wSaw, 12, 0, 0.4f).amp (1, 220, 0.0f, 150).flt (1400, 0.5f, 0.3f, 0.3f, BP).fenv (1, 150, 0, 100).delay (0.2f, D18D).space (0.25f).lvl (2.1f));
        add (P ("Orchestra Hit", cStab, gDnb).osc (wSaw, wSaw, 12, 6, 0.5f).uni (7, 20).noise (0.08f).pitch (-2, 60).amp (1, 450, 0.0f, 300).flt (3500, 0.15f, 0.3f).fenv (1, 300, 0, 200).space (0.35f, 0.8f).lvl (-3.4f));
        add (P ("Liquid Chord", cStab, gDnb).osc (wEPiano, wSaw, 0, 0, 0.15f).amp (2, 800, 0.3f, 400).flt (4500, 0.1f).chorus (0.4f).space (0.35f, 0.7f).lvl (-4.3f));

        // ---------------- LEAD ----------------
        add (P ("Garage Whistle Lead", cLead, gUKG).osc (wSine, wTri, 12, 0, 0.15f).amp (8, 300, 0.9f, 150).flt (6000, 0.1f).lfo (5.5f, 0.02f, PITCH).mono (60).delay (0.2f, D18D).space (0.25f).lvl (2.1f));
        add (P ("Speed Garage Lead", cLead, gUKG).osc (wSquare, wSaw, 12, 0, 0.3f).amp (2, 300, 0.8f, 150).flt (2500, 0.3f, 0.2f).mono (40).delay (0.2f, D18D).lvl (3.2f));
        add (P ("Acid Lead", cLead, gHouse).osc (wSaw).amp (1, 300, 0.7f, 100).flt (700, 0.8f, 0.5f, 0.3f).fenv (1, 220, 0.1f, 100).drive (0.4f).mono (50).delay (0.25f, D18D, 0.45f).lvl (0.7f));
        add (P ("Detroit Lead", cLead, gHouse).osc (wSaw, wSquare, 7, 0, 0.35f).amp (4, 400, 0.7f, 250).flt (2000, 0.25f, 0.2f).chorus (0.3f).space (0.3f).lvl (-1.1f));
        add (P ("Trance Lead", cLead, gTrance).osc (wSaw).uni (7, 22).amp (3, 400, 0.8f, 300).flt (5000, 0.2f, 0.1f).lfo (5, 0.02f, PITCH).delay (0.3f, D18D, 0.45f).space (0.35f, 0.7f).width (1.4f).lvl (-6.9f));
        add (P ("Hard House Lead", cLead, gTrance).osc (wSaw, wSquare, 12, 0, 0.4f).uni (3, 14).amp (1, 250, 0.7f, 150).flt (3000, 0.35f, 0.2f).drive (0.5f).dist (hardDrive, 0.2f).delay (0.2f, D18D).lvl (-5.8f));
        add (P ("Hoover Lead", cLead, gTrance).osc (wPulse, wSaw, -12, 0, 0.4f).pw (0.2f).pitch (-12, 250).uni (7, 28).amp (3, 500, 0.8f, 300).flt (2800, 0.25f).chorus (0.4f).mono (80).lvl (-1.7f));
        add (P ("DnB Saw Lead", cLead, gDnb).osc (wSaw, wSaw, 0, 12, 0.5f).amp (2, 300, 0.8f, 200).flt (3500, 0.3f, 0.2f).mono (40).delay (0.2f, D18D).space (0.2f).lvl (3.0f));
        add (P ("Chip Lead", cLead, gDnb).osc (wSquare).pw (0.25f).amp (1, 100, 0.8f, 60).flt (8000, 0.1f).mono (25).delay (0.15f, D116).lvl (3.8f));
        add (P ("Breaks Sync Lead", cLead, gDnb).osc (wSaw, wPulse, 19, 0, 0.5f).pw (0.3f).amp (2, 300, 0.7f, 200).flt (2600, 0.5f, 0.4f).fenv (1, 250, 0.2f, 150).drive (0.3f).mono (30).lvl (3.0f));

        // ---------------- PAD ----------------
        add (P ("Garage Strings", cPad, gUKG).osc (wSaw, wSaw, 12, 6, 0.3f).uni (3, 14).amp (300, 800, 0.8f, 800).flt (2500, 0.1f).chorus (0.4f).space (0.35f).width (1.3f).lvl (-3.6f));
        add (P ("Warm Pad", cPad, gHouse).osc (wSaw, wTri, 0, 7, 0.4f).uni (5, 15).amp (500, 1000, 0.8f, 1200).flt (1500, 0.15f).lfo (0.2f, 0.15f, FILT).chorus (0.4f).space (0.4f, 0.7f).lvl (-2.3f));
        add (P ("Deep House Pad", cPad, gHouse).osc (wTri, wSine, 12, 0, 0.3f).uni (3, 10).amp (400, 1000, 0.8f, 1000).flt (2200, 0.1f).chorus (0.5f).space (0.4f, 0.7f).lvl (-3.5f));
        add (P ("Tech Atmos", cPad, gHouse).osc (wSaw, wNoise, 0, 0, 0.1f).uni (3, 20).amp (800, 1500, 0.7f, 1500).flt (900, 0.5f, 0.0f, 0.3f, BP).lfo (0.15f, 0.4f, FILT).delay (0.25f, D14D, 0.5f).space (0.5f, 0.85f).lvl (-3.3f));
        add (P ("Trance Pad", cPad, gTrance).osc (wSaw).uni (7, 25).amp (600, 1000, 0.85f, 1500).flt (3000, 0.15f).chorus (0.3f).space (0.45f, 0.85f).width (1.5f).lvl (-8.6f));
        add (P ("Hard House Pad", cPad, gTrance).osc (wSaw, wPulse, 12, 0, 0.3f).pw (0.3f).uni (5, 18).amp (200, 800, 0.8f, 800).flt (2500, 0.2f).phaser (0.4f).space (0.35f).lvl (-7.7f));
        add (P ("Glass Pad", cPad, gTrance).osc (wBell, wSaw, 12, 0, 0.3f).uni (3, 10).amp (300, 1500, 0.6f, 1500).flt (5000, 0.1f).chorus (0.3f).delay (0.2f, D14D).space (0.5f, 0.85f).lvl (-4.9f));
        add (P ("Dark DnB Pad", cPad, gDnb).osc (wSaw, wSaw, -12, 9, 0.4f).uni (5, 20).amp (800, 1500, 0.8f, 2000).flt (650, 0.25f).lfo (0.1f, 0.25f, FILT).space (0.5f, 0.85f).lvl (-4.4f));
        add (P ("Liquid Pad", cPad, gDnb).osc (wTri, wSaw, 12, 0, 0.25f).uni (5, 14).amp (500, 1200, 0.8f, 1500).flt (2800, 0.1f).chorus (0.5f).space (0.5f, 0.8f).width (1.4f).lvl (-5.4f));
        add (P ("Breakbeat Strings", cPad, gDnb).osc (wSaw).uni (4, 12).amp (200, 800, 0.85f, 600).flt (3200, 0.1f).phaser (0.3f).space (0.3f).lvl (-6.6f));

        // ---------------- PLUCK ----------------
        add (P ("Garage Pluck", cPluck, gUKG).osc (wSquare, wSaw, 12, 0, 0.3f).amp (1, 220, 0.0f, 150).flt (2000, 0.3f, 0.45f).fenv (1, 140, 0, 100).delay (0.25f, D18D).space (0.2f).lvl (-5.8f));
        add (P ("Bassline Pluck", cPluck, gUKG).osc (wSaw).amp (1, 150, 0.0f, 100).flt (1600, 0.4f, 0.5f).fenv (1, 100, 0, 80).drive (0.2f).delay (0.15f, D116).lvl (-5.0f));
        add (P ("House Pluck", cPluck, gHouse).osc (wSaw, wSquare, 0, 5, 0.4f).amp (1, 250, 0.0f, 200).flt (1800, 0.3f, 0.45f).fenv (1, 160, 0, 120).delay (0.25f, D18D).space (0.25f).lvl (3.5f));
        add (P ("Minimal Click Pluck", cPluck, gHouse).osc (wSine, wNoise, 0, 0, 0.05f).pitch (24, 8).amp (1, 90, 0.0f, 60).flt (5000, 0.2f).delay (0.3f, D18D, 0.5f).lvl (-2.3f));
        add (P ("Marimba Pluck", cPluck, gHouse).osc (wSine, wTri, 24, 0, 0.15f).pitch (3, 15).amp (1, 400, 0.0f, 300).flt (6000, 0.1f).space (0.25f).lvl (-6.6f));
        add (P ("Tech Pluck", cPluck, gHouse).osc (wPulse).pw (0.2f).amp (1, 120, 0.0f, 100).flt (1300, 0.55f, 0.4f, 0.3f, BP).fenv (1, 90, 0, 80).delay (0.3f, D18D, 0.5f).lvl (2.2f));
        add (P ("Trance Pluck", cPluck, gTrance).osc (wSaw).uni (5, 16).amp (1, 220, 0.0f, 250).flt (2000, 0.3f, 0.5f).fenv (1, 150, 0, 150).delay (0.35f, D18D, 0.5f).space (0.35f, 0.75f).lvl (-5.9f));
        add (P ("Bell Pluck", cPluck, gTrance).osc (wBell).amp (1, 900, 0.0f, 600).flt (8000, 0.1f).delay (0.25f, D18D).space (0.4f, 0.8f).lvl (-4.6f));
        add (P ("DnB Pluck", cPluck, gDnb).osc (wSquare, wSaw, 7, 0, 0.3f).amp (1, 180, 0.0f, 150).flt (2200, 0.35f, 0.4f).fenv (1, 120, 0, 100).delay (0.2f, D116).space (0.2f).lvl (-4.5f));
        add (P ("Breaks Pluck", cPluck, gDnb).osc (wTri, wSaw, 12, 0, 0.3f).amp (1, 260, 0.0f, 180).flt (2500, 0.25f, 0.35f).fenv (1, 160, 0, 120).phaser (0.3f).delay (0.2f, D18D).lvl (-0.6f));

        // ---------------- ORGAN ----------------
        add (P ("House Organ", cOrgan, gHouse).osc (wHouseOrgan).amp (1, 350, 0.0f, 120).flt (5000, 0.1f, 0.1f).fenv (1, 250, 0, 100).chorus (0.15f).space (0.15f).lvl (0.2f));
        add (P ("90s Organ Stab", cOrgan, gHouse).osc (wHouseOrgan, wSquare, 12, 0, 0.1f).amp (1, 300, 0.0f, 120).flt (3500, 0.25f, 0.25f).fenv (1, 200, 0, 100).delay (0.15f, D18D).space (0.2f).lvl (-1.5f));
        add (P ("Garage Organ", cOrgan, gUKG).osc (wHouseOrgan).amp (1, 200, 0.0f, 90).flt (3000, 0.2f, 0.2f).fenv (1, 140, 0, 80).sub (0.2f).lvl (-0.7f));
        add (P ("Deep Organ", cOrgan, gHouse).osc (wOrgan).amp (2, 600, 0.5f, 250).flt (2500, 0.1f).lfo (6, 0.015f, PITCH).chorus (0.4f).space (0.3f).lvl (-0.8f));
        add (P ("Gospel Organ", cOrgan, gHouse).osc (wOrgan).amp (5, 600, 0.9f, 200).flt (6000, 0.1f).lfo (6.5f, 0.012f, PITCH).chorus (0.5f).space (0.3f).lvl (-2.2f));
        add (P ("Hard House Organ", cOrgan, gTrance).osc (wHouseOrgan, wSaw, 12, 0, 0.2f).amp (1, 250, 0.0f, 100).flt (3500, 0.3f, 0.2f).drive (0.3f).delay (0.2f, D18D).lvl (-1.4f));
        add (P ("Bassline Organ", cOrgan, gUKG).osc (wHouseOrgan, wSquare, -12, 0, 0.35f).amp (1, 220, 0.0f, 90).flt (2000, 0.3f, 0.25f).fenv (1, 150, 0, 80).drive (0.25f).lvl (-4.5f));
        add (P ("Jazz Organ", cOrgan, gDnb).osc (wOrgan).amp (3, 400, 0.8f, 150).flt (4500, 0.1f).lfo (6, 0.01f, PITCH).chorus (0.5f).space (0.25f).lvl (-1.6f));

        // ---------------- PIANO ----------------
        add (P ("House Piano", cPiano, gHouse).osc (wPiano).uni (2, 3).amp (1, 1800, 0.0f, 400).flt (9000, 0.05f).eq (0, 0, 3).chorus (0.15f).space (0.25f).lvl (-5.3f));
        add (P ("Classic 90s Piano", cPiano, gHouse).osc (wPiano).uni (2, 5).amp (1, 1500, 0.0f, 350).flt (12000, 0.05f).vel (0.6f).eq (-1, 1.5f, 5).comp (0.3f).chorus (0.2f).space (0.25f).lvl (-7.8f));
        add (P ("Garage Piano", cPiano, gUKG).osc (wPiano).uni (2, 4).amp (1, 1200, 0.0f, 300).flt (8000, 0.05f).eq (0, 1, 3).chorus (0.2f).space (0.2f).lvl (-5.0f));
        add (P ("Deep Piano", cPiano, gHouse).osc (wPiano).amp (2, 2500, 0.0f, 600).flt (4000, 0.05f).vel (0.6f).space (0.35f, 0.7f).lvl (-5.1f));
        add (P ("Trance Piano", cPiano, gTrance).osc (wPiano).uni (2, 4).amp (1, 2200, 0.0f, 700).flt (10000, 0.05f).delay (0.2f, D18D).space (0.45f, 0.85f).lvl (-6.7f));
        add (P ("Breakbeat Piano", cPiano, gDnb).osc (wPiano).amp (1, 1200, 0.0f, 300).flt (6000, 0.05f).drive (0.2f).eq (0, 2, 2).comp (0.3f).space (0.2f).lvl (-9.7f));
        add (P ("Stab Piano", cPiano, gHouse).osc (wPiano).uni (2, 4).amp (1, 400, 0.0f, 150).flt (10000, 0.05f).eq (0, 1, 4).space (0.2f).lvl (-5.4f));
        add (P ("Bell Piano", cPiano, gTrance).osc (wPiano, wBell, 12, 0, 0.2f).amp (1, 2000, 0.0f, 600).flt (10000, 0.05f).space (0.35f, 0.75f).lvl (-3.0f));
        add (P ("Electric Piano", cPiano, gHouse).osc (wEPiano).amp (1, 1500, 0.3f, 400).flt (7000, 0.05f).chorus (0.3f).space (0.25f).lvl (-5.0f));
        add (P ("Dirty Electric Piano", cPiano, gDnb).osc (wEPiano).amp (1, 1200, 0.3f, 300).flt (5000, 0.1f).drive (0.4f).phaser (0.3f).space (0.2f).lvl (-4.8f));
        add (P ("Soft Electric Piano", cPiano, gUKG).osc (wEPiano).amp (3, 1800, 0.4f, 500).flt (4000, 0.05f).vel (0.6f).chorus (0.45f).space (0.3f).lvl (-3.1f));
        add (P ("Ballad Piano", cPiano, gTrance).osc (wPiano).uni (2, 3).amp (2, 3500, 0.0f, 1200).flt (7000, 0.05f).vel (0.6f).space (0.5f, 0.85f).lvl (-6.9f));

        // ---------------- FX ----------------
        add (P ("Riser", cFX, gTrance).osc (wSaw, wNoise, 0, 0, 0.4f).pitch (-24, 6000).uni (5, 20).amp (3000, 500, 1.0f, 600).flt (600, 0.4f, 0.7f).fenv (5000, 500, 1.0f, 500).space (0.4f, 0.8f).width (1.5f).stab (false).lvl (7.4f));
        add (P ("Downlifter", cFX, gTrance).osc (wSaw, wNoise, 0, 0, 0.3f).pitch (24, 3000).uni (5, 20).amp (5, 2500, 0.0f, 800).flt (5000, 0.3f, -0.6f).fenv (5, 2000, 0, 500).space (0.45f, 0.85f).lvl (0.2f));
        add (P ("Laser Zap", cFX, gDnb).osc (wSine, wSaw, 0, 0, 0.2f).pitch (36, 90).amp (1, 250, 0.0f, 150).flt (8000, 0.2f).delay (0.3f, D18D, 0.5f).lvl (-1.7f));
        add (P ("Rave Siren", cFX, gDnb).osc (wSaw, wSquare, 7, 0, 0.4f).amp (10, 500, 1.0f, 300).flt (3000, 0.3f).lfo (1.2f, 0.25f, PITCH).delay (0.2f, D18D).space (0.3f).lvl (-4.7f));
        add (P ("Noise Sweep", cFX, gHouse).osc (wNoise).amp (200, 500, 1.0f, 800).flt (800, 0.65f, 0.0f, 0.0f, BP).lfo (0.25f, 0.8f, FILT).space (0.4f, 0.8f).width (1.5f).lvl (-1.7f));
        add (P ("Air Horn", cFX, gUKG).osc (wSaw, wSaw, 7, 0, 0.5f).uni (3, 12).pitch (-3, 80).amp (5, 300, 0.9f, 200).flt (3000, 0.3f).drive (0.3f).delay (0.3f, D18D, 0.5f).space (0.25f).lvl (-6.1f));
        add (P ("Impact Boom", cFX, gTrance).osc (wSine, wNoise, 0, 0, 0.15f).pitch (24, 120).amp (1, 2500, 0.0f, 1500).flt (1500, 0.1f).sub (0.5f).drive (0.3f).space (0.5f, 0.9f).lvl (-5.7f));
        add (P ("Bubble FX", cFX, gHouse).osc (wSaw).amp (5, 400, 0.8f, 200).flt (1000, 0.85f, 0.0f, 0.3f, BP).lfo (7, 0.6f, FILT).delay (0.3f, D18T, 0.5f).lvl (1.6f));
        add (P ("Hoover Rise", cFX, gDnb).osc (wPulse, wSaw, -12, 0, 0.4f).pw (0.2f).pitch (-12, 2500).uni (7, 30).amp (1500, 500, 1.0f, 500).flt (2000, 0.3f, 0.3f).fenv (2000, 500, 1.0f, 500).chorus (0.4f).space (0.3f).lvl (-10.5f));
        add (P ("Gated Noise", cFX, gTrance).osc (wNoise).amp (5, 300, 1.0f, 200).flt (6000, 0.2f, 0.0f, 0.0f, HP).lfo (8, 0.9f, VOL).space (0.3f).lvl (-5.8f));
        return v;
    }
}

const std::vector<Preset>& factoryPresets() { static const std::vector<Preset> v = build(); return v; }
} // namespace pm
