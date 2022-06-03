//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#pragma once

#include <string>
#include "Path.h"

#include <mpir.h>
#include <mpirxx.h>

struct Pair {
    //TODO: Pre calcualte the minimum ammout to make profit so we don't need to calculate on attack.
    bool reversed = false;

    std::string exchange_router = "new";
    std::string factory_address;
    std::string pair_addr;
    int pool_decimals = 18; //Useless
    //Token 0
    std::string token0;
    mpz_class reserve_token0;
    int decimals_token0;

    //Token 1
    std::string token1;
    mpz_class reserve_token1;
    int decimals_token1;

    //PATHS
    bool processed = false;
    std::vector<Path> paths;


};