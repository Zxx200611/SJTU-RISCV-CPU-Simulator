#pragma once

#include<Common.hpp>
#include<Register.hpp>
#include<Decoder.hpp>
#include<Predictor.hpp>

namespace Simulator
{

class ReservationStation;
class ReorderBuffer;
class LoadStoreBuffer;
class Predictor;

class InstructionQueue
{
private:
    struct IQNode
    {
        Register<bool> busy;
        Register<u32> raw,pc,predicted_next;
        Register<bool> predicted_taken;
        inline void tick()
        {
            busy.tick();
            raw.tick(),pc.tick(),predicted_next.tick();
            predicted_taken.tick();
        }
    };
    IQNode q[kIqSize];
    Register<u32> head,tail,flush_pc;
    Register<bool> need_flush;

public:
    void init();
    bool full() const;
    void run();
    void tick();
    void updatePc(u32);
    void setFlush();
    void flush();
};

inline InstructionQueue IQ;

}

#include<ReservationStation.hpp>
#include<ReorderBuffer.hpp>
#include<LoadStoreBuffer.hpp>

namespace Simulator
{

inline void InstructionQueue::init()
{
    head=0,tail=0,flush_pc=0,need_flush=0;
    for(int i=0;i<kIqSize;i++)
    {
        q[i].busy=0;
        q[i].raw=0,q[i].pc=0,q[i].predicted_next=0;
        q[i].predicted_taken=0;
    }
    tick();
}
inline bool InstructionQueue::full() const {return q[tail].busy;}
inline void InstructionQueue::run()
{
    if(need_flush)
    {
        flush();
        return;
    }

    if(!full())
    {
        u32 pc=PC.get();
        u32 raw=IM.fetchInstruction();
        DecodedInstruction di=decoder.decode(raw,pc);

        bool taken=false;
        u32 next=pc+4;
        if(di.op_class==OpClass::Jump&&di.branch_op==BranchOp::Jal) taken=true,next=pc+di.imm;
        else if(di.op_class==OpClass::Branch)
        {
            taken=BP.predict();
            if(taken) next=pc+di.imm;
        }

        q[tail].busy=1;
        q[tail].raw=raw,q[tail].pc=pc,q[tail].predicted_taken=taken;
        q[tail].predicted_next=next;
        tail=(tail+1)%kIqSize;

        PC.set(next);
    }
    if(!q[head].busy||RS.full()||RoB.full()) return;

    DecodedInstruction di=decoder.decode(q[head].raw,q[head].pc);
    if(di.op_class==OpClass::Invalid){q[head].busy=0;head=(head+1)%kIqSize;return;}

    u32 predicted_next=q[head].predicted_next;
    bool predicted_taken=q[head].predicted_taken;
    u32 tag=0;
    if(di.op_class==OpClass::Halt) tag=RoB.push(RobType::Halt,0,di.pc);
    else if(di.op_class==OpClass::Store)
    {
        if(LSB.full()) return;
        u32 lsb_entry=LSB.push();
        tag=RoB.push(RobType::Store,0,di.pc,0,false,0,lsb_entry,di.width_byte);
    }
    else if(di.op_class==OpClass::Load)
    {
        if(LSB.full()) return;
        u32 lsb_entry=LSB.push();
        tag=RoB.push(RobType::Reg,di.rd,di.pc,0,false,0,lsb_entry,di.width_byte);
    }
    else if(di.op_class==OpClass::Branch)
        tag=RoB.push(RobType::Branch,0,di.pc,predicted_next,predicted_taken,di.pc+di.imm);
    else if(di.op_class==OpClass::Jump&&di.branch_op==BranchOp::Jalr)
        tag=RoB.push(RobType::Jalr,di.rd,di.pc);
    else
        tag=RoB.push(RobType::Reg,di.rd,di.pc);

    if(di.op_class==OpClass::Lui) RoB.update(tag,di.imm);
    else if(di.op_class==OpClass::Auipc) RoB.update(tag,di.pc+di.imm);
    else if(di.op_class==OpClass::Jump&&di.branch_op==BranchOp::Jal) RoB.update(tag,di.pc+4);
    else if(di.op_class!=OpClass::Halt) RS.insert(di,static_cast<i32>(tag));

    q[head].busy=0;head=(head+1)%kIqSize;
}

inline void InstructionQueue::tick()
{
    head.tick(),tail.tick();
    flush_pc.tick(),need_flush.tick();
    for(int i=0;i<kIqSize;i++) q[i].tick();
}

inline void InstructionQueue::updatePc(u32 value){flush_pc=value;}
inline void InstructionQueue::setFlush(){need_flush=1;}
inline void InstructionQueue::flush()
{
    head=0,tail=0;
    for(int i=0;i<kIqSize;i++) q[i].busy=0;
    PC.set(flush_pc.getNext());
    PC.tick();
    need_flush=0;
}

}
