//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#pragma once

#include <string>
#include "Path.h"

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>
using namespace boost::multiprecision;

struct Pair {
    //TODO: Pre calcualte the minimum ammout to make profit so we don't need to calculate on attack.
    bool reversed = false;

    std::string exchange_router;
    std::string pair_addr;
    //Token 0
    std::string token0;
    uint256_t reserve_token0;
    int decimals_token0;

    //Token 1
    std::string token1;
    uint256_t reserve_token1;
    int decimals_token1;

    //PATHS
    bool processed = false;
    std::vector<Path> paths;


};