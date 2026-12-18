#ifndef PARAMS_H
#define PARAMS_H

#include <iostream>
#include <cstdint>

struct Params {
    int n = 12;
    double p_measure = 0.0;
    int instances = 100;
    uint64_t seed = 1234;
};

#endif