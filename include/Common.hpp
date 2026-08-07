#pragma once

#include<cassert>
#include<cstdint>
#include<algorithm>
#include<array>

namespace Simulator
{

using u32=uint32_t;
using u16=uint16_t;
using u8=uint8_t;
using i32=int32_t;
using i64=int64_t;

enum class RobUpdateType:u8 {Value,Store,Branch};

struct RobUpdateEvent
{
    RobUpdateType type=RobUpdateType::Value;
    u32 tag=0,value=0,address=0;
};

struct BroadcastEvent
{
    i64 tag=-1;
    u32 value=0;
};

inline std::array<RobUpdateEvent,8> rob_update_events;
inline std::array<BroadcastEvent,8> broadcast_events;
inline size_t rob_update_count=0,broadcast_count=0;
inline bool pending_store=false,pending_predictor=false,pending_flush=false;
inline u32 pending_store_address=0,pending_store_value=0,pending_store_width=0,pending_store_lsb=0;
inline bool pending_predictor_taken=false;
inline u32 pending_recovery_pc=0;

inline void beginCycle()
{
    rob_update_count=0,broadcast_count=0;
    pending_store=false,pending_predictor=false,pending_flush=false;
}
inline void queueRobUpdate(RobUpdateType type,u32 tag,u32 value,u32 address=0)
{
    assert(rob_update_count<rob_update_events.size());
    rob_update_events[rob_update_count++]={type,tag,value,address};
}
inline void queueBroadcast(i64 tag,u32 value)
{
    assert(broadcast_count<broadcast_events.size());
    broadcast_events[broadcast_count++]={tag,value};
}
inline void queueStore(u32 address,u32 value,u32 width,u32 lsb)
{
    assert(!pending_store);
    pending_store=true;
    pending_store_address=address,pending_store_value=value,pending_store_width=width;
    pending_store_lsb=lsb;
}
inline void queuePredictorUpdate(bool taken)
{
    assert(!pending_predictor);
    pending_predictor=true,pending_predictor_taken=taken;
}
inline void queueFlush(u32 recovery_pc)
{
    assert(!pending_flush);
    pending_flush=true,pending_recovery_pc=recovery_pc;
}
void applyCycle();

// Results that cross module boundaries are collected during a cycle and
// applied at one explicit boundary, so run() order cannot change visibility.
constexpr int kRegSize=32;
constexpr int kRsSize=32;
constexpr int kRobSize=16;
constexpr int kLsbSize=16;
constexpr int kIqSize=16;
constexpr size_t kDataMemoryLatency=3;
constexpr uint64_t kMaxCycles=1000000000;
constexpr u32 kHaltInstruction=0x0ff00513u;
constexpr i64 kNoTag=-1;

enum class OpClass: u8 {Invalid,IntAlu,Load,Store,Branch,Jump,Lui,Auipc,Halt};
enum class AluOp: u8 {Add,Sub,Sll,Slt,Sltu,Xor,Srl,Sra,Or,And,Neq,Sge,Sgeu};
enum class BranchOp: u8 {Beq,Bne,Blt,Bge,Bltu,Bgeu,Jal,Jalr};
enum class DataType: u8 {TwoReg,RegImm,TwoRegImm,Imm};
enum class MemWidthBit: u8 {Byte=8,Half=16,Word=32};
enum class MemWidthByte: u8 {Byte=1,Half=2,Word=4};

class DecodedInstruction
{
public:
    u32 raw=0,pc=0;
    OpClass op_class=OpClass::Invalid;
    AluOp alu_op=AluOp::Add;
    BranchOp branch_op=BranchOp::Beq;
    u32 rd=0,rs1=0,rs2=0,imm=0;
    MemWidthByte width_byte=MemWidthByte::Word;
    DataType data_type=DataType::Imm;
    bool sign=false;
};

}
