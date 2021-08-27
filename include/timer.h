#pragma once

#include <vector>
#include <algorithm>
#include <functional>
#include "typedefs.h"

class Timer {
    // callable Action to wrap other objects
    typedef std::function<uint64(uint64)> task_Action;

    // A soft real time task.
    struct Task{
        uint64 NextRun;
        task_Action Action;

        bool operator<(const Task& other) const{
            return this->NextRun < other.NextRun;
        }

        bool operator>(const Task& other) const{
            return this->NextRun > other.NextRun;
        }
    };

    std::vector<Task> Queue;

    uint64 CycleCount = 0;

public:
    void Update(){
        if (Queue.size() == 0){
            return;
        }

        auto count = Queue.size();

        std::cout << "Cycle:" << CycleCount << std::endl;
        do{
            auto& task = Queue.front();
            if (task.NextRun - CycleCount > 0){
                break;
            }

            // Update the cycle count and onto the next
            task.NextRun = task.Action(CycleCount);
            std::pop_heap(Queue.begin(), Queue.begin() + count, std::greater<>{});
            count--;
        } while (count >= 0);

        ++CycleCount;

        // Reorganize the whole thing again :)
        std::make_heap(Queue.begin(), Queue.end(), std::greater<>{});
    }

    template <Tickable T>
    void RegisterComponent(T& x) {
        // TODO: PROFILE!!!
        // Is this faster or slower than paying for a virtual method call?
        auto func = [&x](uint64 cycles) -> uint64{
            return x.Tick(cycles);
        };

        Queue.push_back(Task{0, func});
        if( Queue.size() > 1){
            std::make_heap(Queue.begin(), Queue.end(), std::greater<>{});
        }
    }
};