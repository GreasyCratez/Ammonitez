    // Programs: Init first; the names say what they are for. Output trims come from tools/levels.py.
    void programs()
    {
        enum { Fixed, Sweep, Random };
        enum { k48, k24, k12 };
        enum { Fwd, Rev, Both };
        enum { sFree, s2, s4d, s4, s8d, s8, s8t, s16, s16t, s32, s64 };
        enum { gHits, g2bar, g1bar, g2, g4, g8d, g8, g16 };
        enum { EachPass, LongSlide, Climb };
        prog("Init", {});
        // beats
        prog("Beat: Eighth Stutter", {{pSync, s4}, {pWindow, 33}, {pDirection, Fwd}, {pGlitch, 18}, {pFade, 50}, {pDuck, 60}});
        prog("Beat: Roll Machine", {{pSync, s8}, {pWindow, 0}, {pDirection, Fwd}, {pGlitch, 30}, {pFade, 46}, {pDuck, 55}});
        prog("Beat: Backspin", {{pSync, s4}, {pWindow, 100}, {pDirection, Rev}, {pGlitch, 0}, {pBend, 18}, {pFade, 42}, {pDuck, 70}});
        prog("Beat: Cut Up", {{pSync, s4}, {pWindow, 100}, {pMode, Random}, {pDirection, Fwd}, {pGlitch, 62}, {pFade, 60}, {pDuck, 70}});
        prog("Beat: Dust Sampler", {{pRate, k12}, {pSync, s4}, {pWindow, 60}, {pErode, 35}, {pGlitch, 25}, {pDirection, Fwd}, {pFade, 55}});
        prog("Beat: Every Bar Fill", {{pGrid, g1bar}, {pFrom, 1}, {pSync, s8}, {pWindow, 33}, {pThreshold, -50}, {pDirection, Fwd}, {pGlitch, 45}, {pFade, 58}, {pBend, 25}, {pLock, 1}});
        prog("Beat: Triplet Trap", {{pSync, s8t}, {pWindow, 0}, {pDirection, Fwd}, {pGlitch, 20}, {pFade, 44}, {pBend, -22}});
        prog("Beat: Drop Down", {{pSync, s4}, {pWindow, 60}, {pDirection, Fwd}, {pBend, -62}, {pGlitch, 0}, {pFade, 45}, {pDuck, 65}});
        // lasers
        prog("Laser: Pew Pew", {{pTape, 72}, {pWindow, 20}, {pDirection, Fwd}, {pBend, -70}, {pGlitch, 10}, {pFade, 40}, {pTone, 88}});
        prog("Laser: Charge Up", {{pTape, 88}, {pWindow, 60}, {pDirection, Fwd}, {pBend, 72}, {pGlitch, 0}, {pFade, 48}, {pTone, 82}});
        prog("Laser: Tiny Freeze", {{pTape, 36}, {pWindow, 30}, {pGlitch, 0}, {pFade, 52}, {pTone, 85}});
        prog("Laser: Octave Ladder", {{pTape, 76}, {pWindow, 20}, {pDirection, Fwd}, {pBend, 58}, {pLock, 1}, {pShape, Climb}, {pFade, 55}, {pGlitch, 0}, {pTone, 84}, {pDuck, 70}, {pBlend, 42}});
        prog("Laser: Wire Bug", {{pTape, 45}, {pWindow, 60}, {pMode, Random}, {pBend, 34}, {pGlitch, 55}, {pFade, 45}, {pTone, 80}, {pWidth, 50}});
        // shells: slow, spiral things
        prog("Shell: Spiral", {{pTape, 92}, {pMode, Sweep}, {pWindow, 8}, {pSweep, 58}, {pGlitch, 0}, {pFade, 70}, {pWidth, 40}});
        prog("Shell: Listening", {{pTape, 60}, {pWindow, 100}, {pGlitch, 0}, {pTone, 74}, {pMode, Sweep}, {pDuck, 80}, {pFade, 64}, {pBlend, 40}});
        prog("Shell: Slow Tide", {{pRate, k24}, {pTape, 95}, {pSpeed, 1}, {pWindow, 60}, {pGlitch, 6}, {pFade, 76}, {pTone, 72}, {pWidth, 50}, {pDuck, 25}});
        prog("Shell: Long Slide", {{pTape, 82}, {pWindow, 70}, {pDirection, Fwd}, {pShape, LongSlide}, {pBend, -38}, {pGlitch, 0}, {pFade, 66}, {pWidth, 30}, {pDuck, 60}});
        prog("Shell: Fossil Bed", {{pRate, k12}, {pTape, 84}, {pWindow, 80}, {pErode, 60}, {pFade, 82}, {pGlitch, 12}, {pTone, 78}, {pWidth, 45}});
        // chords and keys
        prog("Keys: Skipping Disc", {{pTape, 86}, {pWindow, 40}, {pDirection, Fwd}, {pGlitch, 40}, {pFade, 60}, {pTone, 92}, {pDuck, 70}, {pBlend, 46}});
        prog("Keys: Glass Loops", {{pTape, 90}, {pWindow, 50}, {pSpeed, 3}, {pGlitch, 14}, {pFade, 68}, {pTone, 84}, {pWidth, 60}, {pBlend, 42}});
        prog("Keys: Half Asleep", {{pTape, 96}, {pWindow, 60}, {pSpeed, 1}, {pDirection, Rev}, {pGlitch, 0}, {pFade, 72}, {pTone, 76}, {pWidth, 40}});
        prog("Keys: Random Choir", {{pTape, 78}, {pWindow, 40}, {pMode, Random}, {pGlitch, 0}, {pTone, 82}, {pWidth, 80}, {pDuck, 70}, {pFade, 70}, {pBlend, 42}});
        prog("Keys: Held For Good", {{pTape, 74}, {pWindow, 100}, {pGlitch, 0}, {pFade, 100}, {pTone, 80}, {pDuck, 70}, {pBlend, 38}});
        prog("Keys: Eighths In Reverse", {{pSync, s4}, {pWindow, 33}, {pDirection, Rev}, {pGlitch, 0}, {pGrid, g2}, {pThreshold, -48}, {pFade, 62}});
        // wear
        prog("Wear: Rusty Loop", {{pErode, 55}, {pRot, 2}, {pTape, 86}, {pWindow, 60}, {pDirection, Fwd}, {pGlitch, 0}, {pDuck, 65}, {pFade, 72}});
        prog("Wear: Bit By Bit", {{pErode, 60}, {pRot, 1}, {pTape, 82}, {pWindow, 45}, {pDirection, Fwd}, {pGlitch, 10}, {pDuck, 70}, {pFade, 66}, {pBlend, 43}});
        prog("Wear: Toy Phone", {{pRate, k12}, {pErode, 80}, {pTape, 62}, {pWindow, 60}, {pGlitch, 22}, {pFade, 60}, {pTone, 74}});
        // bass
        prog("Bass: Low Freeze", {{pTape, 78}, {pWindow, 100}, {pGlitch, 0}, {pFade, 55}, {pTone, 60}, {pThreshold, -26}});
        prog("Bass: Tape Dive", {{pTape, 84}, {pWindow, 70}, {pDirection, Fwd}, {pBend, -30}, {pLock, 1}, {pGlitch, 0}, {pFade, 50}, {pTone, 72}});
        prog("Bass: Growl Loop", {{pTape, 55}, {pWindow, 50}, {pErode, 30}, {pRate, k24}, {pGlitch, 25}, {pFade, 52}, {pTone, 78}, {pInput, 2}, {pDuck, 70}, {pBlend, 44}, {pOutput, -1}});
        // hands on
        prog("Play: Only By Hand", {{pThreshold, 0}, {pFrom, 1}, {pTape, 85}, {pWindow, 45}, {pFade, 64}, {pGlitch, 15}});
        prog("Play: Always Grabbing", {{pThreshold, -60}, {pTape, 74}, {pWindow, 40}, {pGlitch, 48}, {pMode, Random}, {pFade, 40}, {pBlend, 60}});
        prog("Play: Everything Broken", {{pRate, k24}, {pTape, 80}, {pMode, Random}, {pWindow, 25}, {pGlitch, 100}, {pBend, 30}, {pErode, 40}, {pFade, 60}, {pWidth, 60}, {pTone, 86}});
        // bent
        prog("Bent: Bad Splice", {{bBend, 1}, {bSplice, 80}, {pTape, 82}, {pWindow, 30}, {pDirection, Fwd}, {pGlitch, 10}, {pFade, 60}, {pDuck, 70}, {pBlend, 45}});
        prog("Bent: Magnet Sweep", {{bBend, 1}, {bMagnet, 85}, {pTape, 88}, {pGlitch, 0}, {pFade, 72}, {pWidth, 40}});
        prog("Bent: Stretched Tape", {{bBend, 1}, {bStretch, 65}, {pTape, 88}, {pWindow, 60}, {pGlitch, 0}, {pFade, 74}, {pWidth, 30}});
        prog("Bent: Stuck Roller", {{bBend, 1}, {bPinch, 75}, {pTape, 86}, {pWindow, 60}, {pDirection, Fwd}, {pGlitch, 12}, {pFade, 66}, {pDuck, 60}});
        prog("Bent: Wrong Address", {{bBend, 1}, {bAddress, 70}, {bCross, 30}, {pTape, 90}, {pWindow, 70}, {pDirection, Fwd}, {pFade, 66}});
        prog("Bent: Eats Itself", {{bBend, 1}, {bLeak, 75}, {bCross, 40}, {pTape, 84}, {pWindow, 50}, {pErode, 25}, {pTone, 82}, {pDuck, 70}, {pFade, 60}, {pBlend, 44}});
    }
