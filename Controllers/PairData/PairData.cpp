//
// Created by Alberto Romero on 31/5/22.
//

#include "PairData.h"
#include "../../global.h"


#include "../Config/Config.h"

std::unordered_map<std::string, std::unordered_map<std::string, std::unordered_map<std::string, Pair*> > > PairData::getPair;
std::unordered_map<std::string, Pair> PairData::pairList;

//Cache + duplication control.
SafeQueue<std::string> PairData::update_queue;
std::set<std::string> PairData::queue_controll; //This is used to control the cache duplicates

bool PairData::externalDataLoaded;
bool PairData::QueueOnGoing = true;



void PairData::handleWS_UpdateData(Value& data) {

//    Value test = data;

    Value& result = data["params"]["result"];
    Value& topics = result["topics"];

    //Check th event signature.
    if(topics.Size() <= 1 ) return;
    if(!boost::iequals(topics[0].GetString(), Config::server.swapSign)) return;
    std::cout << "1 -We have to update pair addr: " << result["address"].GetString() << std::endl;

    std::string res = result["address"].GetString();

    if(!PairData::queue_controll.contains(res)){
        PairData::queue_controll.emplace(res);
        PairData::update_queue.push(res);

    }


}


//This function is done just to have a Legacy version. This shoud not be in production.
void PairData::processWSQueue() {

    std::string pair_addr;
    if(!PairData::update_queue.next(pair_addr)) return;


    if(pair_addr.size() > 42) return;


    std::string inputData = "0x0dfe1681";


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
    Document doc;
    doc.Parse(jsonResponse.c_str());
    if(!doc.HasMember("result")) return;
    std::string token0 = doc["result"].GetString();
    token0 = token0.substr(26, 66);

    //Here we get the token1
    inputData = "0xd21220a7";
    Http client2("http://" + Config::server.ip + ":" + Config::server.webPort + "/",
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

    jsonResponse = client2.WebRequest();



    Document doc2;
    doc2.Parse(jsonResponse.c_str());
    if(!doc2.HasMember("result")) return;
    std::string token1 = doc2["result"].GetString();
    token1 = token1.substr(26, 66);

    //Get the pair info from the old smart contract.

    std::string factoryAddressCopy = "5757371414417b8C6CAad45bAeF941aBc7d3Ab32";

    inputData = "0xa9e912da000000000000000000000000" + factoryAddressCopy + "000000000000000000000000" + token0 + "000000000000000000000000" + token1;


    std::string c_addr = "0x1af4234a5895ed3a04621d2a844deb2b27286109";

    std::string json_payload = "{\n"
                               "\t\"jsonrpc\":\"2.0\",\n"
                               "\t\"method\":\"eth_call\",\n"
                               "\t\"params\":[\n"
                               "        {\n"
                               "        \"to\": \""+ c_addr + "\",\n"
                                                              "        \"data\": \""+inputData+"\",\n"
                                                                                               "        \"gas\": \"0xC3500\"\n"
                                                                                               "        }, \n"
                                                                                               "    \"latest\"\n"
                                                                                               "    ],\n"
                                                                                               "\t\"id\":1\n"
                                                                                               "}";
    Http client3("http://" + Config::server.ip + ":" + Config::server.webPort + "/",
                 HttpMethod::Post, {}, json_payload);

    jsonResponse = client3.WebRequest();

    Document doc_r;

    doc_r.Parse(jsonResponse.c_str());

    if(!doc_r.HasMember("result")) return;

    std::string result = doc_r["result"].GetString();
    std::vector<std::string> queryVector = StringConverter::split(StringConverter::remove0x(result), 64);
    Pair pair_data;
    //000000000000000000000000641ca8d96b01db1e14a5fba16bc1e5e508a45f2b000000000000000000000000385eeac5cb85a38a9a07a70c73e0a3271cfb54a700000000000000000000000044a6e0be76e1d9620a7f76588e4509fe4fa8e8c800000000000000000000000000000000000000000000049b235246f24d9a802e0000000000000000000000000000000000000000000164fec54a004ae29adc950000000000000000000000000000000000000000000000000000000000000012

    pair_data.pair_addr = "0x"+queryVector[0].substr(24, 40);
    pair_data.token0 = "0x"+queryVector[1].substr(24, 40);
    pair_data.token1 = "0x"+queryVector[2].substr(24, 40);

    pair_data.reserve_token0 =  mpz_class( PolyHex::ToDecimal(queryVector[3]) ); // I do this here to avoid having to convert the string multiple times making the program run faster.
    pair_data.reserve_token1 =  mpz_class( PolyHex::ToDecimal(queryVector[4]) );





    PairData::updatePairOnMaps(pair_data);

    //std::cout << "We have to update pair addr: " << pair_addr << " data: " << jsonResponse << std::endl << "Payload: " << json_payload << std::endl;
    // std::cout << "Pair data saved on our map t0->t1 reserve token0: " << PairData::getPair[pair_data.token0][pair_data.token1]->reserve_token0 << " t1->t0: " << PairData::getPair[pair_data.token0][pair_data.token1]->reserve_token0 << std::endl;
    std::cout << "Pending transactions on queue" << std::to_string(PairData::update_queue.pending_count()) << std::endl;

    /*
    Document doc3;
    doc3.Parse(jsonResponse.c_str());
    if(!doc.HasMember("result")) return;
    std::string token0 = doc["result"].GetString();
    token0 = token0.substr(26, 66);
     */



    //remove from queue control so it can be added again to the pending
    PairData::queue_controll.erase(pair_addr);
}


void PairData::updatePairOnMaps(Pair& pair_info){

    //Check if the pair is a new one.
    if(PairData::pairList.contains(pair_info.pair_addr)){
        Pair& og_pair = PairData::pairList[pair_info.pair_addr];
        og_pair.reserve_token0 = pair_info.reserve_token0;
        og_pair.reserve_token1 = pair_info.reserve_token1;
    } else{
        PairData::helper_add_to_map(pair_info);

    }

}

void PairData::helper_add_to_map(Pair &pair_info){
    PairData::pairList.emplace(pair_info.pair_addr, pair_info);
    //Check if we already have the token in our array.


    std::unordered_map<std::string, Pair*> temp_map_exchange;
    temp_map_exchange.emplace(pair_info.exchange_router, &PairData::pairList[pair_info.pair_addr]);
    if(PairData::getPair.contains(pair_info.token0)){
        //This is redundant as it shoud always be true because is a new pair.
        /* Disabled for speed
        if(!PairData::getPair[pair_info.token0].contains(pair_info.token1)){

        }
         */

        PairData::getPair[pair_info.token0].emplace(pair_info.token1, temp_map_exchange);
    }else{
        //Here we add a new token to our array.

        //Create the new 2n dimention map that is going to hold the token1. Because is empty we emplace direcly the token1
        std::unordered_map<std::string, std::unordered_map<std::string, Pair*> > temp_map;
        temp_map.emplace(pair_info.token1, temp_map_exchange);
        PairData::getPair.emplace(pair_info.token0, temp_map);

    }


    //Now we do exactly the same but in reverse.
    //Check if we already have the token in our array.
    if(PairData::getPair.contains(pair_info.token1)){
        //This is redundant as it shoud always be true because is a new pair.
        /* Disabled for speed
        if(!PairData::getPair[pair_info.token0].contains(pair_info.token1)){

        }
         */
        PairData::getPair[pair_info.token1].emplace(pair_info.token0, temp_map_exchange);
    }else{
        //Here we add a new token to our array.

        //Create the new 2n dimention map that is going to hold the token1. Because is empty we emplace direcly the token1
        std::unordered_map<std::string, std::unordered_map<std::string, Pair*> > temp_map;
        temp_map.emplace(pair_info.token0, temp_map_exchange);
        PairData::getPair.emplace(pair_info.token1, temp_map);

    }

}



void addNewPair(std::string pair_addr){


}

[[noreturn]] void PairData::startUpdateThread() {

    while(true){
        PairData::processWSQueue();
    }

}

