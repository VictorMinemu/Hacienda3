//
// Created by Alberto Romero on 6/6/22.
//

#pragma once

#include <string>
#include "../Config/Config.h"
#include "../Http/Http.h"

#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"
#include "../../Structs/Transaction.h"
#include <mpir.h>
#include <mpirxx.h>

using namespace std::chrono;
using namespace std::chrono_literals;

class Gas {

    public:
        static bool GasTaskRunning;
        static bool OnAGasWave;
        static int GasAttempts;

        static void LaunchTask();
        static bool CheckGas(std::string& gasPriceRaw, Transaction& transaction);

};
