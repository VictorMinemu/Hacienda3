//
// Created by Alberto Romero on 2/6/22.
//

// Implementation of .NET PairServer

#pragma once

#include <string>
#include "../Config/Config.h"
#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../Http/Http.h"

#include "../../Structs/Pair.h"
#include "../PairData/PairData.h"

#include <mpir.h>
#include <mpirxx.h>

#include<boost/algorithm/string.hpp>

#include <boost/serialization/serialization.hpp>
#include <boost/serialization/unordered_map.hpp>
#include <boost/serialization/unordered_set.hpp>
#include <boost/serialization/vector.hpp>
#include <boost/serialization/map.hpp>

#include <boost/archive/text_iarchive.hpp>
#include <boost/archive/text_oarchive.hpp>




#include <iostream>
#include <fstream>

struct DataSeed {
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> FactoryToContractMap; // {Factory, ContractAddress, RouterAddress}
};

class PairServer {

public:
    static bool Initialized;
    static DataSeed Seed;

    static void DoDataSeed();
    static void Fetch();

};
