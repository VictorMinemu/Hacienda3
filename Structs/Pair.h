//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#pragma once

#include <string>
#include "Path.h"

#include <map>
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
    std::map<std::string, std::map<int,std::vector<Path> > > paths;//path[tokenInicial][0: BUY/ 1:SELL] = paths;

    std::vector<Pair*> related_pairs;
    //path[token0][excahnge] -> base_token ->(...)-> token1 -> token0 -> (... != token1) -> base_token
    //path[token1][token0] -> base_token ->(...)-> token0 -> token1 -> (... != token0) -> base_token


};