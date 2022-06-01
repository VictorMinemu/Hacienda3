//
// Created by Alberto Romero on 31/5/22.
//

#include "PairData.h"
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


    PairData::update_queue.push(result["address"].GetString());

}


void PairData::processWSQueue() {
    std::string pair_addr = PairData::update_queue.front();

    PairData::update_queue.pop();



    std::cout << "We have to update pair addr: " << pair_addr << std::endl;



    return;

}

void PairData::startUpdateThread() {

    while(PairData::QueueOnGoing){
        if(!PairData::update_queue.empty()){
            PairData::processWSQueue();
        }
    }

}
