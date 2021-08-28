#include <iostream>
#include <cstddef>
#include <chrono>

#include "GameBoy.h"

using namespace std;

constexpr size_t iters = 100;//0000;

struct Base{
    virtual uint64 Behaviour(uint64) = 0;
};

struct Impl : public Base{
    uint64 Behaviour(uint64 count){
        cout << count << ": Impl called" << endl;
        return count + 3;
    }
};

struct Simple{
    uint64 Function(uint64 count){
        cout << count << ": Simple called" << endl;
        return count + 3;
    }
};

struct Harness{
    // callable Action to wrap other objects
    typedef std::function<uint64(uint64)> action;

    action main;
    Base* base;
    uint64 capture;

    void RegisterFunction(action a){
        main = a;
    }

    void CallFunction(){
        static uint64 count;
        capture = main(count++);
    }

    void RegisterVirtual(Base* b){
        base = b;
    }

    void CallVirtual(){
        static uint64 count;
        capture = base->Behaviour(count++);
    }

};

void UpdateTimeStat(int64_t& min, int64_t& max, int64_t& avg, int64_t new_val, size_t iter){
    min = std::min(min, new_val);
    max = std::max(max, new_val);
    avg += new_val;
}

tuple<int64_t, int64_t, int64_t> TestFunctional(Harness& h){
    using namespace std::chrono;
    int64_t min = std::numeric_limits<int64_t>::max(),
        max = std::numeric_limits<int64_t>::min(),
        avg = 0;
    for (size_t i = 0; i <= iters; i++)
    {
        auto start = high_resolution_clock::now();
        h.CallFunction();
        auto stop = high_resolution_clock::now();

        auto duration = duration_cast<nanoseconds>(stop - start);
        UpdateTimeStat(min, max, avg, duration.count(), i);
    }

    return make_tuple(min, avg / iters, max);
}

tuple<int64_t, int64_t, int64_t> TestVirtual(Harness& h){
    using namespace std::chrono;
    int64_t min = std::numeric_limits<int64_t>::max(),
        max = std::numeric_limits<int64_t>::min(),
        avg = 0;
    for (size_t i = 0; i <= iters; i++)
    {
        auto start = high_resolution_clock::now();
        h.CallVirtual();
        auto stop = high_resolution_clock::now();

        auto duration = duration_cast<nanoseconds>(stop - start);
        UpdateTimeStat(min, max, avg, duration.count(), i);
    }

    return make_tuple(min, avg / iters, max);
}

tuple<int64_t, int64_t, int64_t> TestCall(Simple& s){
    using namespace std::chrono;
    int64_t min = std::numeric_limits<int64_t>::max(),
        max = std::numeric_limits<int64_t>::min(),
        avg = 0;
    for (size_t i = 0; i <= iters; i++)
    {
        auto start = high_resolution_clock::now();
        s.Function(i);
        auto stop = high_resolution_clock::now();

        auto duration = duration_cast<nanoseconds>(stop - start);
        UpdateTimeStat(min, max, avg, duration.count(), i);
    }

    return make_tuple(min, avg / iters, max);
}

int main(){
    Harness test;
    Impl v;
    Simple z;
    test.RegisterFunction([&z](uint64 count){ return z.Function(count); });
    test.RegisterVirtual(&v);

    int64_t tf_min, tf_max, tf_avg;
    std::tie(tf_min, tf_avg, tf_max) = TestFunctional(test);

    int64_t v_min, v_max, v_avg;
    std::tie(v_min, v_avg, v_max) = TestVirtual(test);

    int64_t min, max, avg;
    std::tie(min, avg, max) = TestCall(z);

    // As things would have it, it's fairly close
    // std::function is a little worse on average but far more stable in the worst case
    // Compared to VTables that can be definitely far costlier in the worst case
    // Both do double indirections, but the discrepancy has to boil down to locality (cache)
    /* for 100 iteration
        TemplateAndFunctionTest test
            Min: 511
            Avg: 1411
            Max: 16110 <- that's bad
        VTable test
            Min: 501
            Avg: 1276
            Max: 3807
        Control test
            Min: 501
            Avg: 1275
            Max: 3676
    */
    /* for 100 000 iterations
        TemplateAndFunctionTest test
            Min: 500
            Avg: 8173
            Max: 96044309
        VTable test
            Min: 490
            Avg: 8123
            Max: 109954338 <- that's worse
        Control test
            Min: 491
            Avg: 8771
            Max: 92354549
    */

    cout << "TemplateAndFunctionTest test" << endl;
    cout << "\tMin: " << tf_min << endl;
    cout << "\tAvg: " << tf_avg << endl;
    cout << "\tMax: " << tf_max << endl;

    cout << "VTable test" << endl;
    cout << "\tMin: " << v_min << endl;
    cout << "\tAvg: " << v_avg << endl;
    cout << "\tMax: " << v_max << endl;

    cout << "Control test" << endl;
    cout << "\tMin: " << min << endl;
    cout << "\tAvg: " << avg << endl;
    cout << "\tMax: " << max << endl;
}
