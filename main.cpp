#include <iostream>
#include "definitions.h"


int main(int argc, char* argv[]) {
    std::cout << "Simulacao de rede sem fio com OLSR\n";
    Simulation sim(10,"", 42);
    sim.run(30.0);
    return 0;
}
