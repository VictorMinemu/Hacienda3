//
// Created by Victor Ruiz Suñe on 01/06/2022.
//
#include <string>
#include <unordered_map>

#include <mpir.h>
#include <mpirxx.h>

#pragma once

struct Matic {

   double StandardPriceGwei; // store as bigint
   double FastGasPrice;
   std::string FastGasPriceHex;
   double CoinPrice;
};

typedef std::string addr;

struct Server {

    std::string config_name;
    int extra_sells;
    int delay_extra_sells;
    addr backrun_addr;
    addr h3_addr;
    std::string server_id;
    double token_ammout_debug;
    std::string ip;
    std::string port;
    std::string webPort;
    std::string explorerIP;
    std::string explorerPort;

    bool secure;

    std::string polygonscanApiKey;
    addr quickswapSmartContractAddress;
    addr sushiswapSmartContractAddress;

    float gasMultiplier;
    double gasLimit;
    double gasLimitMinimum;
    double gasLimitMaximum;

    double gasUsedPromedium;
    double gasLimitPromedium;

    double maxGasPriceGwei;
    double minGasPriceGwei;

    double gasWaveTresholdGwei;

    std::string chain;

    double maxPercentageBelowStandardGas;

    std::string swapSign;

};

struct GasResult {
    mpf_class GasPriceOnGasCoin;
    mpf_class GasPriceOnUsd;
    mpf_class UsdCostPromedium;
    mpf_class amountInUsd;

    bool profitable;
};