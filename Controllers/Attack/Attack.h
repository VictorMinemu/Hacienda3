//
// Created by Victor Ruiz Suñe on 10/06/2022.
//

#pragma once

#include "../../Utils/StringConverter/StringConverter.h"
#include "../../Utils/PolyHex.h"
#include <mpir.h>
#include <mpirxx.h>

#include <string>
#include <iostream>

#include "../PairData/PairData.h"

class Attack {

public:

    static mpf_class check_swap(std::string token0, std::string token1, mpz_class& ammount_t0,  mpz_class& ammout_tf, bool is_final);

    static mpf_class check_swap_v2(std::string token0, std::string token1, mpz_class& ammount_t0,  mpz_class& ammout_tf, bool is_final);
    static mpf_class calculate_PI(mpz_class& ammout_t0, mpz_class& ammout_t1);

};

