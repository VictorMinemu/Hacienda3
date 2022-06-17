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
    //Properties:
    const std::string address;

    bool busy = false;

    int current_nonce;
    int next_nonce_int;
    std::string next_nonce_hex;

    bool nonceFetched;
    static bool seedDone;

    std::vector<std::string> pending_transactions;
    //Functions:


    //Statics:
   static std::unordered_map<std::string, mpz_class> base_tokens;//Key: token_addr, Value: Balance
};

