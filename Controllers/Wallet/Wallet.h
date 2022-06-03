//
// Created by Alberto Romero on 3/6/22.
//

#pragma once

#include <vector>
#include <string>

#include <mpir.h>
#include <mpirxx.h>

#include <unordered_map>

class Wallet {
public:
   static std::unordered_map<std::string, mpz_class> base_tokens;//Key: token_addr, Value: Balance
};

