//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#pragma once

#include <string>
#include <iostream>
#include <unordered_map>
#include <algorithm>

#include "../../Utils/WS/WebSocket.h"

class wsHandler {

    /*ID structure for ws:
        - ID 0-1 : Reserved for starting the WS.
        - ID 2-69 : Reserved for testing.
        - ID 70-1070 : Used for CH1.
        - ID 1071-2071 : Used for CH2.
        - ID 2072-3072 : Used for CH3.

    */

    const int min_id = 70;
    const int max_id = 1070;

    static long id_count;
    static std::unordered_map<std::string, void*> subscribed_functions;
    static std::unordered_map<int, void*> response_queue;



public:
    explicit wsHandler();
    
    bool subscribe(void (*funct)(std::string));

    bool sendMessage(std::string data, void (*funct)(std::string) = nullptr);

    static void messageHandler(client* client, websocketpp::connection_hdl hdl,
                        message_ptr msg);

protected:
    WebSocket* wsLocal;

    websocketpp::connection_hdl connection_hdl;
};


