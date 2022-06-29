//
// Created by Alberto Romero on 6/6/22.
//

#include "Gas.h"
#include "../../Utils/PolyHex.h"

bool Gas::GasTaskRunning;
bool Gas::OnAGasWave;
int Gas::GasAttempts;




bool Gas::CheckGas(std::string& gasPriceRaw_t, Transaction& transaction) {

    std::string gasPriceRaw = gasPriceRaw_t;

    mpz_class gasPrice = mpz_class(PolyHex::ToDecimal(gasPriceRaw));

    std::string gas_copy = transaction.gas;
    mpz_class gasLimit = mpz_class(PolyHex::ToDecimal(gas_copy));
    if (gasPrice <= 0 || gasLimit <= 0)
        return false;

    mpz_class weiUnit("1000000000");

    // Check gasPrice or gasLimit is not too low
    if ((gasPrice < (mpz_class(Config::server.minGasPriceGwei) * weiUnit)) || gasLimit < Config::server.gasLimitMinimum) {
        std::cout << "transaction_gas.gasPrice was BELOW minimum minGasPriceGwei or gasLimitMinimum, txID: " << transaction.hash << std::endl;

        Config::PedroFromBlacklist(transaction.from);
        return true;
    }

    if (gasPrice < ((mpz_class(Config::matic.StandardPriceGwei) * weiUnit) * (1 - (Config::server.maxPercentageBelowStandardGas / 100)))) {
        std::cout << "transaction_gas.gasPrice was BELOW 30% of the standard which now is: " << Config::matic.StandardPriceGwei << std::endl
                  << "But used was: " << (gasPrice / weiUnit) << " GWEI";

        return true;
    }

    // Check gasPrice is not too high
    if (gasPrice > (mpz_class(Config::server.maxGasPriceGwei) * weiUnit)) {
        std::cout << "transaction_gas.gasPrice or maxFeePerGas was TOO HIGH! txID: " << transaction.hash << std::endl;

        Config::PedroFromBlacklist(transaction.from);
        return true;
    }

    // Check gasLimit is not too high
    if (gasLimit > mpz_class(Config::server.gasLimitMaximum )) {
        std::cout << "transaction_gas.gasLimit was above maximum of: " <<  Config::server.gasLimitMaximum
                  << std::endl << "His limit: " << gasLimit;

        return true;
    }

    // Check we are not on a "Gas Wave"
    if (Config::matic.StandardPriceGwei >= Config::server.gasWaveTresholdGwei) {

        // To prevent spam
        if (!OnAGasWave) {
            std::cout << std::endl << std::endl << "(!!!) Was Gave detected, stopping transactions for now."
                      << std::endl
                      << "Current Standard GWEI: " << Config::matic.StandardPriceGwei << std::endl;

            OnAGasWave = true;
        }

        return true;
    }

    if (OnAGasWave)  {
        std::cout << std::endl << std::endl << "(!!!) Was Gave ended, Im back to life."
                  << std::endl
                  << "Current Standard GWEI: " << Config::matic.StandardPriceGwei << std::endl;

        OnAGasWave = false;
    }

    return false;
}

void Gas::LaunchTask() {

    if (Gas::GasTaskRunning) {
        std::cout << "Gas task is already running." << std::endl;
        return;
    }

    if (Config::server.polygonscanApiKey.empty())
    {
        throw std::runtime_error("PolygonScan API is empty");
        return;
    }

    Gas::GasTaskRunning = true;

    Http client("https://api.polygonscan.com/api",
                HttpMethod::Get, {
                        {"apiKey", Config::server.polygonscanApiKey},
                        {"module", "gastracker"},
                        {"action", "gasoracle"}
                });

    while (Gas::GasTaskRunning)
    {
        //Http* http = new Http(url +
        //Config::server.polygonscanApiKey, HttpMethod::Get);


        std::string jsonResponse = client.WebRequest();

        Document doc;
        doc.Parse(jsonResponse.c_str());

        //std::string hola = incomingValue["message"].asString();

        try {

            if (doc.HasParseError() || (doc["message"].GetType() != 4 || doc["message"] != "OK")) {
                GasAttempts = 12;

                Config::matic.StandardPriceGwei = stod(doc["result"]["SafeGasPrice"].GetString());
                Config::matic.FastGasPrice = stod(doc["result"]["FastGasPrice"].GetString());

                mpz_class FastPriceToMatic;
                mpz_ui_pow_ui(FastPriceToMatic.get_mpz_t(), 10, 9);
                FastPriceToMatic = mpf_class(Config::matic.FastGasPrice)*FastPriceToMatic;
                std::string matic_to_string = FastPriceToMatic.get_str();
                Config::matic.FastGasPriceHex = "0x"+PolyHex::ToHex(matic_to_string);

                //FastGasPriceHex
                Config::matic.CoinPrice = stod(doc["result"]["UsdPrice"].GetString());
/*
            GasResult gasInfo = GasHelper::GetGasResult();
            std::cout << std::endl << "Successfully Updated Gas Price" << std::endl << "Prioritary: " << Config::matic.FastPriceGwei << " GWEI = " << gasInfo.GasPriceOnGasCoin << " MATIC per GWEI = " << gasInfo.GasPriceOnUsd << " USD per GWEI"  << std::endl
                      << "MATIC price: " << Config::matic.CoinPrice << std::endl << "Promedium USD cost: " << gasInfo.UsdCostPromedium << std::endl;
                      */

                // std::cout << std::endl << "Successfully Updated Gas Price" << std::endl;
            } else {

                if (GasAttempts > 0) {
                    GasAttempts--;
                } else {
                    std::cout << std::endl << "Failed to update Gas price. Stopping..." << std::endl;
                    throw std::runtime_error("Gas Update failed too many times");
                }

                std::cout << std::endl << "Failed to Update Gas Price" << std::endl << "Cached Standard: "
                          << Config::matic.StandardPriceGwei << " GWEI" << std::endl
                          << "Cached MATIC price: " << Config::matic.CoinPrice << std::endl << std::endl;
            }

        } catch (exception& ex) {
            std::cout << std::endl << "Polyscan gas oracle produced an exception: " << ex.what() << std::endl;
            GasAttempts--;
        }


        std::this_thread::sleep_until(system_clock::now() + seconds(3));
    }

}

GasResult Gas::CheckGasProfitability(std::string& gasPriceRaw_t, std::string& tokenAddr, mpf_class& profitInTokenInicial, bool optionalTxsEnabled) {
    if (profitInTokenInicial <= mpz_class(0))
        return {};

    std::string gasPriceRaw = gasPriceRaw_t;
    mpz_class gasPrice = mpz_class(PolyHex::ToDecimal(gasPriceRaw));

    GasResult result {};

    mpz_class pow_decimals_gUnit;
    mpz_ui_pow_ui(pow_decimals_gUnit.get_mpz_t(), 10, 18);

    result.GasPriceOnGasCoin = (mpf_class(gasPrice) / pow_decimals_gUnit); // Convert WEI to GWEI //ok
    //std::cout << "log0: " << result.GasPriceOnGasCoin << std::endl;

    result.GasPriceOnUsd = result.GasPriceOnGasCoin * mpf_class(Config::matic.CoinPrice); //OK
    //std::cout << "log1: " << result.GasPriceOnUsd << std::endl;

    mpf_class avg_gas_used(Config::server.gasLimit * Config::server.gasUsedPromedium);
    //std::cout << "log2: " << avg_gas_used << std::endl;
    result.UsdCostPromedium = result.GasPriceOnUsd * avg_gas_used;
    //std::cout << "log3: " << result.UsdCostPromedium << std::endl;

    if (optionalTxsEnabled)
        result.UsdCostPromedium += mpf_class( Config::server.extra_sells * (result.UsdCostPromedium*0.4) );
        //result.UsdCostPromedium *= mpf_class( ( (Config::server.extra_sells / 2.25) + 1) ); // Los reverts solo usan 35-40% del gas usado en la ejecutada
    //Gas normal 100 GAs fallido 50 : 1 normal + 2 fallidos. por ende: (1*100)+(2*50) = 200 gas usados.
    // Check profitability
    //std::cout << "log4: " << result.UsdCostPromedium << std::endl;

    mpf_class amountPerCoinPriceUsd;
    if (tokenAddr == "0x0d500b1d8e8ef31e21c99d1db9a6444d3adf1270") // WMATIC
        amountPerCoinPriceUsd = mpf_class(Config::matic.CoinPrice);
    else
        amountPerCoinPriceUsd = mpf_class(1);

    /*
    mpz_class pow_decimals_token;
    int decimals_token = Wallet::base_tokens[tokenAddr].get_si();
    mpz_ui_pow_ui(pow_decimals_token.get_mpz_t(), 10, decimals_token);
     */

    result.amountInUsd = profitInTokenInicial * amountPerCoinPriceUsd;

    //std::cout << "log5: " << result.amountInUsd << std::endl;

    if (result.amountInUsd > (result.UsdCostPromedium * 1.05)) // 20% margin to be sure.
        result.profitable = true;

    return result;
}
