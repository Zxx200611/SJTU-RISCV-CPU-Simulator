#pragma once

#include<Common.hpp>
#include<Utils.hpp>

namespace Simulator
{

class Decoder
{
public:
    inline DecodedInstruction decode(u32 raw,u32 pc)
    {
        DecodedInstruction res;
        res.raw=raw;
        res.pc=pc;
        if(raw==kHaltInstruction)
        {
            res.op_class=OpClass::Halt;
            return res;
        }
        u32 opcode=extractInterval(raw,0,6);
        u32 funct3=extractInterval(raw,12,14);
        u32 funct7=extractInterval(raw,25,31);
        u32 immediate=0;

        res.rd=extractInterval(raw,7,11);
        res.rs1=extractInterval(raw,15,19);
        res.rs2=extractInterval(raw,20,24);

        if(opcode==0b0110011||opcode==0b0010011)
        {
            res.data_type=(opcode==0b0110011?DataType::TwoReg:DataType::RegImm);
            res.op_class=OpClass::IntAlu;
            immediate=extractInterval(raw,20,31);
            if(funct3==0b000)
            {
                if(opcode==0b0110011&&funct7==0b0100000) res.alu_op=AluOp::Sub;
                else res.alu_op=AluOp::Add;
            }
            if(funct3==0b111) res.alu_op=AluOp::And;
            if(funct3==0b110) res.alu_op=AluOp::Or;
            if(funct3==0b100) res.alu_op=AluOp::Xor;
            if(funct3==0b001)
            {
                res.alu_op=AluOp::Sll;
                immediate=extractInterval(raw,20,24);
            }
            if(funct3==0b101)
            {
                if(funct7==0b0100000) res.alu_op=AluOp::Sra;
                else res.alu_op=AluOp::Srl;
                immediate=extractInterval(raw,20,24);
            }
            if(funct3==0b010) res.alu_op=AluOp::Slt;
            if(funct3==0b011) res.alu_op=AluOp::Sltu;
            res.imm=(opcode==0b0010011&&funct3!=0b001&&funct3!=0b101)?signExtend(immediate,12):immediate;
        }
        if(opcode==0b0000011||opcode==0b0100011)
        {
            res.data_type=(opcode==0b0000011?DataType::RegImm:DataType::TwoRegImm);
            res.op_class=(opcode==0b0000011?OpClass::Load:OpClass::Store);
            if(opcode==0b0000011) res.imm=signExtend(extractInterval(raw,20,31),12);
            else res.imm=signExtend(extractInterval(raw,7,11)|(extractInterval(raw,25,31)<<5u),12);
            res.sign=!extractInterval(funct3,2,2);
            if(extractInterval(funct3,0,1)==0b00) res.width_byte=MemWidthByte::Byte;
            if(extractInterval(funct3,0,1)==0b01) res.width_byte=MemWidthByte::Half;
            if(extractInterval(funct3,0,1)==0b10) res.width_byte=MemWidthByte::Word;
        }
        if(opcode==0b1100011)
        {
            res.op_class=OpClass::Branch;
            res.data_type=DataType::TwoReg;
            res.imm=(extractInterval(raw,7,7)<<11u)|
                    (extractInterval(raw,8,11)<<1u)|
                    (extractInterval(raw,25,30)<<5u)|
                    (extractInterval(raw,31,31)<<12u);
            res.imm=signExtend(res.imm,13);
            if(funct3==0b000) res.branch_op=BranchOp::Beq;
            if(funct3==0b101) res.branch_op=BranchOp::Bge;
            if(funct3==0b111) res.branch_op=BranchOp::Bgeu;
            if(funct3==0b100) res.branch_op=BranchOp::Blt;
            if(funct3==0b110) res.branch_op=BranchOp::Bltu;
            if(funct3==0b001) res.branch_op=BranchOp::Bne;
        }
        if(opcode==0b1101111)
        {
            res.op_class=OpClass::Jump;
            res.branch_op=BranchOp::Jal;
            res.imm=(extractInterval(raw,12,19)<<12u)|
                    (extractInterval(raw,20,20)<<11u)|
                    (extractInterval(raw,21,30)<<1u)|
                    (extractInterval(raw,31,31)<<20u);
            res.imm=signExtend(res.imm,21);
        }
        if(opcode==0b1100111)
        {
            res.data_type=DataType::RegImm;
            res.op_class=OpClass::Jump;
            res.branch_op=BranchOp::Jalr;
            res.alu_op=AluOp::Add;
            res.imm=signExtend(extractInterval(raw,20,31),12);
        }
        if(opcode==0b0010111)
        {
            res.op_class=OpClass::Auipc;
            res.imm=extractInterval(raw,12,31)<<12u;
        }
        if(opcode==0b0110111)
        {
            res.op_class=OpClass::Lui;
            res.imm=extractInterval(raw,12,31)<<12u;
        }

        return res;
    }
};
inline Decoder decoder;

}
