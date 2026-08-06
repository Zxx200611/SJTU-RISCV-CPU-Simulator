#pragma once

#include<Common.hpp>

namespace Simulator
{

class ProgramCounter
{
private:
    u32 pc,next_pc,set_pc;
    bool setted,freeze;

public:
    inline void init(){pc=0,next_pc=4,set_pc=0,setted=false,freeze=false;}
    inline void tick()
    {
        if(freeze) return;
        pc=(setted?set_pc:next_pc);
        setted=0;
    }
    inline void run(){if(!setted) next_pc=pc+4;}
    inline void set(u32 _value){set_pc=_value;next_pc=_value;setted=1;}
    inline void setFreeze(bool _freeze){freeze=_freeze;}
    inline u32 get(){return pc;}
};
inline ProgramCounter PC;

}
