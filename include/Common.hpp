#pragma once

#include<cassert>
#include<cstdint>
#include<algorithm>

namespace Simulator
{

using u32=uint32_t;
using u16=uint16_t;
using u8=uint8_t;
using i32=int32_t;
using i64=int64_t;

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
