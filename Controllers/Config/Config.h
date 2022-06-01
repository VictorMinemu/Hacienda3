//
// Created by Victor Ruiz Suñe on 01/06/2022.
//

#pragma once

#include <string>
#include <fstream>
#include <iostream>
#include <set>
#include <exception>

#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../../Include/rapidjson/filereadstream.h"
#include "../../Structs/Global.h"

using namespace rapidjson;

typedef std::string addr;

class Config {

    static bool SaveToBlacklist(addr address);

    public:

        static bool CacheLoaded;
        static std::string _filename;

        static void StartupConfig();
        static void StartupBlacklist();

        static void PedroFromBlacklist(addr address);


        static std::set<addr> addrBlacklist;
        static std::set<addr> tempAddrBlacklist;

        static Server server;
        static Matic matic;

};


