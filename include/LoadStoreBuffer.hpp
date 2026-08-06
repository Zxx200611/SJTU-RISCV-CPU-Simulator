#pragma once

#include<Common.hpp>
#include<Register.hpp>

namespace Simulator
{

class LoadStoreBuffer
{
private:
    struct LSBNode
    {
        Register<bool> ready,busy;

        inline void tick() {ready.tick(),busy.tick();}
    };
    LSBNode q[kLsbSize];
    Register<u32> head,tail;
    Register<bool> need_flush;

public:
    inline void init(){head=0,tail=0,need_flush=0;for(int i=0;i<kLsbSize;i++) q[i].busy=0,q[i].ready=0;tick();}
    inline bool full(){return q[tail].busy;}
    inline u32 push()
    {
        q[tail].ready=0,q[tail].busy=1;
        u32 res=tail;
        tail=(tail+1)%kLsbSize;
        return res;
    }
    inline void update(int index){q[index].ready=1;}
    inline bool is_head(int index){return index==static_cast<int>(head);}
    inline void tick()
    {
        for(int i=0;i<kLsbSize;i++) q[i].tick();
        need_flush.tick();
        head.tick(),tail.tick();
    }
    inline void setFlush(){need_flush=1;}
    inline void flush()
    {
        head=0,tail=0;
        for(int i=0;i<kLsbSize;i++) q[i].busy=0,q[i].ready=0;
        need_flush=0;
    }
    inline void run()
    {
        if(need_flush) flush();
        else if(q[head].busy&&q[head].ready)
        {
            q[head].busy=0,q[head].ready=0;
            head=(head+1)%kLsbSize;
        }
    }
};
inline LoadStoreBuffer LSB;

}
