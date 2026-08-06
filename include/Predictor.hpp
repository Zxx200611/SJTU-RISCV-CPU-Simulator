#pragma once

#include<Common.hpp>

namespace Simulator
{

class Predictor
{
private:
    u32 cnt_t=0,cnt_f=0;

public:
    inline void init(){cnt_t=0;cnt_f=0;}
    inline bool predict(){return cnt_t>=cnt_f;}
    inline void update(bool taken){if(taken) cnt_t++; else cnt_f++;}
    inline u32 trueCount() const{return cnt_t;}
    inline u32 falseCount() const{return cnt_f;}
};

inline Predictor BP;

}
