#pragma once

#include<Common.hpp>
#include<Utils.hpp>

template<typename T>
class Register
{
private:
    T val,next_val;
public:
    Register():val{},next_val{}{}
    inline T getVal() const {return val;}
    inline T getNext() const {return next_val;}
    inline void setVal(T v){val=v;}
    inline void setNext(T v){next_val=v;}
    inline void tick(){val=next_val;}
    inline operator T() const {return val;}
    inline void operator = (const T &v){next_val=v;}
};
