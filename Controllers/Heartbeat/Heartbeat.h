//
// Created by Alberto Romero on 15/6/22.
//

#pragma once

#include "../Config/Config.h"
#include "../Http/Http.h"
#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../../Structs/Transaction.h"

using namespace std::chrono;
using namespace std::chrono_literals;

class Heartbeat {

    public:
        static bool ProcessRunning;

        static void StartBeating();

};



