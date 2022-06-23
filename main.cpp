#include <iostream>
#include <string>
#include <chrono>

#include <mpir.h>
#include <mpirxx.h>
#include <thread>


#include "./Utils/PolyHex.h"
#include "./Controllers/WebSocket/wsHandler.h"
#include "./Controllers/Config/Config.h"
#include "./Controllers/PairData/PairData.h"
#include "./Controllers/Transactions/Transactions.h"
#include "./Controllers/PairServer/PairServer.h"

#include "./Controllers/Wallet/Wallet.h"

#include "./Controllers/Gas/Gas.h"

#include "./Controllers/Heartbeat/Heartbeat.h"

#include "./global.h"
using namespace std;
using namespace std::chrono;


using namespace std::chrono_literals;

void handlePendingTrans(Value& data){

    std::cout << "New transaction: " << data["params"]["result"]["hash"].GetString() << " ." << std::endl;
}

void startWS(){
    std::cout << "Starting WS." << std::endl;
    wsHandler wsH;
}

int main() {

    std::cout << "\n"
                 "  _    _            _                _         ____   ___  \n"
                 " | |  | |          (_)              | |       |___ \\ / _ \\ \n"
                 " | |__| | __ _  ___ _  ___ _ __   __| | __ _    __) | | | |\n"
                 " |  __  |/ _` |/ __| |/ _ \\ '_ \\ / _` |/ _` |  |__ <| | | |\n"
                 " | |  | | (_| | (__| |  __/ | | | (_| | (_| |  ___) | |_| |\n"
                 " |_|  |_|\\__,_|\\___|_|\\___|_| |_|\\__,_|\\__,_| |____(_)___/ \n"
                 "                                                           \n"
                 "                                                           " << std::endl<< std::endl<< std::endl;

    /**
    mpf_class demoNumber("250.28939");
    mpf_class result = PairData::toInt(demoNumber);
     **/

    /**
    mpf_class dababui(5);
    mpz_class demoNumber2(dababui);
    **/

    // Load Config
    Config::StartupConfig();
    Config::StartupBlacklist();

    //Startup wallets
    Wallet::Seed();

    //LOAD THIS FROM CONFIG IN PRODUCTION:
    Wallet::base_tokens.emplace("0xc2132d05d31c914a87c6611c10748aeb04b58e8f", mpz_class(6));
    Wallet::base_tokens.emplace("0x8f3cf7ad23cd3cadbd9735aff958023239c6a063", mpz_class(18));
    Wallet::base_tokens.emplace("0x2791bca1f2de4661ed88a30c99a7a9449aa84174", mpz_class(6));
    Wallet::base_tokens.emplace("0x0d500b1d8e8ef31e21c99d1db9a6444d3adf1270", mpz_class(18));


    // DataSeed and load from .NET PairServer
    PairServer::DoDataSeed();
    PairServer::Fetch();

    // Launch Gas Thread
    std::thread gasUpdateThread(Gas::LaunchTask);

    // Launch Heartbeat Thread
    std::thread beatThread(Heartbeat::StartBeating);

    // Launch Nonces Update Thread
    std::thread noncesThread(Wallet::CallUpdateNoncesThreaded);

    //TODO: check if pair data lenth is different from last time paths were generated, if is diferent calculate paths.

    //TODO: start the pair data upddater thread.

    //TODO start the thread pool to handle the pending transactions. "Aprox 3 threads for 150 transactions/sec"
    //* If the program is very fast maybe we can do it all in one thread and get better performance, this needs to be checked.
    //* no processing shoud be done in this thread, all the processing is delegrated to the threads on the thread pool.

    //TODO: start the trhead/s that check the logs so we can detect bots and attack them in the future.
    //*We shoud detect backrunning bots to avoid them, because we will loose money for sure if we atatck them. "if we add more gas to be in front of them we will also be infront of their victim so we can't atatck them and make profit"

    //TODO: Start the websocket client and set the message handles for each respectivbe function.

    //TODO: Make profit!!!!




    std::cout << "Starting WS." << std::endl << std::endl;
    std::thread ws_th(startWS);
    std::thread temp_t;

    std::this_thread::sleep_until(system_clock::now() + seconds(2));


    std::cout << "------------Subscribing to pending transactions: ------------"  << std::endl;
    wsHandler::subscribe("newPendingTransactions", &Transactions::handleWS_PendingTransactions);
    std::cout << "Starting threads to process pending Transactions." << std::endl;
    std::thread process_pending_transactionsTH1(Transactions::start_thread);
    std::thread process_pending_transactionsTH2(Transactions::start_thread);
    std::thread process_pending_transactionsTH3(Transactions::start_thread);
    std::thread process_pending_transactionsTH4(Transactions::start_thread);
    std::thread process_pending_transactionsTH5(Transactions::start_thread);
    std::thread process_pending_transactionsTH6(Transactions::start_thread);

    std::cout << "------------Subscribing to LOGS: ------------" << std::endl;
    wsHandler::subscribe("logs", &PairData::handleWS_UpdateData, "{}");
    std::cout << "Starting threads to process logs 'update pairs'." << std::endl;
    std::thread updatePairsTH1(PairData::startUpdateThread);
    std::thread updatePairsTH2(PairData::startUpdateThread);
    std::thread updatePairsTH3(PairData::startUpdateThread);




    std::cout << std::endl << std::endl << "STATUS: RUNNING | Pairs:" <<  std::to_string(PairData::pairList.size()) << " | TOKEN COMBINATIONS: " << std::to_string(PairData::getPair.size()) << std::endl;

    std::cin.ignore();

    return 0;
}


