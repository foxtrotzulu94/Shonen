#include <iostream>
#include <cstddef>
#include <chrono>

#include "GameBoy.h"
#include "tickable.h"

using namespace std;

constexpr size_t iters = 1000000;

struct t1
{
    uint64 Tick(uint64 cycle){
        cout << cycle << ": T1 called" << endl;
        return cycle + 1;
    }
};

struct t2
{
    uint64 Tick(uint64 cycle){
        cout << cycle << ": T2 called" << endl;
        return cycle + 2;
    }
};

struct t3
{
    uint64 Tick(uint64 cycle){
        cout << cycle << ": T3 called" << endl;
        return cycle + 3;
    }
};

void UpdateTimeStat(int64_t& min, int64_t& max, int64_t& avg, int64_t new_val, size_t iter){
    min = std::min(min, new_val);
    max = std::max(max, new_val);
    avg += new_val;
}

tuple<int64_t, int64_t, int64_t> TemplateAndFunctionTest(){
    Timer clock;
    t1 a; t2 b; t3 c;
    clock.RegisterComponent(a);
    clock.RegisterComponent(b);
    clock.RegisterComponent(c);

    using namespace std::chrono;
    int64_t min = std::numeric_limits<int64_t>::max(),
        max = std::numeric_limits<int64_t>::min(),
        avg = 0;
    for (size_t i = 0; i <= iters; i++)
    {
        auto start = high_resolution_clock::now();
        clock.Update();
        auto stop = high_resolution_clock::now();

        auto duration = duration_cast<nanoseconds>(stop - start);
        UpdateTimeStat(min, max, avg, duration.count(), i);
    }

    return make_tuple(min, avg / iters, max);
}

struct v1 : public ITickable
{
    uint64 Tick(uint64 cycle){
        cout << cycle << ": T1 called" << endl;
        return cycle + 1;
    }
};

struct v2 : public ITickable
{
    uint64 Tick(uint64 cycle){
        cout << cycle << ": T2 called" << endl;
        return cycle + 2;
    }
};

struct v3 : public ITickable
{
    uint64 Tick(uint64 cycle){
        cout << cycle << ": T3 called" << endl;
        return cycle + 3;
    }
};


class VTimer {
    // A soft real time task.
    struct Task{
        uint64 NextRun;
        ITickable* Action;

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
            task.NextRun = task.Action->Tick(CycleCount);
            std::pop_heap(Queue.begin(), Queue.begin() + count, std::greater<>{});
            count--;
        } while (count >= 0);

        ++CycleCount;

        // Reorganize the whole thing again :)
        std::make_heap(Queue.begin(), Queue.end(), std::greater<>{});
    }

    void RegisterComponent(ITickable* x) {
        Queue.push_back(Task{0, x});
        if( Queue.size() > 1){
            std::make_heap(Queue.begin(), Queue.end(), std::greater<>{});
        }
    }
};

tuple<int64_t, int64_t, int64_t> VTableTest(){
    VTimer clock;
    v1 a; v2 b; v3 c;
    clock.RegisterComponent(&a);
    clock.RegisterComponent(&b);
    clock.RegisterComponent(&c);

    using namespace std::chrono;
    int64_t min = std::numeric_limits<int64_t>::max(),
        max = std::numeric_limits<int64_t>::min(),
        avg = 0;
    for (size_t i = 0; i <= iters; i++)
    {
        auto start = high_resolution_clock::now();
        clock.Update();
        auto stop = high_resolution_clock::now();

        auto duration = duration_cast<nanoseconds>(stop - start);
        UpdateTimeStat(min, max, avg, duration.count(), i);
    }

    return make_tuple(min, avg / iters, max);
}

int main(){
    int64_t tf_min, tf_max, tf_avg;
    std::tie(tf_min, tf_avg, tf_max) = TemplateAndFunctionTest();

    int64_t min, max, avg;
    std::tie(min, avg, max) = VTableTest();

    cout << "TemplateAndFunctionTest test" << endl;
    cout << "\tMin: " << tf_min << endl;
    cout << "\tAvg: " << tf_avg << endl;
    cout << "\tMax: " << tf_max << endl;

    cout << "VTable test" << endl;
    cout << "\tMin: " << min << endl;
    cout << "\tAvg: " << avg << endl;
    cout << "\tMax: " << max << endl;

    cout << "Done" << endl;
}