//
// Created by Alberto Romero on 31/5/22.
//

#pragma once
#include <string>
#include "../../Structs/Pair.h"
#include <boost/algorithm/string.hpp>


#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../Http/Http.h"

#include "../Config/Config.h"

#include <queue>
#include <unordered_map>

#include "../../Utils/StringConverter/StringConverter.h"
#include "../../Utils/PolyHex.h"

#include <mpir.h>
#include <mpirxx.h>


using namespace rapidjson;

class PairData {

    static bool externalDataLoaded;

public:
    static std::queue<std::string> update_queue;

    static std::unordered_map<std::string, std::unordered_map<std::string, Pair*>> getPair;
    static std::unordered_map<std::string, Pair> pairList;


    bool loadExternalData();

    static void handleWS_UpdateData(Value& value);

    static void addNewPair(std::string pair_addr);
    static void updatePairOnMaps(Pair& pair_info);

    static void processWSQueue();

    [[noreturn]] static void startUpdateThread();
    static bool QueueOnGoing;

protected:


};
