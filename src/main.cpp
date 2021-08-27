#include <iostream>
#include <cstddef>

#include "GameBoy.h"

using namespace std;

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


int main(){
    Timer clock;
    t1 a; t2 b; t3 c;
    clock.RegisterComponent(a);
    clock.RegisterComponent(b);
    clock.RegisterComponent(c);

    for (size_t i = 0; i <= 9; i++)
    {
        clock.Update();
    }

    cout << "Done" << endl;
}

// int main(int argc, char** argv) {
//     // TODO: arg parse library?

//     GameBoy gb;
//     std::cout << "Shonen" << std::endl;
//     return 0;
// }
