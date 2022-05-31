#include <iostream>
#include <string>
#include <chrono>

//Lib para uint256
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>

#include "./Utils/PolyHex.h"
#include "./Controllers/WebSocket/wsHandler.h"

using namespace std;
using namespace std::chrono;
using namespace boost::multiprecision;

using namespace std::chrono_literals;

void handlePendingTrans(Value& data){

    std::cout << "New transaction: " << data["params"]["result"]["hash"].GetString() << " ." << std::endl;
}

void startWS(){
    std::cout << "Starting WS." << std::endl;
    wsHandler wsH;
}

int main() {
    //TODO: Load config.

    //TODO: Update the pair data form server.

    //TODO: check if pair data lenth is different from last time paths were generated, if is diferent calculate paths.

    //TODO: start the pair data upddater thread.

    //TODO start the thread pool to handle the pending transactions. "Aprox 3 threads for 150 transactions/sec"
    //* If the program is very fast maybe we can do it all in one thread and get better performance, this needs to be checked.
    //* no processing shoud be done in this thread, all the processing is delegrated to the threads on the thread pool.

    //TODO: start the trhead/s that check the logs so we can detect bots and attack them in the future.
    //*We shoud detect backrunning bots to avoid them, because we will loose money for sure if we atatck them. "if we add more gas to be in front of them we will also be infront of their victim so we can't atatck them and make profit"

    //TODO: Start the websocket client and set the message handles for each respectivbe function.

    //TODO: Make profit!!!!


    uint256_t reserves0("5000000");
    uint256_t reserves1("10000");

    uint256_t reserves2("444");



    uint256_t victim_t0_ammount("50500");
    uint256_t victim_t1_ammount("100");

    auto start = high_resolution_clock::now();

    std::string hexTest = "000000000000000000000000000000000000000000000000000000000000d75fc5";
    std::string hexDecoded = PolyHex::ToDecimal(hexTest);
    //intx::uint256 result = hexHelper::hexstrtoint(hexTest);

    //intx::uint256 result = intx::from_string<intx::uint256>("1217829178271872187218972182791782819271897281927891");

    uint256_t result(hexDecoded);

    auto stop = high_resolution_clock::now();
    auto duration1 = duration_cast<microseconds>(stop - start);

    uint256_t t1 = result/10000;

    stop = high_resolution_clock::now();
    auto duration2 = duration_cast<microseconds>(stop - start);



    auto start2 = high_resolution_clock::now();

    cpp_dec_float_100 newReserves = (reserves0 + victim_t0_ammount).convert_to<cpp_dec_float_100>();
    float priceImpact = (newReserves/reserves0.convert_to<cpp_dec_float_100>()).convert_to<float>();
    stop = high_resolution_clock::now();
    auto duration_pi = duration_cast<microseconds>(stop - start2);
    auto duration_total = duration_cast<microseconds>(stop - start);

    std::cout << "/!\\ Decode from hex :" << duration1.count() <<"mms res: "<< to_string(result) << endl;
    std::cout << "/!\\ Division by decimals '4' :" << duration2.count() <<"mms res: "<< to_string(t1) << endl;

    std::cout << "Now simulating attack calculations: ";


    std::cout << "/!\\ PI time:" << duration_pi.count() << "mms | Total: " << duration_total.count() <<"mms || r suma: " <<  to_string(newReserves) <<"res: "<< to_string(priceImpact) << endl;



    std::cout << "--------------------------------" << std::endl;


    std::thread ws_th(startWS);


    std::this_thread::sleep_until(system_clock::now() + seconds(2));
    std::cout << "Subscribing WS." << std::endl;

    wsHandler::subscribe("newPendingTransactions", &handlePendingTrans);





    std::cout << std::endl << std::endl << "STATUS: RUNNING" << std::endl;
    std::cin.ignore();

    return 0;
}


