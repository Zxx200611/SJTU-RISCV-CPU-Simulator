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

namespace Simulator
{

void applyCycle()
{
    for(size_t i=0;i<rob_update_count;i++)
    {
        auto &e=rob_update_events[i];
        if(e.type==RobUpdateType::Value) RoB.applyUpdate(e.tag,e.value);
        else if(e.type==RobUpdateType::Store) RoB.applyUpdateStore(e.tag,e.address,e.value);
        else RoB.applyUpdateBranch(e.tag,e.value!=0);
    }
    for(size_t i=0;i<broadcast_count;i++) RS.applyUpdate(broadcast_events[i].tag,broadcast_events[i].value);
    if(pending_store)
    {
        DM.store(pending_store_address,pending_store_value,pending_store_width);
        LSB.update(pending_store_lsb);
    }
    if(pending_predictor) BP.applyUpdate(pending_predictor_taken);
    if(pending_flush) RoB.applyFlushAll(pending_recovery_pc);
}

}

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
        beginCycle();
        ARF.run();
        RoB.run();
        LSB.run();
        RS.run();
        IQ.run();
        applyCycle();

        ALU.tick();
        IQ.tick();
        RS.tick();
        LSB.tick();
        RoB.tick();
        ARF.tick();
        PC.tick();
    }

    if(!RoB.isHalt()) return 1;
    return 0;
}
