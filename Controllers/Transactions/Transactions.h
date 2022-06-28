//
// Created by Victor Ruiz Suñe on 02/06/2022.
//

#pragma once

#include "../../Utils/SafeQueue/SafeQueue.h"
#include "../WebSocket/wsHandler.h"
#include "../Gas/Gas.h"
#include "../Wallet/Wallet.h"
#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../../Utils/StringConverter/StringConverter.h"
#include "../../Utils/PolyHex.h"
#include <mpir.h>
#include <mpirxx.h>

#include <string>
#include <iostream>

#include "../PairData/PairData.h"

#include "../Http/Http.h"

using namespace rapidjson;
using namespace std::chrono;
using namespace std::chrono_literals;


class Transactions {

public:
    static SafeQueue<Transaction> pending_transactions;
    static bool gasMessageDone;

    static void handleWS_PendingTransactions(Value& data);

    static void process_PendingTransactions();

    [[noreturn]] static void start_thread(){
        while(true){
            Transactions::process_PendingTransactions();
        }
    }


    void process_PendingTransactions_old();
    static void process_PendingTransactions_NEW();
    static bool sendTX_back(Transaction& tx, std::vector<std::string>& full_path, Pair& pair_data, mpz_class& optimal_input, mpf_class& profitInTokenInicial);

private:
    static void SendDiscordMessage(const Transaction& tx, const mpf_class& PI, addr pairAddr, int mms = 0);
    //static std::string BuildDiscordMessage();
};


