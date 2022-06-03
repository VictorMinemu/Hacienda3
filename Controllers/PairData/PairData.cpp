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

const int max_hoops = 3;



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

void PairData::generatePaths() {


        //Obtenemos los router
        for (const auto &[factory, unused]: PairServer::Seed.FactoryToContractMap) {
            std::cout << "Starting to generate paths for: " << factory << std::endl;

            for (auto &[pairAddr, pairObj]: pairList) {

                for (const auto &[baseToken_addr, balance] : Wallet::base_tokens) {
                    if (!boost::iequals(pairObj.factory_address, factory)) return;


                    //Calculo path para atacar a los buy.
                    //token-base -> token1 -> token0 -> token-base *Atacamos a un buy.
                    //path[token0][token1] -> base_token ->(...)-> token1 -> token0 -> (... != token1) -> base_token

                    if(!pairObj.paths.contains(pairObj.token0)){
                        std::map<int, std::vector<Path>> attack_buy_paths;
                        attack_buy_paths.emplace(0, std::vector<Path>()); //0: BUY PATHS
                        attack_buy_paths.emplace(1, std::vector<Path>()); //1: SELL PATHS
                        pairObj.paths.emplace(pairObj.token0, attack_buy_paths);
                        pairObj.paths.emplace(pairObj.token1, attack_buy_paths);
                    }


                    //attack_buy_paths.emplace(0, PairData::findPath()) //0: BUY
                    pairObj.paths[pairObj.token0][0].push_back(PairData::findPath(baseToken_addr, pairObj.token1, factory, pairObj.token0));
                    pairObj.paths[pairObj.token0][1].push_back(PairData::findPath(pairObj.token0, baseToken_addr, factory, pairObj.token1));


                    //token-base -> token0 -> token1 -> token-base *Atacamos a un sell.
                    //path[token1][token0] -> base_token ->(...)-> token0 -> token1 -> (... != token0) -> base_token
                    pairObj.paths[pairObj.token1][0].push_back(PairData::findPath(baseToken_addr, pairObj.token0, factory, pairObj.token1));
                    pairObj.paths[pairObj.token1][1].push_back(PairData::findPath(pairObj.token1, baseToken_addr, factory, pairObj.token0));
                }

            }
            std::cout << "Finished generating paths for: " << factory << std::endl;
        }


}

Path PairData::findPath(std::string tokenI, std::string tokenF, std::string factory_addr, std::string exclude_token){
    Path path;

    std::queue<std::string> tokens_to_check;//Store the tokens that we checked to avoid wasting time.

    for (const auto &[token_addr_principal, pairFromToken_principal]: PairData::getPair[tokenF]) {
        std::set<std::string> visited_tokens; //Store the tokens that we already checked.
        int hoops = 0;


        if(!(factory_addr != "") && !pairFromToken_principal.contains(factory_addr)) {

            continue;
        }

        if(tokenI == token_addr_principal && (exclude_token != "" && token_addr_principal != exclude_token)){
            std::vector<std::string>& result = path.swap_path;
            result.insert(result.cbegin(), token_addr_principal);
            path.swap_path_str = StringConverter::prepareAddres(tokenF);

            result.insert(result.cbegin(), tokenI);
            path.swap_path_str =  StringConverter::prepareAddres(tokenI) + path.swap_path_str;
            path.hoops = result.size() -1;

            return path;
            //Return.
        }


        tokens_to_check.push(token_addr_principal);
        std::unordered_map<std::string, std::string> trail; //K: Current V:Past
        while(!tokens_to_check.empty()){
            std::string tokenToCheck = tokens_to_check.front();
            tokens_to_check.pop();

            for (const auto &[token_addr, pairFromToken]: PairData::getPair[tokenToCheck]) {
                if (!visited_tokens.contains(tokenToCheck)) {
                   // hoops++;
                   visited_tokens.emplace(tokenToCheck);
                   trail.emplace(token_addr, tokenToCheck);
                   if(!(factory_addr != "") && !pairFromToken.contains(factory_addr)) {
                       continue;
                   }
                   if(exclude_token != "" && token_addr_principal == token_addr) continue;

                    if(token_addr == tokenI){
                        std::queue<std::string> empty_queue;
                        std::swap(tokens_to_check, empty_queue);

                        std::vector<std::string>& result = path.swap_path;
                        result.insert(result.cbegin(), token_addr);
                        path.swap_path_str = StringConverter::prepareAddres(tokenF);
                        std::string previous = trail[token_addr];
                        while(previous != tokenI){
                            path.swap_path_str =  StringConverter::prepareAddres(previous) + path.swap_path_str;
                            result.insert(result.cbegin(), previous);
                            previous = trail[previous];
                        }
                        result.insert(result.cbegin(), tokenI);
                        path.swap_path_str =  StringConverter::prepareAddres(tokenI) + path.swap_path_str;
                        path.hoops = result.size() -1;

                        return path;


                        //Return.
                    }else{
                        tokens_to_check.push(token_addr);

                    }

                }
            }




          }

    }

    return path;

}


void PairData::processWSQueue() {
    std::string pair_addr;
    if(!PairData::update_queue.next(pair_addr)) return;


    if(pair_addr.size() > 42)
        return;

    //Pair* pP = &pairRef;

    Pair* pairPtr;

    // faster than map.contains (helps when we have many pairs)
    try {

        pairPtr = &PairData::pairList[pair_addr];
        if (pairPtr == nullptr)
            throw std::runtime_error("bambolia");

    } catch (std::exception& ex) {
        std::cout << "(processWSQueue) Pair not found, maybe very new, pair_addr: " << pair_addr << std::endl;
        return;
    }

    Pair& pairRef = *pairPtr; // even tough it comes from a unkown router, the pair address will exist.


    // Get the correct contract address
    const std::string& contract_addr = PairServer::Seed.FactoryToContractMap[pairRef.factory_address].begin()->first;
    if (contract_addr.empty()) {
        std::cout << "(processWSQueue) No contract found for factory_address: " << pairRef.factory_address << std::endl;
        return;
    }

    std::string pair_addr_copy = pair_addr;
    std::string inputData = "0x2923a16d000000000000000000000000" + StringConverter::remove0x(pair_addr_copy);

    Http client("http://" + Config::server.ip + ":" + Config::server.webPort + "/",
                HttpMethod::Post, {},"{\n"
                                     "\t\"jsonrpc\":\"2.0\",\n"
                                     "\t\"method\":\"eth_call\",\n"
                                     "\t\"params\":[\n"
                                     "        {\n"
                                     "        \"to\": \""+ contract_addr + "\",\n"
                                                                       "        \"data\": \""+inputData+"\",\n"
                                                                                                        "        \"gas\": \"0xC3500\"\n"
                                                                                                        "        }, \n"
                                                                                                        "    \"latest\"\n"
                                                                                                        "    ],\n"
                                                                                                        "\t\"id\":1\n"
                                                                                                        "}");

    std::string jsonResponse = client.WebRequest();

    Document reservesDoc;
    reservesDoc.Parse(jsonResponse.c_str());

    if(reservesDoc.HasParseError() || reservesDoc["result"].GetType() != 4) return;

    std::string abiResponse = reservesDoc["result"].GetString();
    StringConverter::remove0x(abiResponse);

    auto queryVector = StringConverter::split(abiResponse, 64);
    if (queryVector.empty() || queryVector.size() < 2) return; // prevent breaking reserves.

    pairRef.reserve_token0 =  mpz_class( PolyHex::ToDecimal(queryVector[0]) );
    pairRef.reserve_token1 =  mpz_class( PolyHex::ToDecimal(queryVector[1]) );



    //PairData::updatePairOnMaps(pair_data); // not needed, its a reference already
    std::cout << "Updated reserves for pair_addr: " << pair_addr << std::endl;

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

