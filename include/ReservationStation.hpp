#pragma once

#include<Common.hpp>
#include<Register.hpp>

namespace Simulator
{

class ReservationStation
{
private:
    struct RSNode
    {
        Register<DecodedInstruction> di;
        Register<i64> rob_tag;
        Register<bool> busy;
        Register<u32> mem_count;
        Register<u32> vj,vk;
        Register<i64> qj,qk;
        inline void tick()
        {
            di.tick(),rob_tag.tick(),busy.tick();
            mem_count.tick();
            vj.tick(),vk.tick(),qj.tick(),qk.tick();
        }
    };
    RSNode t[kRsSize];
    Register<bool> need_flush;

public:
    void init();
    bool full() const;
    void insert(const DecodedInstruction&,i64);
    void update(i64,u32);
    void applyUpdate(i64,u32);
    void run();
    void tick();
    void setFlush();
    void flush();
};

inline ReservationStation RS;

}

#include<ArithmaticLogicUnit.hpp>
#include<RegisterFile.hpp>
#include<LoadStoreBuffer.hpp>
#include<ReorderBuffer.hpp>

namespace Simulator
{

inline void ReservationStation::init()
{
    need_flush=0;
    for(int i=0;i<kRsSize;i++)
    {
        t[i].busy=0;
        t[i].vj=0,t[i].vk=0;
        t[i].qj=-1,t[i].qk=-1;
        t[i].rob_tag=-1;
        t[i].mem_count=0;
    }
    tick();
}
inline bool ReservationStation::full() const
{
    for(int i=0;i<kRsSize;i++)
    {
        if(!t[i].busy) return false;
    }
    return true;
}
inline void ReservationStation::insert(const DecodedInstruction &di,i64 tag)
{
    int p=-1;
    for(int i=0;i<kRsSize;i++) 
    {
        if(!t[i].busy)
        {
            p=i;
            break;
        }
    }
    if(p==-1) return;

    t[p].di=di,t[p].rob_tag=tag,t[p].busy=1,t[p].mem_count=0,t[p].qj=-1,t[p].qk=-1;
    if(di.op_class==OpClass::Store)
    {
        if(ARF.readable(di.rs2,tag)) t[p].vj=ARF.readReg(di.rs2);
        else t[p].qj=ARF.readTag(di.rs2);
    
        if(ARF.readable(di.rs1,tag)) t[p].vk=ARF.readReg(di.rs1);
        else t[p].qk=ARF.readTag(di.rs1);
    }
    else if(di.data_type==DataType::TwoReg||di.data_type==DataType::TwoRegImm)
    {
        if(ARF.readable(di.rs1,tag)) t[p].vj=ARF.readReg(di.rs1);
        else t[p].qj=ARF.readTag(di.rs1);
        if(ARF.readable(di.rs2,tag)) t[p].vk=ARF.readReg(di.rs2);
        else t[p].qk=ARF.readTag(di.rs2);
    }
    else if(di.data_type==DataType::RegImm||di.op_class==OpClass::Jump)
    {
        if(ARF.readable(di.rs1,tag)) t[p].vj=ARF.readReg(di.rs1);
        else t[p].qj=ARF.readTag(di.rs1);
    }
}
inline void ReservationStation::update(i64 tag,u32 value)
{
    queueBroadcast(tag,value);
}
inline void ReservationStation::applyUpdate(i64 tag,u32 value)
{
    for(int i=0;i<kRsSize;i++) if(t[i].busy||t[i].busy.getNext())
    {
        if(t[i].qj==tag||t[i].qj.getNext()==tag){t[i].vj=value;t[i].qj=-1;}
        if(t[i].qk==tag||t[i].qk.getNext()==tag){t[i].vk=value;t[i].qk=-1;}
    }
}
inline void ReservationStation::run()
{
    if(need_flush)
    {
        flush();
        return;
    }

    for(int i=0;i<kRsSize;i++)
    {
        if(!t[i].busy||t[i].qj.getVal()!=-1||t[i].qk.getVal()!=-1) continue;

        DecodedInstruction di=t[i].di;
        u32 tag=static_cast<u32>(t[i].rob_tag),result=0;
        if(di.op_class==OpClass::Invalid)
        {
            t[i].busy=0;
            continue;
        }

        if(di.op_class==OpClass::IntAlu)
        {
            result=ALU.calc(di.alu_op,t[i].vj,di.data_type==DataType::TwoReg?t[i].vk:di.imm);
            RoB.update(tag,result);
            t[i].busy=0;
        }
        else if(di.op_class==OpClass::Branch)
        {
            bool taken=false;
            switch(di.branch_op)
            {
                case BranchOp::Beq:
                    taken=t[i].vj==t[i].vk;
                    break;
                case BranchOp::Bne:
                    taken=t[i].vj!=t[i].vk;
                    break;
                case BranchOp::Blt:
                    taken=static_cast<i32>(t[i].vj)<static_cast<i32>(t[i].vk);
                    break;
                case BranchOp::Bge:
                    taken=static_cast<i32>(t[i].vj)>=static_cast<i32>(t[i].vk);
                    break;
                case BranchOp::Bltu:
                    taken=t[i].vj<t[i].vk;
                    break;
                case BranchOp::Bgeu:
                    taken=t[i].vj>=t[i].vk;
                    break;
                default: break;
            }
            RoB.updateBranch(tag,taken);
            t[i].busy=0;
        }
        else if(di.op_class==OpClass::Jump&&di.branch_op==BranchOp::Jalr)
        {
            result=ALU.calc(AluOp::Add,t[i].vj,di.imm)&~1u;
            RoB.update(tag,result);
            t[i].busy=0;
    }
        else if(di.op_class==OpClass::Load)
        {
            if(di.data_type==DataType::RegImm)
            {
                // Start the three-pass latency only once this load reaches the LSB head.
                if(!LSB.is_head(RoB.getLsb(tag))) continue;
                t[i].vj=ALU.calc(AluOp::Add,t[i].vj,di.imm);
                di.data_type=DataType::Imm;
                t[i].di=di;
                t[i].mem_count=1;
            }
            else if(LSB.is_head(RoB.getLsb(tag)))
            {
                if(t[i].mem_count+1<kDataMemoryLatency)
                {
                    t[i].mem_count=t[i].mem_count+1;
                    continue;
                }
                result=DM.load(t[i].vj,static_cast<size_t>(di.width_byte));
                if(di.sign) result=signExtend(result,static_cast<size_t>(di.width_byte)*8);
                LSB.update(RoB.getLsb(tag));
                RoB.update(tag,result);
                t[i].busy=0;
            }
            else continue;
        }
        else if(di.op_class==OpClass::Store)
        {
            u32 address=ALU.calc(AluOp::Add,t[i].vk,di.imm);
            RoB.updateStore(tag,address,t[i].vj);
            t[i].busy=0;
        }
        break;
    }
}
inline void ReservationStation::tick()
{
    need_flush.tick();
    for(int i=0;i<kRsSize;i++) t[i].tick();
}
inline void ReservationStation::setFlush(){need_flush=1;}
inline void ReservationStation::flush()
{
    for(int i=0;i<kRsSize;i++)
    {
        t[i].busy=0;
        t[i].mem_count=0;
        t[i].qj=-1,t[i].qk=-1;
        t[i].rob_tag=-1;
    }
    need_flush=0;
}

}
