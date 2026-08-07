#pragma once

#include<Common.hpp>

namespace Simulator
{

class Predictor
{
private:
    u8 state=1;

public:
    inline void init(){state=1;}
    inline bool predict(){return state>=2;}
    inline void update(bool taken)
    {
        queuePredictorUpdate(taken);
    }
    inline void applyUpdate(bool taken)
    {
        if(taken&&state<3) state++;
        if(!taken&&state>0) state--;
    }
};

inline Predictor BP;

}
