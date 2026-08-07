#pragma once

#include<Common.hpp>
#include<Register.hpp>
#include<RegisterFile.hpp>
#include<LoadStoreBuffer.hpp>
#include<Memory.hpp>
#include<ProgramCounter.hpp>
#include<Predictor.hpp>
#include<iostream>

namespace Simulator
{

class ReservationStation;
class InstructionQueue;

enum class RobType:u8 {Reg,Store,Branch,Jalr,Halt,Invalid};

class ReorderBuffer
{
private:
    struct RoBNode
    {
        Register<bool> busy,ready,predicted_taken,actual_taken;
    Register<u32> tag,pc,rd,value,address,lsb_entry,predicted_next,target;
        Register<u32> mem_count;
        Register<MemWidthByte> width;
        Register<RobType> type;

        inline void tick()
        {
            busy.tick(),ready.tick(),predicted_taken.tick(),actual_taken.tick();
            tag.tick(),pc.tick(),rd.tick(),value.tick(),address.tick(),lsb_entry.tick(),predicted_next.tick(),target.tick();
            mem_count.tick();
            type.tick(),width.tick();
        }
    };
    RoBNode q[kRobSize];
    Register<u32> head,tail;
    Register<bool> need_flush,halted;
    u32 generation[kRobSize]{};

    int slot(u32 tag) const {return static_cast<int>(tag%kRobSize);}
    u32 makeTag(int index) const {return generation[index]*kRobSize+static_cast<u32>(index);}
    bool alive(u32 tag) const
    {
        int i=slot(tag);
        return i>=0&&i<kRobSize&&((q[i].busy&&q[i].tag==tag)||(q[i].busy.getNext()&&q[i].tag.getNext()==tag));
    }

public:
    void init();
    bool full() const;
    u32 push(RobType,u32 rd,u32 pc,u32 predicted_next=0,bool predicted_taken=false,u32 target=0,u32 lsb_entry=0,MemWidthByte width=MemWidthByte::Word);
    void update(u32,u32);
    void updateStore(u32,u32,u32);
    void updateBranch(u32,bool);
    void applyUpdate(u32,u32);
    void applyUpdateStore(u32,u32,u32);
    void applyUpdateBranch(u32,bool);
    u32 getVal(u32) const;
    u32 getLsb(u32) const;
    void run();
    void commit();
    void tick();
    void setFlush();
    void flush();
    void flushAll(u32 recovery_pc);
    void applyFlushAll(u32 recovery_pc);
    bool isHalt() const;
};

inline ReorderBuffer RoB;

}

#include<ReservationStation.hpp>
#include<InstructionQueue.hpp>

namespace Simulator
{

inline void ReorderBuffer::init()
{
    head=0,tail=0,need_flush=0,halted=0;
    for(int i=0;i<kRobSize;i++)
    {
        generation[i]=0;
        q[i].busy=0,q[i].ready=0,q[i].type=RobType::Invalid,q[i].tag=0;
        q[i].pc=0,q[i].rd=0,q[i].value=0,q[i].address=0,q[i].lsb_entry=0;
        q[i].mem_count=0;
        q[i].predicted_next=0,q[i].predicted_taken=0,q[i].actual_taken=0,q[i].target=0;
    }
    tick();
}

inline bool ReorderBuffer::full() const{return q[tail].busy;}

inline u32 ReorderBuffer::push(RobType type,u32 rd,u32 pc,u32 predicted_next,
                               bool predicted_taken,u32 target,u32 lsb_entry,MemWidthByte width)
{
    int i=static_cast<int>(tail);
    u32 tag=makeTag(i);
    q[i].tag=tag,q[i].type=type,q[i].rd=rd,q[i].pc=pc;
    q[i].value=0,q[i].address=0,q[i].lsb_entry=lsb_entry;
    q[i].mem_count=0;
    q[i].predicted_next=predicted_next,q[i].predicted_taken=predicted_taken;
    q[i].target=target,q[i].width=width,q[i].ready=(type==RobType::Halt),q[i].busy=1;
    if(type==RobType::Reg||type==RobType::Jalr) ARF.writeTag(rd,static_cast<i64>(tag));
    tail=(tail+1)%kRobSize;
    return tag;
}

inline void ReorderBuffer::update(u32 tag,u32 value)
{
    queueRobUpdate(RobUpdateType::Value,tag,value);
}
inline void ReorderBuffer::applyUpdate(u32 tag,u32 value)
{
    if(!alive(tag)) return;

    int i=slot(tag);
    q[i].value=value,q[i].ready=1;
    queueBroadcast(static_cast<i64>(tag),value);
}
inline void ReorderBuffer::updateStore(u32 tag,u32 address,u32 value)
{
    queueRobUpdate(RobUpdateType::Store,tag,value,address);
}
inline void ReorderBuffer::applyUpdateStore(u32 tag,u32 address,u32 value)
{
    if(!alive(tag))return;

    int i=slot(tag);
    q[i].address=address,q[i].value=value;
    q[i].ready=1;
}
inline void ReorderBuffer::updateBranch(u32 tag,bool taken)
{
    queueRobUpdate(RobUpdateType::Branch,tag,taken);
}
inline void ReorderBuffer::applyUpdateBranch(u32 tag,bool taken)
{
    if(!alive(tag))return;

    int i=slot(tag);
    q[i].actual_taken=taken,q[i].value=taken;
    q[i].ready=1;
}
inline u32 ReorderBuffer::getVal(u32 tag) const {return alive(tag)?q[slot(tag)].value:0;}
inline u32 ReorderBuffer::getLsb(u32 tag) const {return alive(tag)?q[slot(tag)].lsb_entry:0;}

inline void ReorderBuffer::commit()
{
    if(!q[head].busy||!q[head].ready)return;

    int i=static_cast<int>(head);
    u32 tag=q[i].tag,recovery=0;
    bool flush=false;
    switch(q[i].type)
    {
        case RobType::Reg: 
            ARF.writeReg(q[i].rd,q[i].value,static_cast<i64>(tag));
            queueBroadcast(static_cast<i64>(tag),q[i].value);
            break;
        case RobType::Store:
            if(!LSB.is_head(q[i].lsb_entry)) return;
            if(q[i].mem_count+1<kDataMemoryLatency)
            {
                q[i].mem_count=q[i].mem_count+1;
                return;
            }
            queueStore(q[i].address,q[i].value,static_cast<u32>(static_cast<MemWidthByte>(q[i].width)),q[i].lsb_entry);
            break;
        case RobType::Branch:
        {
            bool actual=q[i].actual_taken,predicted=q[i].predicted_taken;
            queuePredictorUpdate(actual);
            if(actual!=predicted) flush=true,recovery=actual?q[i].target:q[i].pc+4;
            break;
        }
        case RobType::Jalr:
            ARF.writeReg(q[i].rd,q[i].pc+4,static_cast<i64>(tag));
            queueBroadcast(static_cast<i64>(tag),q[i].pc+4);
            flush=true,recovery=q[i].value;
            break;
        case RobType::Halt:
            std::cout<<(ARF.readReg(10)&0xffu)<<'\n';
            halted=1;
            break;
        default: return;
    }
    q[i].busy=0,q[i].ready=0,q[i].type=RobType::Invalid;
    q[i].mem_count=0;
    generation[i]++;

    head=(head+1)%kRobSize;
    if(flush) flushAll(recovery);
}

inline void ReorderBuffer::run()
{
    if(need_flush)
    {
        flush();
        return;
    }
    commit();
}
inline void ReorderBuffer::tick()
{
    head.tick(),tail.tick();
    need_flush.tick(),halted.tick();
    for(int i=0;i<kRobSize;i++) q[i].tick();
}
inline void ReorderBuffer::setFlush(){need_flush=1;}
inline void ReorderBuffer::flush()
{
    head=0,tail=0;
    for(int i=0;i<kRobSize;i++)
    {
        q[i].busy=0,q[i].ready=0;
        q[i].type=RobType::Invalid;
        q[i].mem_count=0;
        generation[i]++;
    }
    need_flush=0;
}
inline void ReorderBuffer::flushAll(u32 recovery_pc)
{
    queueFlush(recovery_pc);
}
inline void ReorderBuffer::applyFlushAll(u32 recovery_pc)
{
    IQ.updatePc(recovery_pc);
    IQ.flush();
    RS.flush();
    LSB.flush();
    ARF.flush();
    flush();
}
inline bool ReorderBuffer::isHalt() const {return halted;}

}
