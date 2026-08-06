#pragma once

#include<Common.hpp>
#include<Utils.hpp>
#include<Register.hpp>

namespace Simulator
{

class ArchitectureRegisterFile
{
private:
    struct RegisterFileNode
    {
        Register<u32> value;
        Register<i64> tag;
        Register<bool> busy,need_write,need_clear;
    
        inline void tick()
        {
            need_write.tick(),need_clear.tick();
            if(need_write) busy=1;
            else if(need_clear) busy=0,tag=-1;
            need_write=0,need_clear=0; 
            value.tick(),tag.tick(),busy.tick();
        }
    };
    RegisterFileNode t[kRegSize];
    Register<bool> need_flush;

public:
    inline void init()
    {
        for(int i=0;i<kRegSize;i++)
        {
            t[i].value=0;
            t[i].busy=0;
            t[i].tag=-1;
        }
        tick();
        t[0].value.setVal(0);
        t[0].value.setNext(0);
    }
    inline void tick()
    {
        need_flush.tick();
        for(int i=0;i<kRegSize;i++) t[i].tick();
        t[0].value.setVal(0);
        t[0].value.setNext(0);
    }
    inline void writeTag(u32 index,i64 rob_tag)
    {
        if(index==0) return;
        t[index].need_write=1,t[index].busy=1;
        t[index].tag=rob_tag;
    }
    inline i64 readTag(u32 index){return t[index].tag;}
    inline u32 readReg(u32 index){return index==0?0:t[index].value;}
    inline i32 writeReg(u32 index,u32 value,i64 rob_tag)
    {
        if(index==0) return 0;
        t[index].value=value;
        if(t[index].busy&&t[index].tag==rob_tag) t[index].need_clear=1;
        return 0;
    }
    inline void setFlush(){need_flush=1;}
    inline void flush()
    {
        for(int i=0;i<kRegSize;i++)
        {
            t[i].busy=0;
            t[i].tag=-1;
            t[i].need_write=0;
            t[i].need_clear=0;
        }
        need_flush=0;
    }
    inline bool readable(u32 index,i64 rob_tag)
    {
        return index==0||(!t[index].busy)||t[index].tag==rob_tag;
    }
    inline void run()
    {
        if(need_flush) flush();
    }
};
inline ArchitectureRegisterFile ARF;

}
