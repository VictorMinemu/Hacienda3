//
// Created by Alberto Romero on 31/5/22.
//

#include "PairData.h"



#include "../Config/Config.h"

std::queue<std::string> PairData::update_queue;


std::unordered_map<std::string, std::unordered_map<std::string, Pair>> PairData::getPair;
std::unordered_map<std::string, Pair*> PairData::pairList;

bool PairData::externalDataLoaded;
bool PairData::QueueOnGoing = true;



void PairData::handleWS_UpdateData(Value& data) {

//    Value test = data;

    Value& result = data["params"]["result"];
    Value& topics = result["topics"];

    //Check th event signature.
    if(topics.Size() <= 1 ) return;
    if(!boost::iequals(topics[0].GetString(), Config::server.swapSign)) return;
   // std::cout << "1 -We have to update pair addr: " << result["address"].GetString() << std::endl;

    PairData::update_queue.push(result["address"].GetString());

}


void PairData::processWSQueue() {

    if(PairData::update_queue.empty()) return;
    std::string pair_addr = PairData::update_queue.front();

    PairData::update_queue.pop();
    if(pair_addr.size() > 42) return;

    std::cout << "We have to update pair addr: " << pair_addr << std::endl;
    std::string inputData = "0x0902f1ac";


    Http client("http://" + Config::server.ip + ":" + Config::server.webPort + "/",
                HttpMethod::Post, {},"{\n"
                                     "\t\"jsonrpc\":\"2.0\",\n"
                                     "\t\"method\":\"eth_call\",\n"
                                     "\t\"params\":[\n"
                                     "        {\n"
                                     "        \"to\": \""+ pair_addr + "\",\n"
                                     "        \"data\": \""+inputData+"\",\n"
                                     "        \"gas\": \"0xC3500\"\n"
                                     "        }, \n"
                                     "    \"latest\"\n"
                                     "    ],\n"
                                     "\t\"id\":1\n"
                                     "}");

    std::string jsonResponse = client.WebRequest();
    std::cout << "Contract response: " << jsonResponse << std::endl;





}

[[noreturn]] void PairData::startUpdateThread() {

    while(true){
            PairData::processWSQueue();
    }

}
