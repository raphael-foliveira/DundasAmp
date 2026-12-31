#pragma once

#include <algorithm>
#include <cmath>

namespace dundasamp {

struct Levels {
    double left=0, right=0;
};

struct LevelMeter {
    Levels reading{};
    void beginBlock() { reading.left=reading.right=0; }
    void push(double left,double right) {
        const double l=std::abs(left), r=std::abs(right);
        reading.left=std::max(reading.left,l);
        reading.right=std::max(reading.right,r);
    }
};

} // namespace dundasamp
