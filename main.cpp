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
    // Load Config
    Config::StartupConfig();
    Config::StartupBlacklist();

    // DataSeed and load from .NET PairServer
    PairServer::DoDataSeed();
    PairServer::Fetch();

    //TODO: check if pair data lenth is different from last time paths were generated, if is diferent calculate paths.

    //TODO: start the pair data upddater thread.

    //TODO start the thread pool to handle the pending transactions. "Aprox 3 threads for 150 transactions/sec"
    //* If the program is very fast maybe we can do it all in one thread and get better performance, this needs to be checked.
    //* no processing shoud be done in this thread, all the processing is delegrated to the threads on the thread pool.

    //TODO: start the trhead/s that check the logs so we can detect bots and attack them in the future.
    //*We shoud detect backrunning bots to avoid them, because we will loose money for sure if we atatck them. "if we add more gas to be in front of them we will also be infront of their victim so we can't atatck them and make profit"

    //TODO: Start the websocket client and set the message handles for each respectivbe function.

    //TODO: Make profit!!!!


    mpz_class reserves0("500000000000000000000");
    mpz_class reserves1 = 50;


    mpz_class victim_t0_ammount = 30;
    mpz_class victim_t1_ammount = 30;

    auto start = high_resolution_clock::now();



   // std::string hexTest = "000000000000000000000000000000000000000000000000000000000000d75fc5";
    std::string hexTest = "00000000000000000000000000000000000000000000000001a055690d9db80000";

    std::string hexDecoded = PolyHex::ToDecimal(hexTest);
    //intx::uint256 result = hexHelper::hexstrtoint(hexTest);

    //intx::uint256 result = intx::from_string<intx::uint256>("1217829178271872187218972182791782819271897281927891");

    mpz_class result(hexDecoded);

    auto stop = high_resolution_clock::now();
    auto duration1 = duration_cast<microseconds>(stop - start);



    stop = high_resolution_clock::now();
    auto duration2 = duration_cast<microseconds>(stop - start);


    auto stop2 = high_resolution_clock::now();
    auto start2 = high_resolution_clock::now();

    mpz_class newReserves = reserves0 + result;


    mpf_class reserves0_f = reserves0;
    mpf_class priceImpact = (newReserves/reserves0_f);

    stop2 = high_resolution_clock::now();

    auto duration_pi1 = duration_cast<microseconds>(stop - start2);
    auto duration_pi2 = duration_cast<microseconds>(stop2 - start2);
    auto duration_total = duration_cast<microseconds>(stop2 - start);



    std::cout << "/!\\ Decode from hex :" << duration1.count() <<"mms res: "<< result << endl;
    //std::cout << "/!\\ Division by decimals '18' :" << duration2.count() <<"mms res: "<< t1 << endl;

    std::cout << "Now simulating attack calculations: " << std::endl;


    std::cout << "/!\\ PI time:" << duration_pi1.count() + duration_pi2.count() << "mms | Total: " << duration_total.count() <<"mms || r suma: " <<  newReserves <<"res: "<< priceImpact << endl;



    std::cout << "--------------------------------" << std::endl;


    std::thread ws_th(startWS);
    std::thread temp_t;



    std::this_thread::sleep_until(system_clock::now() + seconds(2));
    std::cout << "Starting WS." << std::endl << std::endl;

    std::cout << "------------Subscribing to pending transactions: ------------"  << std::endl;
    wsHandler::subscribe("newPendingTransactions", &Transactions::handleWS_PendingTransactions);
    std::cout << "Starting threads to process pending Transactions." << std::endl;
    std::thread process_pending_transactionsTH1(Transactions::start_thread);
    std::thread process_pending_transactionsTH2(Transactions::start_thread);
    std::thread process_pending_transactionsTH3(Transactions::start_thread);
    std::thread process_pending_transactionsTH4(Transactions::start_thread);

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


