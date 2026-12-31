#pragma once
#include "../Fx/AlgoCore.h"
namespace fxp {
struct Product {
    const char* title;
    unsigned accent;
    bool sidechain;
    std::vector<AlgoDef> defs;
};
Product collection(const std::string& target);
}
