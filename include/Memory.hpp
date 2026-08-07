#pragma once

#include<Common.hpp>
#include<Utils.hpp>
#include<ProgramCounter.hpp>
#include<iostream>
#include<map>

namespace Simulator
{

class MemoryInner
{
private:
    std::map<u32,u8> data;
public:
    MemoryInner()=default;
    inline void init()
    {
        data.clear();
        std::string s;
        u32 cur=0;
        while(std::cin>>s)
        {
            if(s[0]=='@') cur=hexToInt(s.substr(1));
            else
            {
                data[cur]=hexToInt(s);
                cur++;
            }
        }
    }
    inline u32 load(u32 pos,size_t width_byte)
    {
        assert(width_byte<=4&&"MemoryInner::load: Invalid length");
        u32 res=0,w=1;
        for(size_t i=0;i<width_byte;i++)
        {
            auto it=data.find(pos+i);
            if(it!=data.end()) res+=w*it->second;
            w<<=8;
        }
        return res;
    }
    inline void store(u32 pos,u32 value,size_t width_byte)
    {
        assert(width_byte<=4&&"MemoryInner::load: Invalid length");
        for(size_t i=0;i<width_byte;i++)
        {
            data[pos+i]=(value&0xff);
            value>>=8;
        }
    }
};

class InstructionMemory
{
private:
    MemoryInner *mem;

public:
    inline void link(MemoryInner &_mem){mem=&_mem;}
    inline u32 fetchInstruction()
    {
        u32 pc=PC.get();
        return mem->load(pc,static_cast<u32>(MemWidthByte::Word));
    }
};
inline InstructionMemory IM;

class DataMemory
{
private:
    MemoryInner *mem;

public:
    inline void link(MemoryInner &_mem)
    {
        mem=&_mem;
    }
    inline u32 load(u32 pos,size_t width_byte)
    {
        return mem->load(pos,width_byte);
    }
    inline void store(u32 pos,u32 value,size_t width_byte)
    {
        mem->store(pos,value,width_byte);
    }
};
inline DataMemory DM;

}
