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

const int max_hoops = 4;
mpf_class d1000(1000);
mpf_class d997(997);


void PairData::handleWS_UpdateData(Value& data) {

//    Value test = data;

    Value& result = data["params"]["result"];
    Value& topics = result["topics"];

    //Check th event signature.
    if(topics.Size() <= 1 ) return;
    if(!boost::iequals(topics[0].GetString(), Config::server.swapSign)) return;
    //std::cout << "1 -We have to update pair addr: " << result["address"].GetString() << std::endl;

    std::string res = result["address"].GetString();

    if(!PairData::queue_controll.contains(res)){
        PairData::queue_controll.emplace(res);
        PairData::update_queue.push(res);

    }


}


//addPairToUpdateQueue

void PairData::addPairToUpdateQueue(std::string pair_addr) {



    if(!PairData::queue_controll.contains(pair_addr)){
        PairData::queue_controll.emplace(pair_addr);
        PairData::update_queue.push(pair_addr);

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



    if(PairData::getPair.contains(pair_info.token0)){
        //This is redundant as it shoud always be true because is a new pair.
        /* Disabled for speed
        if(!PairData::getPair[pair_info.token0].contains(pair_info.token1)){

        }
         */

        if(PairData::getPair[pair_info.token0].contains(pair_info.token1)){
            PairData::getPair[pair_info.token0][pair_info.token1].emplace(pair_info.exchange_router, &PairData::pairList[pair_info.pair_addr]);
        }else{
            std::unordered_map<std::string, Pair*> temp_map_exchange;
            temp_map_exchange.emplace(pair_info.exchange_router, &PairData::pairList[pair_info.pair_addr]);

            PairData::getPair[pair_info.token0].emplace(pair_info.token1, temp_map_exchange);
        }

    }else{
        //Here we add a new token to our array.

        //Create the new 2n dimention map that is going to hold the token1. Because is empty we emplace direcly the token1

        std::unordered_map<std::string, Pair*> temp_map_exchange;
        temp_map_exchange.emplace(pair_info.exchange_router, &PairData::pairList[pair_info.pair_addr]);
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

        if(PairData::getPair[pair_info.token1].contains(pair_info.token0)){
            PairData::getPair[pair_info.token1][pair_info.token0].emplace(pair_info.exchange_router, &PairData::pairList[pair_info.pair_addr]);
        }else{
            std::unordered_map<std::string, Pair*> temp_map_exchange;
            temp_map_exchange.emplace(pair_info.exchange_router, &PairData::pairList[pair_info.pair_addr]);
            PairData::getPair[pair_info.token1].emplace(pair_info.token0, temp_map_exchange);
        }


    }else{
        //Here we add a new token to our array.

        //Create the new 2n dimention map that is going to hold the token1. Because is empty we emplace direcly the token1
        std::unordered_map<std::string, Pair*> temp_map_exchange;
        temp_map_exchange.emplace(pair_info.exchange_router, &PairData::pairList[pair_info.pair_addr]);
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


        PairData::generatePaths_helper(pairList);


}

void PairData::generatePaths_MT() {

    int cores = std::thread::hardware_concurrency()/2; //Use half of the phisical cpu cores.
    std::cout << "Starting to generate paths using " << cores << " CPU Threads." << std::endl;

    std::vector<std::thread> threads;

    for(const auto mapSlice_pairs : ArrayHelper::split(pairList, cores)) {

        std::cout << "  Starting thread " << threads.size() << std::endl;
        std::thread th(PairData::generatePaths_helper_mt, mapSlice_pairs);

        threads.push_back(move(th));

        std::cout << "  Started thread " << threads.size() << std::endl;

    }

    std::cout << "---------------------------------------" << std::endl;
    for (std::thread & th : threads)
    {
        // If thread Object is Joinable then Join that thread.
        if (th.joinable())
            th.join();
        std::cout << "  Thread: " << th.get_id() << " finished processing paths." << std::endl;

    }



}


bool comparePaths(Path path1, Path path2){
    return path1.hoops < path2.hoops;
}

void PairData::generatePaths_helper_mt(const boost::sub_range<const std::unordered_map<std::string,Pair>> pairs) {
    for (const auto &[factory, unused]: PairServer::Seed.FactoryToContractMap) {
        std::cout << "Starting to generate paths for: " << factory << std::endl;

        for (auto &[pairAddr, pairObj_local]:  pairs) {

            Pair& pairObj = pairList[pairAddr];
            if(pairObj.processed) continue;
            if (!boost::iequals(pairObj.factory_address, factory)) continue;
            for (const auto &[baseToken_addr, balance] : Wallet::base_tokens) {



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


                std::vector<Path> buy_paths;
                std::vector<Path> sell_paths;
                buy_paths = PairData::findPaths(baseToken_addr, pairObj.token1, factory, pairObj.token0);
                sell_paths = PairData::findPaths(pairObj.token0, baseToken_addr, factory, pairObj.token1);

                //Move the data to the stored paths.
                pairObj.paths[pairObj.token0][0].insert(pairObj.paths[pairObj.token0][0].end(), std::make_move_iterator(buy_paths.begin()), std::make_move_iterator(buy_paths.end()));
                pairObj.paths[pairObj.token0][1].insert(pairObj.paths[pairObj.token0][1].end(), std::make_move_iterator(sell_paths.begin()), std::make_move_iterator(sell_paths.end()));


                //token-base -> token0 -> token1 -> token-base *Atacamos a un sell.
                //path[token1][token0] -> base_token ->(...)-> token0 -> token1 -> (... != token0) -> base_token

                buy_paths = PairData::findPaths(baseToken_addr, pairObj.token0, factory, pairObj.token1);
                sell_paths = PairData::findPaths(pairObj.token1, baseToken_addr, factory, pairObj.token0);

                std::sort(buy_paths.begin(), buy_paths.end(), comparePaths );
                std::sort(sell_paths.begin(), sell_paths.end(), comparePaths );

                pairObj.paths[pairObj.token1][0].insert(pairObj.paths[pairObj.token1][0].end(), std::make_move_iterator(buy_paths.begin()), std::make_move_iterator(buy_paths.end()));
                pairObj.paths[pairObj.token1][1].insert(pairObj.paths[pairObj.token1][1].end(), std::make_move_iterator(sell_paths.begin()), std::make_move_iterator(sell_paths.end()));

                pairObj.processed = true;

            }

        }
        std::cout << "Finished generating paths for: " << factory << std::endl;
    }
}



void PairData::generatePaths_helper(std::unordered_map<std::string, Pair> pairs) {
    for (const auto &[factory, unused]: PairServer::Seed.FactoryToContractMap) {
        std::cout << "Starting to generate paths for: " << factory << std::endl;

        for (auto &[pairAddr, pairObj_local]:  pairs) {

            Pair& pairObj = pairList[pairAddr];
            if(pairObj.processed) continue;
            if (!boost::iequals(pairObj.factory_address, factory)) continue;
            for (const auto &[baseToken_addr, balance] : Wallet::base_tokens) {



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


                std::vector<Path> buy_paths;
                std::vector<Path> sell_paths;
                buy_paths = PairData::findPaths(baseToken_addr, pairObj.token1, factory, pairObj.token0);
                sell_paths = PairData::findPaths(pairObj.token0, baseToken_addr, factory, pairObj.token1);

                //Move the data to the stored paths.
                pairObj.paths[pairObj.token0][0].insert(pairObj.paths[pairObj.token0][0].end(), std::make_move_iterator(buy_paths.begin()), std::make_move_iterator(buy_paths.end()));
                pairObj.paths[pairObj.token0][1].insert(pairObj.paths[pairObj.token0][1].end(), std::make_move_iterator(sell_paths.begin()), std::make_move_iterator(sell_paths.end()));


                //token-base -> token0 -> token1 -> token-base *Atacamos a un sell.
                //path[token1][token0] -> base_token ->(...)-> token0 -> token1 -> (... != token0) -> base_token

                buy_paths = PairData::findPaths(baseToken_addr, pairObj.token0, factory, pairObj.token1);
                sell_paths = PairData::findPaths(pairObj.token1, baseToken_addr, factory, pairObj.token0);

                pairObj.paths[pairObj.token1][0].insert(pairObj.paths[pairObj.token1][0].end(), std::make_move_iterator(buy_paths.begin()), std::make_move_iterator(buy_paths.end()));
                pairObj.paths[pairObj.token1][1].insert(pairObj.paths[pairObj.token1][1].end(), std::make_move_iterator(sell_paths.begin()), std::make_move_iterator(sell_paths.end()));

                pairObj.processed = true;




            }

        }
        std::cout << "Finished generating paths for: " << factory << std::endl;
    }
}



std::vector<Path> PairData::findPaths(const std::string& tokenI, const std::string& tokenF, const std::string& factory_addr, const std::string& exclude_token){
    std::vector<Path> paths;

    if(PairData::getPair[tokenF].size() <= 1) return paths;//Not enought pairs to make a search.

    if(tokenI == tokenF){

        Path path;

        std::vector<std::string>& result = path.swap_path;

        result.push_back(tokenF);
        std::string tokenF_c = tokenF;

        path.swap_path_str = StringConverter::prepareAddres(tokenF_c);

        paths.push_back(path);

        return paths;
    }

    std::queue<std::string> tokens_to_check;//Store the tokens that we checked to avoid wasting time.

    std::unordered_map<std::string, std::string> trail; //K: Current V:Past

    std::set<std::string> visited_tokens; //Store the tokens that we already checked.

    //Here its starts the search algorithm.
    tokens_to_check.push(tokenF);
    std::string previousToken_temp; //Used to calculate hoops.

    while(!tokens_to_check.empty()){

        //Speed up search. Having to much hoops makes it very difficult to make profit.
        std::string tokenToCheck = tokens_to_check.front();
        tokens_to_check.pop();
        if(exclude_token != "" && tokenToCheck == exclude_token) continue;

        //Check how many hoops we have to avoid wasting time on paths too large.
        if(trail.contains(tokenToCheck)){
            std::string previous = trail[tokenToCheck]; //Check the trail from the token that we'r checking.
            int hoops = 1; //We start a t 1 because we already have the hoop from TokenF to tokenx.
            while(previous != tokenF && !previous.empty()){
                hoops++;
                previous = trail[previous];
            }

            if(hoops > max_hoops){

                return paths;
            }
        }


        for (const auto &[token_addr, pairFromToken]: PairData::getPair[tokenToCheck]) {

            if (!visited_tokens.contains(token_addr)) {
                // hoops++;
                visited_tokens.emplace(token_addr);

                if(exclude_token != "" && token_addr == exclude_token) continue;

                if(!(factory_addr != "") && !pairFromToken.contains(factory_addr)) {
                    continue; //This token is not from the selected Exchange.
                }

                trail.emplace(token_addr, tokenToCheck);


                if(token_addr == tokenI){
                    //std::cout << "Found Path" << std::endl;
                    Path path;
                    std::queue<std::string> empty_queue;
                    std::swap(tokens_to_check, empty_queue);

                    std::vector<std::string>& result = path.swap_path;

                    result.push_back(token_addr);

                    std::string tokenI_c = tokenI;
                    std::string tokenF_c = tokenF;

                    path.swap_path_str = StringConverter::prepareAddres(tokenI_c);

                    std::string previous = trail[token_addr]; //Check the trail from the token that we'r checking.
                    while(previous != tokenF && !previous.empty()){
                        path.swap_path_str = path.swap_path_str + StringConverter::prepareAddres(previous);
                        result.push_back(previous);
                        ///result.insert(result.cbegin(), previous);
                        previous = trail[previous];
                    }
                    // result.insert(result.cbegin(), tokenF);
                    path.swap_path_str =  path.swap_path_str + StringConverter::prepareAddres(tokenF_c);
                    result.push_back(tokenF);
                    path.hoops = result.size() -1;
                    paths.push_back(path);
                    if(path.hoops > max_hoops){
                        return paths; // if we allready have more than the paths we desire then we return the paths found + 1 with one extra hoop.
                    }else{
                        continue;
                    }
                     // Así evitamos que otros pairs tambien encuentren este token.


                }
                //Problem solved: this line shoud be here becaus eif the path is found it will create an endless loop if its avove.
                tokens_to_check.push(token_addr);


            }//End check if visited.

        }//End for loop

    }//End while

    /*
     * Process the data and return.
     */



    return paths;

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

    if(pairRef.exchange_router == "new") return; //New pair, we don't know from where it comes.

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

    if(reservesDoc.HasParseError() || reservesDoc["result"].GetType() != 5) return;

    std::string abiResponse = reservesDoc["result"].GetString();
    StringConverter::remove0x(abiResponse);

    auto queryVector = StringConverter::split(abiResponse, 64);
    if (queryVector.empty() || queryVector.size() < 2) return; // prevent breaking reserves.

    pairRef.reserve_token0 =  mpz_class( PolyHex::ToDecimal(queryVector[0]) );
    pairRef.reserve_token1 =  mpz_class( PolyHex::ToDecimal(queryVector[1]) );



    //PairData::updatePairOnMaps(pair_data); // not needed, its a reference already
    //std::cout << "Updated reserves for pair_addr: " << pair_addr << std::endl;

    //std::cout << "We have to update pair addr: " << pair_addr << " data: " << jsonResponse << std::endl << "Payload: " << json_payload << std::endl;
    // std::cout << "Pair data saved on our map t0->t1 reserve token0: " << PairData::getPair[pair_data.token0][pair_data.token1]->reserve_token0 << " t1->t0: " << PairData::getPair[pair_data.token0][pair_data.token1]->reserve_token0 << std::endl;
   // std::cout << "Pending transactions on queue" << std::to_string(PairData::update_queue.pending_count()) << std::endl;



    //remove from queue control so it can be added again to the pending
    PairData::queue_controll.erase(pair_addr);
}

/*
std::vector<mpf_class> PairData::getEaEb(std::string tokenIN, std::vector<Pair *> path, double fee) {

    double fee_2 = 1- fee;
    mpf_class Ea(0);
    mpf_class Eb(0);

    mpf_class Ra(0);
    mpf_class Rb(0);
    mpf_class Rb1(0);
    mpf_class Rc(0);

    int counter = 0;
    std::string tokenOut = tokenIN;



    mpz_class ammount_final(1);
    mpz_class ammount_final_og;
    std::string tokenI = tokenIN;

    mpz_class reserve_token0;
    mpz_class reserve_token1;
    for(Pair* pair : path){


        if(pair->token0 == tokenIN){
            tokenI = pair->token1;
            reserve_token0 = pair->token0;
            reserve_token1 = pair->token1;
        }else{
            tokenI = pair->token0;
            reserve_token0 = pair->token1;
            reserve_token1 = pair->token0;
        }
        if(counter == 0){
            ammount_final = reserve_token0;
            ammount_final_og = ammount_final;
        }


        mpf_class price(reserve_token1/reserve_token0);
        ammount_final *= price;
        ammount_final -= ammount_final * fee;

        /*
        if(counter == 0){
            if(tokenIN == pair->token0){
                tokenOut = pair->token1;
            }else{
                tokenOut = pair->token0;
            }
        }else if (counter == 1){
            Ra = path[0]->reserve_token0;
            Rb = path[0]->reserve_token1;
            if(tokenIN == path[0]->token1){
                std::swap(Ra,Rb);
            }
            Rb1 = pair->reserve_token0;
            Rc = pair->reserve_token1;
            if(tokenOut == pair->token1){
                std::swap(Rb1, Rc);
                tokenOut = pair->token0;
            }else{
                tokenOut = pair->token1;
            }

            Ea = Ra*Rb1/(Rb1+(fee_2*Rb));
            Eb = (fee*Rb*Rc)/(Rb1+fee_2*Rb);
        }else{
            Ra = Ea;
            Rb = Eb;
            Rb1 = pair->reserve_token0;
            Rc = pair->reserve_token1;

            //Comprovamso si el token saliente del anterior swap si es nuestro token1 o 0 para poner los datos en ordern.
            if(tokenOut == pair->token1){
                std::swap(Rb1, Rc);
                tokenOut = pair->token0;
            }else{
                tokenOut = pair->token1;
            }

            Ea = Ra*Rb1/(Rb1+(fee_2*Rb));
            Eb = (fee*Rb*Rc)/(Rb1+fee_2*Rb);

        }




        counter++;



    }


    return {ammount_final_og, ammount_final};
}

*/


std::vector<mpz_class> PairData::getEaEb(std::string tokenIN, std::vector<Pair *> path, double fee_in) {

    mpf_class fee(1- fee_in);
    mpz_class Ea(0);
    mpz_class Eb(0);

    mpz_class Ra(0);
    mpz_class Rb(0);
    mpz_class Rb1(0);
    mpz_class Rc(0);

    int counter = 0;
    std::string tokenOut = tokenIN;

    for(Pair* pair : path){
        if(counter == 0){
            if(tokenIN == pair->token0){
                tokenOut = pair->token1;
            }else{
                tokenOut = pair->token0;
            }
        }else if (counter == 1){
            //PATH: Ra Rb -> Rb' Rc

            Ra = path[0]->reserve_token0;
            Rb = path[0]->reserve_token1;
            if(tokenIN == path[0]->token1){
                std::swap(Ra,Rb);
            }
            Rb1 = pair->reserve_token0;
            Rc = pair->reserve_token1;
            if(tokenOut == pair->token1){
                std::swap(Rb1, Rc);
                tokenOut = pair->token0;
            }else{
                tokenOut = pair->token1;
            }

            Ea = Ra*Rb1/(Rb1+(fee*Rb));
            Eb = (fee*Rb*Rc)/(Rb1+fee*Rb);
        }else{
            Ra = Ea;
            Rb = Eb;
            Rb1 = pair->reserve_token0;
            Rc = pair->reserve_token1;

            //Comprovamso si el token saliente del anterior swap si es nuestro token1 o 0 para poner los datos en ordern.
            if(tokenOut == pair->token1){
                std::swap(Rb1, Rc);
                tokenOut = pair->token0;
            }else{
                tokenOut = pair->token1;
            }

            Ea = Ra*Rb1/(Rb1+(fee*Rb));
            mpz_class operador(fee*Rb*Rc);
            mpz_class denominador(Rb1+(fee*Rb));
            Eb = operador/denominador;

        }
        counter++;
    }


    return {Ea, Eb};
}


mpf_class PairData::testPath(std::string tokenIN, std::vector<Pair *> path, double fee){


    int counter = 0;
    fee = 1-fee;
    mpz_class ammount_final(1000000);
    mpz_class ammount_final_og = ammount_final;
    std::string tokenI = tokenIN;

    mpz_class reserve_token0;
    mpz_class reserve_token1;

    for(Pair* pair : path) {
        if (pair->token0 == tokenIN) {
            tokenI = pair->token1;
            reserve_token0 = pair->token0;
            reserve_token1 = pair->token1;
        } else {
            tokenI = pair->token0;
            reserve_token0 = pair->token1;
            reserve_token1 = pair->token0;
        }
        if (counter == 0) {
            ammount_final = reserve_token0;
            ammount_final_og = ammount_final;
        }


        mpf_class price(reserve_token1 / (reserve_token0 + ammount_final*fee));
        ammount_final *= price * fee;
        //ammount_final -= ammount_final * fee;

        counter++;
    }


    return mpf_class(ammount_final-ammount_final_og);
}

std::vector<mpf_class> PairData::getEaEbV2(std::string tokenIN, std::vector<Pair *> path, double fee) {
    mpz_class Ea(0);
    mpz_class Eb(0);

    mpz_class Ra(0);
    mpz_class Rb(0);
    mpz_class Rb1(0);
    mpz_class Rc(0);

    int idx = 0;
    std::string& tokenOut = tokenIN;


    for(Pair* pair : path) {
        if (idx == 0) {
            if (tokenIN == pair->token0) {
                tokenOut = pair->token1;
            } else {
                tokenOut = pair->token0;
            }
        } else if (idx == 1) {
            Ra = path[0]->reserve_token0;
            Rb = path[0]->reserve_token1;
            if (tokenIN == path[0]->token1) {
                std::swap(Ra, Rb);
            }
            Rb1 = pair->reserve_token0;
            Rc = pair->reserve_token1;
            if (tokenOut == pair->token1) {
                std::swap(Rb1, Rc);
                tokenOut = pair->token0;
            } else {
                tokenOut = pair->token1;
            }
            /**
                mpf_class demoNumber("250.28939");
                mpf_class result = PairData::toInt(demoNumber);
             **/

            //Ea = Ra * Rb1 / (Rb1 + (fee * Rb));
            Ea = toInt(d1000*Ra*Rb1/(d1000*Rb1+d997*Rb));

            //Eb = (fee * Rb * Rc) / (Rb1 + fee * Rb);
            Eb = toInt(d997*Rb*Rc/(d1000*Rb1+d997*Rb));
        } else if (idx > 1) {
            Ra = Ea;
            Rb = Eb;
            Rb1 = pair->reserve_token0;
            Rc = pair->reserve_token1;

            // Comprobamos si el token saliente del anterior swap si es nuestro token1 o 0 para poner los datos en ordern.
            if (tokenOut == pair->token1) {
                std::swap(Rb1, Rc);
                tokenOut = pair->token0;
            } else {
                tokenOut = pair->token1;
            }

            //Ea = Ra * Rb1 / (Rb1 + (fee * Rb));
            Ea = toInt(d1000*Ra*Rb1/(d1000*Rb1+d997*Rb));

            //Eb = (fee * Rb * Rc) / (Rb1 + fee * Rb);
            Eb = toInt(d997*Rb*Rc/(d1000*Rb1+d997*Rb));

        }

        idx +=1;
    }

    return {Ea, Eb};
}

mpf_class PairData::toInt(mpf_class numWithDec) {
    mpf_class flooredNumber = mpf_class(0);
    mpf_floor(flooredNumber.get_mpf_t(), numWithDec.get_mpf_t());

    return flooredNumber;
}

mpz_class PairData::getAmountOut(mpf_class amountIn, mpf_class reserveIn, mpf_class reserveOut) {

    if (amountIn <= 0 || reserveOut <= 0)
        return {0};

    return mpz_class(toInt(d997*amountIn*reserveOut/(d1000*reserveIn+d997*amountIn))); // toInt to assure conversion to MPZ
}

mpz_class PairData::getAmountOut(mpf_class amountIn, mpz_class reserveIn, mpz_class reserveOut) {

    if (amountIn <= 0 || reserveOut <= 0)
        return {0};

    return mpz_class(toInt(d997*amountIn*reserveOut/(d1000*reserveIn+d997*amountIn))); // toInt to assure conversion to MPZ
}

mpf_class PairData::getOptimalAmount(mpf_class& Ea, mpf_class& Eb) {
    if (Ea > Eb)
        return {0};

    mpf_class result_sqr = mpf_class(0);
    mpf_class sqr_todo(Ea*Eb*d997*d1000);

    mpf_sqrt(result_sqr.get_mpf_t(), sqr_todo.get_mpf_t());

    return toInt((result_sqr - Ea*d1000)/d997);
}

mpf_class PairData::getOptimalAmount(mpz_class& Ea, mpz_class& Eb) {
    if (Ea > Eb)
        return {0};

    mpf_class result_sqr = mpf_class(0);
    mpf_class sqr_todo(Ea*Eb*d997*d1000);

    mpf_sqrt(result_sqr.get_mpf_t(), sqr_todo.get_mpf_t());

    return toInt((result_sqr - Ea*d1000)/d997);
}

