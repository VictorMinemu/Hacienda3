//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#include "wsHandler.h"
using websocketpp::lib::placeholders::_1;
using websocketpp::lib::placeholders::_2;
wsHandler::wsHandler() {
    this->id_count = this->min_id;

    //WebSocket ws = WebSocket("ws://" + Config::server.ip + ":" + Config::server.port);
    websocketpp::lib::error_code ec;
    WebSocket ws = WebSocket("ws://185.31.210.132:8546");

    this->wsLocal = &ws;
    this->connection_hdl = ws.c.get_connection("ws://185.31.210.132:8546", ec)->get_handle();

    if (ec) {
        ws.c.get_alog().write(websocketpp::log::alevel::app,
                                  "Get Connection Error: "+ec.message());
        return;
    }

    client& cMain = ws.c;


    ws.c.set_message_handler(bind(&wsHandler::messageHandler,&ws.c,websocketpp::lib::placeholders::_1,websocketpp::lib::placeholders::_2));

    ws.Start();

}

void wsHandler::messageHandler(client *client, websocketpp::connection_hdl hdl, message_ptr msg) {

}

bool wsHandler::sendMessage(std::string data, void (*funct)(std::string)) {

    int id_copy = wsHandler::id_count; // To avoid getting the id changed over the course of sending the message.
    std::string msg = "{\"id\": "+ std::to_string(id_copy) +", "+ data +"}";


    this->wsLocal->c.send(this->connection_hdl,msg,websocketpp::frame::opcode::text);
    if(funct != nullptr){
        wsHandler::response_queue.emplace(id_copy, funct);
    }

    wsHandler::id_count++; //Increment the id so we can recive multiple messages.

    if(wsHandler::id_count > wsHandler::max_id){
        wsHandler::id_count = wsHandler::min_id; //reset the next id to the start of the channel.
    }


    this->wsLocal->c.get_alog().write(websocketpp::log::alevel::app, "Sent eth_subscribe Message: "+msg);
    return false;
}


