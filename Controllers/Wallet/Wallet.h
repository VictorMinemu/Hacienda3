//
// Created by Alberto Romero on 3/6/22.
//

#pragma once

#include <vector>
#include <string>

#include <mpir.h>
#include <mpirxx.h>

#include <unordered_map>
#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../Http/Http.h"
#include "../../Utils/PolyHex.h"
#include "../Config/Config.h"

using namespace rapidjson;
using namespace std::chrono;
using namespace std::chrono_literals;


class Wallet {
public:
    //Properties:
    std::string address;

    bool busy = false;

    int current_nonce;
    int next_nonce_int;
    std::string next_nonce_hex;

    bool nonceFetched = false;
    static bool seedDone;
    static bool NonceThreadRunning;

    std::vector<std::string> pending_transactions;
    //Functions:


    //Statics:
   static std::unordered_map<std::string, mpz_class> base_tokens;//Key: token_addr, Value: Balance
   static std::map<std::string, Wallet> walletMap; // Key Address, Wallet: walletObj

   // Seed
   static void Seed();

   // Nonce
   void FetchNonces();
   void UpdateNonces();
   static void CallUpdateNonces();
   static void CallUpdateNoncesThreaded();

   Wallet(std::string address);
   Wallet(); // dont use just for accessing the walletMap
};

