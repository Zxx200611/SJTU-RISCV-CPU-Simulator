#pragma once

#include<Common.hpp>
#include<Utils.hpp>

namespace Simulator
{

class ArithmaticLogicUnit
{
private:
    bool busy;

public:
    inline void init() {busy=false;}
    inline void tick() {busy=false;}
    inline bool avaliable() const {return !busy;}
    inline u32 calc(AluOp op,u32 vj,u32 vk)
    {
        busy=1;
        if(op==AluOp::Add ) return vj+vk;
        if(op==AluOp::Sub ) return vj-vk;
        if(op==AluOp::And ) return vj&vk;
        if(op==AluOp::Or  ) return vj|vk;
        if(op==AluOp::Sll ) return vj<<(vk&31u);
        if(op==AluOp::Slt ) return static_cast<i32>(vj)<static_cast<i32>(vk);
        if(op==AluOp::Sltu) return vj<vk;
        if(op==AluOp::Xor ) return vj^vk;
        if(op==AluOp::Sra ) return static_cast<u32>(static_cast<i32>(vj)>>(vk&31u));
        if(op==AluOp::Srl ) return vj>>(vk&31u);
        if(op==AluOp::Neq ) return vj!=vk;
        if(op==AluOp::Sge ) return static_cast<i32>(vj)>=static_cast<i32>(vk);
        if(op==AluOp::Sgeu) return vj>=vk;
        assert(0&&"ArithmaticLogicUnit::calc: Invalid Op.");
        return 0;
    }
};
inline ArithmaticLogicUnit ALU;

}
