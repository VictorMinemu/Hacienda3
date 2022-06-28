//
// Created by Alberto Romero on 31/5/22.
//

#pragma once
#include <string>
#include <thread>
#include "../../Structs/Pair.h"
#include "../../Structs/Path.h"
#include "../../Structs/Transaction.h"




#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../Http/Http.h"

#include "../Config/Config.h"


#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <iterator>

#include "../../Utils/StringConverter/StringConverter.h"
#include "../../Utils/PolyHex.h"

#include <mpir.h>
#include <mpirxx.h>
#include <set>

#include "../../Utils/SafeQueue/SafeQueue.h"
#include "../../Utils/ArrayHelper.h"

#include "../PairServer/PairServer.h"
#include "../Wallet/Wallet.h"


using namespace rapidjson;




unsigned constexpr QUEUE_CAPACITY = 500;

class PairData {

    static bool externalDataLoaded;

public:
    static std::set<std::string> queue_controll;
    static SafeQueue<std::string> update_queue;

    /*
     * Uso getPair[token0addr][token1addr][exhange_router_addr]
     * @return
     */
    static std::unordered_map<std::string, std::unordered_map<std::string, std::unordered_map<std::string, Pair*> > > getPair;
    static std::unordered_map<std::string, Pair> pairList;



    static void handleWS_UpdateData(Value& value);
    static void addPairToUpdateQueue(std::string pair_addr);

    static void addNewPair(std::string pair_addr);
    static void updatePairOnMaps(Pair& pair_info);

    static void processWSQueue();
    static void helper_add_to_map(Pair &pair);
    [[noreturn]] static void startUpdateThread();
    static bool QueueOnGoing;

    static void generatePaths();
    static void generatePaths_MT();
    static void generatePaths_helper(std::unordered_map<std::string, Pair> pairs);
    static void generatePaths_helper_mt(const boost::sub_range<const std::unordered_map<std::string,Pair>> pairs);
    static std::vector<Path> findPaths(const std::string& tokenI, const std::string& tokenF, const std::string& factory_addr = "", const std::string& exclude_token = "");
    static std::vector<mpz_class> getEaEb(std::string tokenIN, std::vector<Pair*> path, double fee);
    static std::vector<mpf_class> getEaEbV2(std::string tokenIN, std::vector<Pair*> path, double fee);
    static mpf_class toInt(mpf_class numWithDec);
    static mpz_class getAmountOut(mpf_class amountIn, mpf_class reserveIn, mpf_class reserveOut);
    static mpz_class getAmountOut(mpf_class amountIn, mpz_class reserveIn, mpz_class reserveOut);
    static mpf_class getOptimalAmount(mpf_class& Ea, mpf_class& Eb); //no tuple
    static mpf_class getOptimalAmount(mpz_class& Ea, mpz_class& Eb); //no tuple
    static mpf_class testPath(std::string tokenIN, std::vector<Pair *> path, double fee);
    static void SendDiscordMessage(const Transaction& tx, const mpf_class& PI, addr pairAddr, int mms);
protected:



};
