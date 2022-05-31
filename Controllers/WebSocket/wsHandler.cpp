//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#include "wsHandler.h"


using websocketpp::lib::placeholders::_1;
using websocketpp::lib::placeholders::_2;

long wsHandler::id_count = 1;
websocketpp::connection_hdl wsHandler::connection_hdl;
WebSocket* wsHandler::wsLocal;
std::unordered_map<std::string, void(*)(Value&)> wsHandler::subscribed_functions;
std::unordered_map<int, void(*)(Value&)> wsHandler::response_queue;



wsHandler::wsHandler() {
    wsHandler::id_count = wsHandler::min_id;

    //WebSocket ws = WebSocket("ws://" + Config::server.ip + ":" + Config::server.port);
    websocketpp::lib::error_code ec;
    //WebSocket ws = WebSocket("ws://185.31.210.132:8546");

    wsHandler::wsLocal = new WebSocket("ws://185.31.210.132:8546");
    //wsHandler::connection_hdl = wsHandler::wsLocal->c.get_connection("ws://185.31.210.132:8546", ec)->get_handle();

    if (ec) {
        wsHandler::wsLocal->c.get_alog().write(websocketpp::log::alevel::app,
                                  "Get Connection Error: "+ec.message());
        return;
    }


    wsHandler::wsLocal->c.set_message_handler(bind(&wsHandler::messageHandler,&wsHandler::wsLocal->c,websocketpp::lib::placeholders::_1,websocketpp::lib::placeholders::_2));

    wsHandler::wsLocal->Start();

}

void wsHandler::messageHandler(client *client, websocketpp::connection_hdl hdl, message_ptr msg) {

    //Create the Json document and parse the content of the message.
    Document document;
    document.Parse(msg->get_payload().c_str());

    std::cout << "Nuevo mensaje: " << msg->get_payload() << std::endl;

    //Check if is suscription event first to improve speed.
    if(document.HasMember("method")){
        const std::string& subscription = document["params"]["subscription"].GetString();
        if(subscribed_functions.contains(subscription)){
            subscribed_functions[subscription](document);//Call the storef funtion with the parameters.
            //The function the handles the subscription has received the data.
        }
    }else if(document.HasMember("id")){
        const int& id = document["id"].GetInt();
        if(response_queue.contains(id)){
            response_queue[id](document);
            response_queue.erase(id);
        }
    }

}

bool wsHandler::sendMessage(std::string data, void (*funct)(Value&)) {

    int id_copy = wsHandler::id_count; // To avoid getting the id changed over the course of sending the message.
    wsHandler::id_count++; //Increment the id so we can recive multiple messages.
    std::string msg = "{\"id\": "+ std::to_string(id_copy) +", "+ data +"}";


    wsLocal->c.send(connection_hdl,msg,websocketpp::frame::opcode::text);
    if(funct != nullptr){
        wsHandler::response_queue.emplace(id_copy, funct);
    }


    if(wsHandler::id_count > wsHandler::max_id){
        wsHandler::id_count = wsHandler::min_id; //reset the next id to the start of the channel.
    }


    wsLocal->c.get_alog().write(websocketpp::log::alevel::app, "Sent eth_subscribe Message: "+msg);
    return false;
}


bool wsHandler::subscribe(std::string event_name, void (*funct)(Value&), std::string params){
    //Compose the message payload
  std::string message = "\"method\": \"eth_subscribe\", \"params\": [\""+event_name;
  if(params != ""){
     message = message + ","+ params;
  }

  message = message + "\"]";

  subscribed_functions.emplace(std::to_string(wsHandler::id_count), funct);
  sendMessage(message, &wsHandler::saveSubscription);

  return true;

}

void wsHandler::saveSubscription(Value& data){

    assert(data.HasMember("result"));//si no hay result significa que ha dado un error, paramos el bot por si acaso ya que esto pasa solo al inicio.

    const int& id = data["id"].GetInt();
    const std::string& id_s = std::to_string(id);

    if(subscribed_functions.contains(id_s)){
        subscribed_functions.emplace(data["result"].GetString(), subscribed_functions[id_s]);
        subscribed_functions.erase(id_s);
    }

}

