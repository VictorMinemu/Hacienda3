//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#pragma once

#include <string>

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>
using namespace boost::multiprecision;

struct Pair {
    //TODO: Pre calcualte the minimum ammout to make profit so we don't need to calculate on attack.


    std::string excahnge_router;
    //Token 0
    std::string token0;
    uint256_t reserve_token0;
    int decimals_token0;

    //Token 1
    std::string token1;
    uint256_t reserve_token1;
    int decimals_token1;


};