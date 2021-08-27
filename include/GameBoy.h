#pragma once

#include "timer.h"
#include "cpu.h"
#include "ppu.h"
#include "memory.h"

#include "display.h"
#include "serial.h"
#include "input.h"
#include "sound.h"

class GameBoy{
    Timer Clock;
    CPU Cpu;
    PPU Ppu;
    Memory Bus;
    Display LCD;
    Input Controls;
    Sound Speakers;

    bool IsInitialized = false;

    void Test(){
        Clock.RegisterComponent(Cpu);
    }

public:
    // GameBoy();
    // ~GameBoy();

    // void RaiseInterrupt(int);

    // void Step();
    // void Run();

    // TODO: implement
};