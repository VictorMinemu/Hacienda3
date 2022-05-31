//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#pragma once

#include <string>
#include <iostream>
#include <unordered_map>
#include <algorithm>

#include "../../Utils/WS/WebSocket.h"
#include "../../Include/rapidjson/rapidjson.h"
#include "../../Include/rapidjson/document.h"

using namespace rapidjson;

class wsHandler {
public:
    /*ID structure for ws:
        - ID 0-1 : Reserved for starting the WS.
        - ID 2-69 : Reserved for testing.
        - ID 70-1070 : Used for CH1.
        - ID 1071-2071 : Used for CH2.
        - ID 2072-3072 : Used for CH3.

    */

    static const int min_id = 70;
    static const int max_id = 1070;

    static long id_count;
    static std::unordered_map<std::string, void(*)(Value&)> subscribed_functions;
    static std::unordered_map<int, void(*)(Value&)> response_queue;

    static WebSocket* wsLocal;

    static websocketpp::connection_hdl connection_hdl;




    explicit wsHandler();
    
    static bool subscribe(std::string event_name, void (*funct)(Value&), std::string params = "");

    static void saveSubscription(Value& data);

    static bool sendMessage(std::string data, void (*funct)(Value&) = nullptr);

    static void messageHandler(client* client, websocketpp::connection_hdl hdl,
                        message_ptr msg);



};


