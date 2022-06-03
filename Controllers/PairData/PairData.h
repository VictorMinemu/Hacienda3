//
// Created by Alberto Romero on 31/5/22.
//

#pragma once
#include <string>
#include "../../Structs/Pair.h"
#include "../../Structs/Path.h"
#include <boost/algorithm/string.hpp>


#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../Http/Http.h"

#include "../Config/Config.h"


#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../../Utils/StringConverter/StringConverter.h"
#include "../../Utils/PolyHex.h"

#include <mpir.h>
#include <mpirxx.h>
#include <set>

#include "../../Utils/SafeQueue/SafeQueue.h"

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

    static void addNewPair(std::string pair_addr);
    static void updatePairOnMaps(Pair& pair_info);

    static void processWSQueue();
    static void helper_add_to_map(Pair &pair);
    [[noreturn]] static void startUpdateThread();
    static bool QueueOnGoing;

    static void generatePaths();
    static std::vector<Path> findPaths(std::string tokenI, std::string tokenF, std::string factory_addr = "", std::string router_addr = "", std::string exclude_token = "");

protected:



};
