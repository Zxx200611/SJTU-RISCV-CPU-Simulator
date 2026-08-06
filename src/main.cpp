#include<Common.hpp>
#include<Memory.hpp>
#include<ProgramCounter.hpp>
#include<Predictor.hpp>
#include<RegisterFile.hpp>
#include<LoadStoreBuffer.hpp>
#include<ReservationStation.hpp>
#include<ReorderBuffer.hpp>
#include<InstructionQueue.hpp>
#include<iostream>

using namespace Simulator;

int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    static MemoryInner memory;
    memory.init();
    IM.link(memory);
    DM.link(memory);
    PC.init();
    ARF.init();
    LSB.init();
    ALU.init();
    BP.init();
    RS.init();
    RoB.init();
    IQ.init();

    uint64_t cycle=0;
    while(!RoB.isHalt()&&cycle<kMaxCycles)
    {
        ++cycle;
        IQ.run();
        RS.run();
        LSB.run();
        RoB.run();
        ARF.run();

        ALU.tick();
        IQ.tick();
        RS.tick();
        LSB.tick();
        RoB.tick();
        ARF.tick();
        PC.tick();
        // std::cerr << "cycle=" << cycle << " pc=" << std::hex << PC.get() << std::dec << '\n';
    }

    if(!RoB.isHalt()) return 1;
    return 0;
}
