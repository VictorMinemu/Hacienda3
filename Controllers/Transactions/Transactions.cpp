//
// Created by Victor Ruiz Suñe on 02/06/2022.
//

#include "Transactions.h"




SafeQueue<Transaction> Transactions::pending_transactions;
time_point last_tx_time = system_clock::now();

std::string WebhookUrl = "https://discord.com/api/webhooks/986962193163636746/rleGqeZ4XRwYkRwMgJxx6DNsAl4-2nNpvjYo4imljqE9gxu_libOJbScOOuB8z7V95-u";

std::string true_abi = "0000000000000000000000000000000000000000000000000000000000000001";
std::string false_abi = "0000000000000000000000000000000000000000000000000000000000000000";
//TRANS DATA:
//{"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0xb66bf587c9f5fa593756a606ce2fd063","result":{"blockHash":null,"blockNumber":null,"from":"0xbd42e4aca6c3f08ac8860c8884c35d6d3cc8344d","gas":"0x103b4","gasPrice":null,"maxFeePerGas":"0x6fc23ae4e","maxPriorityFeePerGas":"0x6fc23ac00","hash":"0xcf9bc0e5312af1907e2e52e6b1d8ba50018eaf33f2ae9082053fb57cbff176ed","input":"0xc21aa00e000000000000000000000000d50d167dd35d256e19e2fb76d6b9bf9f4c571a3e00000000000000000000000000000000000000000000000000000000000cebb3","nonce":"0x6ed","to":"0x226004a7c4cce2f8649efb936b32782a6b9665af","transactionIndex":null,"value":"0x0","type":"0x2","accessList":[],"chainId":"0x89","v":"0x0","r":"0x78ac4ec8a7d54e92d9081d0bdb34bdda83506624d9e1ce3a23cc345b65d54bf0","s":"0x345beca34a294ca8c40e0ed0e4cfb32fcd2ed0ef286c4e18c796f50ecc278081"}}}


const double token_ammout_debug = Config::server.token_ammout_debug;

bool Transactions::gasMessageDone = false;

void Transactions::handleWS_PendingTransactions(Value& data){


    try {
        Value &result = data["params"]["result"];
        Transaction tx;

        tx.hash = result["hash"].GetString();
        tx.from = result["from"].GetString();
        Value &to = result["to"];
        if (to.GetType() != 5) return;


        tx.to = to.GetString();

        tx.value = result["value"].GetString();
        tx.input = result["input"].GetString();
        tx.type = result["type"].GetString();
        tx.gas = result["gas"].GetString();

        Value &gasPrice = result["gasPrice"];
        if (gasPrice.GetType() != 5) { //5: string
            tx.maxFeePerGas = result["maxFeePerGas"].GetString();
            tx.maxPriorityFeePerGas = result["maxPriorityFeePerGas"].GetString();
        } else {
            tx.gasPrice = result["gasPrice"].GetString();
        }

        Transactions::pending_transactions.push(tx);

    }
    catch (exception& ex) {
        std::cout << std::endl << "Excepción producida   =>   " << ex.what() << std::endl;
    }
}




void Transactions::process_PendingTransactions_old(){
    Transaction tx;
    float tx_fee = 0.003;

    if(!Transactions::pending_transactions.next(tx)) return;

    // Check last_tx_time availability
    if (    (std::chrono::duration_cast<std::chrono::seconds>(last_tx_time.time_since_epoch()).count() + 15)
            >
            (std::chrono::duration_cast<std::chrono::seconds>(system_clock::now().time_since_epoch()).count()))
        return;


    if(tx.from == "0x673c3a65fb93ebb12180160c0192d4a45426b16c"){
        std::cout << "From propio detectado: " << tx.from  << " | Hash: " << tx.hash << std::endl;
        return;
    }

    //if(tx.from == "0xd95a366a2c887033ba71743c6342e2df470e9db9") return; //Blacklist temp


    if(Config::addrBlacklist.contains(tx.from)) return;



    //auto start = std::chrono::high_resolution_clock::now();
    //Start processig the transaction.

    //! /!\ Time is critical.
    tx.input = StringConverter::remove0x(tx.input);
    std::string method_signature = tx.input.substr(0,8);

    if(method_signature != "8803dbee" && method_signature != "38ed1739") return;


    tx.input = tx.input.substr(8,(tx.input.length()-8));//Remove the function signature.
    std::vector<std::string> splited_data = StringConverter::split(tx.input, 64);


    mpz_class ammout_tInitial(PolyHex::ToDecimal(splited_data[0]));
    mpz_class ammout_tFinal(PolyHex::ToDecimal(splited_data[1]));

    if(method_signature == "8803dbee"){
        std::swap(ammout_tInitial, ammout_tFinal);//Change ammount0 for ammount1 and vice versa.
    }

    std::string tokenInicial = "0x"+splited_data[6].substr(24, 40);


    std::string token0 = "0x"+splited_data[splited_data.size()-2].substr(24, 40);
    std::string token1 = "0x"+splited_data[splited_data.size()-1].substr(24, 40);


    if(tokenInicial == token1) return; //Avoid transactions that are backruning.

    Pair* pair = PairData::getPair[token0][token1][tx.to];


    if(pair == nullptr){
        //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
        return;
    }


    Pair& pair_data = *pair;

    if(Config::addrBlacklist.contains(pair_data.pair_addr)) {
        std::cout << "(Debug) Scam token attempt: " << pair->pair_addr << std::endl;
        return;
    }

    mpz_class reservesT1 = pair_data.reserve_token1;

    if(pair_data.token1 != token1){
        reservesT1 = pair_data.reserve_token0;
    }
    if(reservesT1 <= 0) return;
    mpf_class suma_reservas(ammout_tFinal+reservesT1);
    mpf_class PI( suma_reservas/reservesT1 );

    PI = PI -1;



    std::vector<Path> buy_paths =  pair_data.paths[token0][0];

    std::vector<Path> sell_paths =  pair_data.paths[token0][1];

    if(buy_paths.size() > 0 && sell_paths.size() > 0){
       // std::sort(buy_paths.begin(), buy_paths.end(), comparePaths );
       // std::sort(sell_paths.begin(), sell_paths.end(), comparePaths );


        std::string t0;
        std::string t1;
        mpz_class reserves_t1;


        std::string swap_path = buy_paths[0].swap_path_str+sell_paths[0].swap_path_str;
        if(swap_path.substr(0, 64) != swap_path.substr(swap_path.length()-64, 64)){
            swap_path = swap_path+swap_path.substr(0, 64);
        }


        //Calc gas params.

        std::string gasParams;
        Transaction tx_copy = tx;
        std::string buygasParams;
        std::string temp;

        bool isType0x2 = tx.type == "0x2";

        if ( !isType0x2 ){
            gasParams += "        \"gasPrice\": \"" + tx.gasPrice + "\",\n";

            if (Gas::CheckGas(tx.gasPrice, tx)) return;//Check if the transactions gas is superior to the actual promedium gas price.
        }

        if(isType0x2){
            if ( !(tx.maxPriorityFeePerGas != "" && tx.maxPriorityFeePerGas.empty()) ){
                gasParams += "        \"maxPriorityFeePerGas\": \"" + tx.maxPriorityFeePerGas + "\",\n";
            }

            if ( !(tx.maxFeePerGas != "" && tx.maxFeePerGas.empty()) ){
                gasParams += "        \"maxFeePerGas\": \"" + tx.maxFeePerGas + "\",\n";
            }

            if (Gas::CheckGas(tx.maxFeePerGas, tx)) return;//Check if the transactions gas is superior to the actual promedium gas price.
        }


        if ( !(tx.gas != "" && tx.gas.empty()) ){
            gasParams += "        \"gas\": \"" + tx.gas + "\",\n";
        }

        //END CALC GAS PARAMS

        std::string deadline = to_string(std::time(nullptr) + 30); //current timestamp + 30 seconds
        std::string deadlineHex = PolyHex::ToHex(deadline);

        std::string deadLineWithZerosHex = std::string(64 - deadlineHex.length(), '0') + deadlineHex;

        int hoops = swap_path.length()/64;
        if(PI < (hoops*0.0031)){
            std::cout << "Not enough PI: " << PI << " pair addr: " << pair_data.pair_addr << " token0 " << token0 << " token1: " << token1 << std::endl;
            return;
        }

        std::string hopsHex = to_string(hoops);
        hopsHex = PolyHex::ToHex(hopsHex);
        hopsHex = std::string(64 - hopsHex.length(), '0') + hopsHex;


        //Calc ammout TEMP
        const mpz_class input_ammout(10);
        mpz_class pow_decimals;

        int decimals_ti = Wallet::base_tokens["0x"+swap_path.substr(0, 64).substr(24, 40)].get_si();
        mpz_ui_pow_ui(pow_decimals.get_mpz_t(), 10, decimals_ti);//Decimals of the inital token.
        const mpz_class tokenInicial_ammout(input_ammout*pow_decimals);


        std::string hexAmmount0 = tokenInicial_ammout.get_str();
        hexAmmount0 = PolyHex::ToHex(hexAmmount0);
        hexAmmount0 = std::string(64-hexAmmount0.length(), '0') + hexAmmount0;

        std::string router = pair_data.exchange_router;
        router = StringConverter::remove0x(router);

        //38ed1739000000000000000000000000000000000000000000000000000000003b9aca00000000000000000000000000000000000000000000000000000000003b9aca0000000000000000000000000000000000000000000000000000000000000000a0000000000000000000000000673c3a65fb93ebb12180160c0192d4a45426b16c 0000000000000000000000000000000000000000000000000000000000000003 000000000000000000000000673c3a65fb93ebb12180160c0192d4a45426b16c000000000000000000000000673c3a65fb93ebb12180160c0192d4a45426b16c000000000000000000000000673c3a65fb93ebb12180160c0192d4a45426b16c
        //const std::string request_back = "0x38ed1739"+hexAmmount0+hexAmmount0 +"00000000000000000000000000000000000000000000000000000000000000a0000000000000000000000000673c3a65fb93ebb12180160c0192d4a45426b16c"+deadLineWithZerosHex+hopsHex+swap_path;
        const std::string request_back = "0xd565798e"+hexAmmount0 + Config::server.server_id + "000000000000000000000000"+ router +"0000000000000000000000000000000000000000000000000000000000000080"+hopsHex+swap_path;

        std::string ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
                              "\t\"params\":[\n"
                              "        {\n"
                              "        \"from\": \""+Config::server.backrun_addr+"\",\n"
                              "        \"to\": \""+ Config::server.h3_addr + "\",\n"
                              +gasParams+
                              "        \"type\": \""+ tx.type + "\",\n"

                                                                "\"data\": \""+request_back+"\"\n"
                                                                                            "        } \n"
                                                                                            // "    \"latest\"\n"
                                                                                            "    ]";
        wsHandler::sendMessage(ws_data);

        std::cout << "Vic tx: " << tx.hash << std::endl << std::endl;
    }

    //END.

    last_tx_time = system_clock::now();
    SendDiscordMessage(tx, PI, pair_data.pair_addr, 0);

}



//BACKRUN ATTACK:

void Transactions::process_PendingTransactions(){
    Transaction tx;


    float tx_fee = 0.003;

    if(!Transactions::pending_transactions.next(tx)) return;
    if (    (std::chrono::duration_cast<std::chrono::seconds>(last_tx_time.time_since_epoch()).count() + 60)
            >
            (std::chrono::duration_cast<std::chrono::seconds>(system_clock::now().time_since_epoch()).count()))
        return;

    if(tx.from == "0x673c3a65fb93ebb12180160c0192d4a45426b16c"){
        std::cout << "From propio detectado: " << tx.from  << " | Hash: " << tx.hash << std::endl;
        return;
    }

    //TEMP Black:
    if (tx.from == "0x1cc069645fd8253b36bc81f972ce96d34dba3d68" || tx.from == "0xc4ee660257edbbf764de2c009fb8eb1b10b0662b"){
        return;
    }

    if (Wallet::walletMap[Config::server.backrun_addr].busy) // exit when busy (inside the 30s delay)
        return;

    //if(tx.from == "0xd95a366a2c887033ba71743c6342e2df470e9db9") return; //Blacklist temp

    /* Deshabilitado (mirar arriba)
    // Check last_tx_time availability
    if (    (std::chrono::duration_cast<std::chrono::seconds>(last_tx_time.time_since_epoch()).count() + 30)
            >
            (std::chrono::duration_cast<std::chrono::seconds>(system_clock::now().time_since_epoch()).count()))
        return;
        */

    if(Config::addrBlacklist.contains(tx.from)) return;



    auto start = std::chrono::high_resolution_clock::now();
    //Start processig the transaction.

    //! /!\ Time is critical.
    tx.input = StringConverter::remove0x(tx.input);
    std::string method_signature = tx.input.substr(0,8);

    if(method_signature != "8803dbee" && method_signature != "38ed1739" && method_signature != "18cbafe5" && method_signature != "fb3bdb41" && method_signature != "7ff36ab5" && method_signature != "18cbafe5" && method_signature != "4a25d94a" ) return;


    tx.input = tx.input.substr(8,(tx.input.length()-8));//Remove the function signature.
    std::vector<std::string> splited_data = StringConverter::split(tx.input, 64);

    std::vector<std::string> victim_path;

    mpz_class ammout_tInitial(PolyHex::ToDecimal(splited_data[0]));
    //mpz_class ammout_tFinal(PolyHex::ToDecimal(splited_data[1]));


    bool procces_reverse = false;
    if(method_signature == "8803dbee" || method_signature == "fb3bdb41"  || method_signature == "7ff36ab5" || method_signature == "4a25d94a"){ //fb3bdb41
       // std::swap(ammout_tInitial, ammout_tFinal);//Change ammount0 for ammount1 and vice versa.
        procces_reverse = true;

        if(method_signature == "8803dbee" || method_signature == "4a25d94a" || method_signature == "18cbafe5" ){
            //En estos métodos la array empieza en la pos 6
            std::vector<std::string> victim_path_t(splited_data.begin() +6, splited_data.end());
            victim_path = victim_path_t;

        }else{
            //En estos métodos la array empieza en la pos 5
            std::vector<std::string> victim_path_t(splited_data.begin() +5, splited_data.end());
            victim_path = victim_path_t;
        }
        std::reverse(victim_path.begin(),victim_path.end());
        //return; //TODO: This method uses amount int max so we need to calc price impact by the ammout token that is exact.
    }else{
        std::vector<std::string> victim_path_t(splited_data.begin() +6, splited_data.end());
        victim_path = victim_path_t;

    }

    auto splitted_size = victim_path.size();
    std::string tokenInicial = "0x"+victim_path[0];

    //token1 es el último token del swap y token0 es el penultimo. "es ul último swap que se hará".

    std::string token0 = "0x"+victim_path[splitted_size - 2].substr(24, 40);
    std::string token1 = "0x"+victim_path[splitted_size - 1].substr(24, 40);


    if(tokenInicial == token1) return; //Avoid transactions that are backruning.

    Pair* pair = PairData::getPair[token0][token1][tx.to];


    if(pair == nullptr){
        //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
        return;
    }




    Pair& pair_data_t = *pair;

    if(Config::addrBlacklist.contains(pair_data_t.pair_addr)) {
        std::cout << "(Debug) Scam token attempt: " << pair->pair_addr << std::endl;
        return;
    }

    if ("0x1b02da8cb0d097eb8d57a175b88c7d8b47997506" == pair_data_t.exchange_router)
        return; // Avoid sushiswap.
        /*
    //Update temporally the reservers until the upadter puts the correct ammount to make attacks.
    mpz_class& reserve_token0 = pair_data.reserve_token0;
    mpz_class& reserve_token1 = pair_data.reserve_token1;

    if(token1 != pair_data.token1){
        reserve_token0 = pair_data.reserve_token1;
        reserve_token1 = pair_data.reserve_token0;
    }
*/

/*
    if(method_signature == "8803dbee"){ //swapTokensForExactTokens(uint256 amountOut,uint256 amountInMax,address[] path,address to,uint256 deadline )
        //reserve_token0 += ammount_token0_victim; //This is not exact because here we know the maximum input ammout but not the correct one so we must calculate the aprox ammount that is going to pay.

        mpf_class price(reserve_token0/reserve_token1);
        reserve_token0 += ammout_tFinal*price;
        reserve_token1 -= ammout_tFinal; //This is exact because we know that the method is exact ammout out.
    }
    */

    //Here we calculate the ammount of token0 of the last swap in case this is a multi hoop.
    //bool multi_hoop = false;
    mpf_class price_tf_ti(1);
    mpz_class ammount_token0_victim;
    bool madeTx = false;
    std::string pair_addr;
        //multi_hoop = true;
        //Calc the ammount of the token0 of the last swap of a multi-hoop swap.
        mpz_class starting_ammout(ammout_tInitial);

            //First update the reserves of the tokens then we can calculate the paths.
        for(int i = 1; i < (victim_path.size()); i++){
            std::string token0 = "0x"+victim_path[i-1].substr(24, 40);
            std::string token1 = "0x"+victim_path[i].substr(24, 40);


            Pair* pair = PairData::getPair[token0][token1][tx.to];

            if(pair == nullptr){
                //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
                return;
            }

            Pair& pair_data = *pair;


            mpz_class* reserves_t0_ptr = &pair_data.reserve_token0;
            mpz_class* reserves_t1_ptr = &pair_data.reserve_token1;

            if(token1 != pair_data.token1){

                //std::swap(reserves_t0, reserves_t1);
                reserves_t0_ptr = &pair_data.reserve_token1;
                reserves_t1_ptr = &pair_data.reserve_token0;
            }

            mpz_class& reserves_t0 = *reserves_t0_ptr;
            mpz_class& reserves_t1 = *reserves_t1_ptr;


            // mpf_class price_t(reserves_t1/reserves_t0);

            //First calculate the output ammount.
            mpz_class temp_starting_ammout = PairData::getAmountOut(starting_ammout, reserves_t0, reserves_t1 );

            if(!procces_reverse){
                //Normal tx
                //Add the input ammount to the reserves.
                reserves_t0 += starting_ammout;
                //NExt starting ammount will be the current output.
                starting_ammout = temp_starting_ammout;
                //Substract the output ammount from the reserves.
                reserves_t1 -= starting_ammout;

            }else{
                //We have inverted the path so we have to compensate so if for example if it was a buy and we invert the path without doing this then now it will be a sell.
                //Add the input ammount to the reserves.
                reserves_t0 -= starting_ammout;
                //NExt starting ammount will be the current output.
                starting_ammout = temp_starting_ammout;
                //Substract the output ammount from the reserves.
                reserves_t1 += starting_ammout;
            }


        }

        //Now that we have the reserves updated, do the check and attack.
        for(int i = 1; i < (victim_path.size()); i++){ //Walk throw all the swaps and find arbitrage oportunities.
            Pair* pair = PairData::getPair[token0][token1][tx.to];

            if(pair == nullptr){
                //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
                return;
            }

            Pair& pair_data = *pair;

            //!----------------------------------------------------------------
            //Start the backrunning check

            std::vector<Path> buy_paths;
            std::vector<Path> sell_paths;

            if(!procces_reverse){
                //Normal Tx
                buy_paths = pair_data.paths[token0][0];
                sell_paths = pair_data.paths[token0][1];

            }else{
                //The path is inverted to calc the exact ammout because these methoids only provid an exact ammount out so we start by the end.
                //We have inverted the path so we have to compensate so if for example if it was a buy and we invert the path without doing this then we will get the path to do the sell not the buy.
                buy_paths = pair_data.paths[token1][0];
                sell_paths = pair_data.paths[token1][1];
            }

            //Sort the path so we attack the shortest path.


            mpf_class profitInTokenInicial(0);

            //This is done to do the best attack.
            mpf_class BestprofitInTokenInicial(0);
            mpz_class BestOptimalResult(0);
            std::vector<std::string> Best_full_path;
            madeTx = false;

            for(int i_b = 0; i_b < buy_paths.size(); i_b++){
                Path& buy_path = buy_paths[i_b];
                //if(madeTx) break;
                //for(Path& buy_path : buy_paths){

                //for(Path sell_path : sell_paths){
                for(int i_s = 0; i_s < sell_paths.size(); i_s++){

                    //if(madeTx) break;
                    Path sell_path = sell_paths[i_s];

                    if(buy_path.swap_path[0] != sell_path.swap_path.back()){
                        sell_path.swap_path.push_back(buy_path.swap_path[0]);//Add the initial token so we finish the swap with the same token that we started.
                    }

                    std::vector<std::string> full_path = buy_path.swap_path;
                    //Concatenate the buy path and the sell path to get the final path.
                    //full_path.insert(full_path.end(), buy_path.swap_path.begin(), buy_path.swap_path.end());
                    full_path.insert(full_path.end(), sell_path.swap_path.begin(), sell_path.swap_path.end());

                    //Make an array of the desired paths.
                    std::vector<Pair*> pairs_path;
                    bool error_path = false;

                    for(int i = 0; i < (full_path.size()-1); i++){//We subtract 1 from full path size because we want to get the pair of actual token + the next one.
                        Pair* path_pair = PairData::getPair[full_path[i]][full_path[i+1]][tx.to];
                        if(path_pair == nullptr){
                            error_path = true;
                            break;
                        }
                        pairs_path.push_back(path_pair);

                    }

                    if(error_path) continue;//Error in the path skip this combination.


                    /*
                    mpf_class ammount_Out_vic = PairData::testPath(full_path[0], pairs_path, tx_fee);
                    std::cout << "Ammount out vic: " << ammount_Out_vic << std::endl;

                    if (ammount_Out_vic > 0){
                        std::cout << "Profit " << std::endl;
                    }
                     */

                    std::vector<mpz_class> result = PairData::getEaEb(full_path[0], pairs_path, tx_fee);

                    mpz_class& Ea = result[0];
                    mpz_class& Eb = result[1];

                    if(!(Ea <= 0) && !(Eb <= 0) && Ea < Eb){

                        /**
                        mpf_class PI(Eb/Ea);
                        PI -= 1;
                        std::cout << "PI: " << PI << " %" << std::endl;

                        //if(PI > 0.30)
                            //continue;

                        if (PI < tx_fee)
                            continue; //Not enough PI
                            **/


                        mpz_class optimalResult = mpz_class(PairData::getOptimalAmount(Ea, Eb));

                        optimalResult = optimalResult - (optimalResult * tx_fee);

                        if (optimalResult <= 0)
                            continue;

                        mpz_class amountOutResult = PairData::getAmountOut(optimalResult, Ea, Eb);

                        if(amountOutResult <= 0) continue;

                        if (!(amountOutResult > optimalResult)) {
                            std::cout << std::endl << "Amount out result was lower than optimal result: " << std::endl
                            << "AORes:  " << amountOutResult << std::endl << "ORes:  " << optimalResult << std::endl;
                            continue;
                        }

                        Wallet::walletMap[Config::server.backrun_addr].busy = true;

                        //profit temp
                        mpz_class profit = mpz_class(amountOutResult - optimalResult);


                        // Profit %
                        mpf_class minProfit(0.005);

                        mpz_class pow_decimals;
                        int decimals_tI = Wallet::base_tokens[full_path[0]].get_si();
                        mpz_ui_pow_ui(pow_decimals.get_mpz_t(), 10, decimals_tI);

                        profitInTokenInicial = (mpf_class(profit) / pow_decimals);

                        //if(profitInTokenInicial < minProfit) continue;
                        /*
                        std::cout << std::endl << "Profit: " << profitInTokenInicial << " " << std::endl;
                        std::cout << "Profit: " << mpf_class((Eb-Ea)/pow_decimals)<< " Ea" << Ea << " Eb: "<< Eb << std::endl;

                        if (Gas::CheckGas(tx.gasPrice, tx)) continue;//Check if the transactions gas is superior to the actual promedium gas price.
                        std::cout << "PAir: " << pair_data.pair_addr << std::endl;
                        std::cout << "reserves T0: " << pair_data.reserve_token0 << " reserves t1: " << pair_data.reserve_token1 << std::endl;

                        mpf_class execution_price = mpf_class(optimalResult) / mpf_class(amountOutResult);
                        mpf_class price_impact(1 - ((Ea/Eb) / execution_price));
                        std::cout << "execution_price: " << std::endl << execution_price << std::endl
                        << "price_impact: " << price_impact
                        << std::endl << std::endl;

                        */

                        madeTx = true;

                        if(BestOptimalResult < optimalResult){
                            BestOptimalResult = optimalResult;
                            Best_full_path = full_path;
                            BestprofitInTokenInicial = profitInTokenInicial;
                            pair_addr = pair_data.pair_addr;
                        }



/*
 * if(!sendTX_back(tx, full_path, pair_data, optimalResult, profitInTokenInicial)) // It is guaranteed that it doesn't have any decimal.
                            continue;
                        pair_addr = pair_data.pair_addr;

                        int& total_extra_sells = Config::server.extra_sells;

                        for(int i = 0; i < total_extra_sells; i++) {

                            std::this_thread::sleep_until(
                                    system_clock::now() + microseconds(Config::server.delay_extra_sells));

                            sendTX_back(tx, full_path, pair_data, optimalResult, profitInTokenInicial);

                        }

                        Transactions::gasMessageDone = false;

                        break;
                        */
                    }
                    /*else{

                        mpz_class pow_decimals;
                        int decimals_tI = Wallet::base_tokens[full_path[0]].get_si();
                        mpz_ui_pow_ui(pow_decimals.get_mpz_t(), 10, decimals_tI);

                        std::cout << "No Pr0fit: " << mpf_class((Eb-Ea)/pow_decimals)<< " Ea" << Ea << " Eb: "<< Eb << std::endl;
                    }
                     */

                }


            }

            if (madeTx) {

               if(!sendTX_back(tx, Best_full_path, pair_data, BestOptimalResult, BestprofitInTokenInicial) ){
                   Wallet::walletMap[Config::server.backrun_addr].busy = false;
                   continue; // Send best tx
               }

                last_tx_time = system_clock::now();
                madeTx = false;

                auto stop = std::chrono::high_resolution_clock::now();
                auto duration = duration_cast<std::chrono::microseconds>(stop - start);
                int count = duration.count();

                //mpf_class profit(Eb/(Ea*1.0f));
                //std::cout << "Profits!!!!!!! " << (profit-1)*100 <<"%"<< std::endl;
                //std::cout << "Ammount: " << optimal_ammount << std::endl;
                std::cout << "Vic tx: " << tx.hash << std::endl << std::endl;
                std::cout << "Time: " << count << "mms" << std::endl<<std::endl;

                // SendDiscordMessage(tx, mpf_class((profit-1)*100), pair_data.pair_addr);
                SendDiscordMessage(tx, profitInTokenInicial, pair_addr, count);

                Wallet::walletMap[Config::server.backrun_addr].busy = false;
                // std::this_thread::sleep_until(system_clock::now() + seconds(30)); // Wait 30 seconds
            }

            Wallet::walletMap[Config::server.backrun_addr].busy = false;


            PairData::addPairToUpdateQueue(pair_addr);

            //END Backrun attack section.


            /*
            starting_ammout = starting_ammout * price_t;
            starting_ammout = starting_ammout - (starting_ammout * tx_fee);

            price_tf_ti = price_tf_ti * price_t;
             */


           //
        }

        /*
         * Once we have checked the reserves for a possible attack we update all the reserves. "not in this thread, this is done in another one so we can keep up with the incomming Tx"
         *
         */
        for(int i = 1; i < (victim_path.size()); i++) { //Walk throw all the swaps and find arbitrage oportunities.
            Pair *pair = PairData::getPair[token0][token1][tx.to];

            if (pair == nullptr) {
                //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
                return;
            }

            Pair &pair_data = *pair;

            PairData::addPairToUpdateQueue(pair_data.pair_addr);

        }

        ammount_token0_victim = starting_ammout;








    //Check for possible arbitrage opportunities.
    //auto Pairs = PairData::getPair[token1];



}

bool Transactions::sendTX_back(Transaction& tx, std::vector<std::string>& full_path, Pair& pair_data, mpz_class& optimal_input, mpf_class& profitInTokenInicial){
    std::string processed_path;
    for(std::string& token : full_path){
        processed_path += StringConverter::prepareAddres(token);
    }

    // Check last_tx_time availability
    /*
    if (    (std::chrono::duration_cast<std::chrono::seconds>(last_tx_time.time_since_epoch()).count() + 60)
            >
            (std::chrono::duration_cast<std::chrono::seconds>(system_clock::now().time_since_epoch()).count()))
        return false;

     */
    //Check the gas and prepare it.


    std::string gasParams;
    Transaction tx_copy = tx;
    std::string buygasParams;
    std::string temp;

    bool isType0x2 = tx.type == "0x2";
    std::string& gasToCheck = (!isType0x2 ? tx.gasPrice : tx.maxFeePerGas);


    if ( !isType0x2 ){
        gasParams += "        \"gasPrice\": \"" + tx.gasPrice + "\",\n";
    }

    if(isType0x2){
        if ( !(tx.maxPriorityFeePerGas.empty()) ){
            gasParams += "        \"maxPriorityFeePerGas\": \"" + tx.maxPriorityFeePerGas + "\",\n";
        }

        if ( !(tx.maxFeePerGas.empty()) ){
            gasParams += "        \"maxFeePerGas\": \"" + tx.maxFeePerGas + "\",\n";
        }

    }

    if (Gas::CheckGas(gasToCheck, tx)) return false;//Check if the transactions gas is superior to the actual promedium gas price.


    if ( true ){ // !(tx.gas != "" && tx.gas.empty())
        gasParams += "        \"gas\": \"""0x7a120""\",\n"; // 500K
        //gasParams += "        \"gas\": \"" + tx.gas + "\",\n";
    }




    //Calc ammout TEMP
    mpf_class input_ammout(Config::server.token_ammout_debug);
    mpf_class base_ammout(1);
    mpz_class pow_decimals;
    int decimals_tI = Wallet::base_tokens[full_path[0]].get_si();

    mpz_ui_pow_ui(pow_decimals.get_mpz_t(), 10, decimals_tI);//Decimals of the inital token.
    input_ammout = input_ammout*pow_decimals;
    base_ammout = base_ammout * pow_decimals;

    mpz_class tokenInicial_ammout(input_ammout);
    /*
    if(optimal_input < base_ammout){
        //tokenInicial_ammout = optimal_input;
        //TEMP avoid transactions with too low entry ammount.
        return false;
    }
     */

   if (optimal_input < tokenInicial_ammout) {
        tokenInicial_ammout = optimal_input;
    }

    // Check profit based on the Gas
    GasResult gasProfitResult = Gas::CheckGasProfitability(gasToCheck, full_path[0], profitInTokenInicial, true);

    if (!gasProfitResult.profitable) {

        if(!Transactions::gasMessageDone){
            std::cout << std::endl << "TX Not profitable with gasPrice: " << gasToCheck << std::endl << std::endl <<
                      "USD Cost: " << (gasProfitResult.UsdCostPromedium * 1.20) << std::endl <<
                      "Amount in USD: " << gasProfitResult.amountInUsd << std::endl << std::endl;
        }

        Transactions::gasMessageDone = true;


        return false;
    }



    std::string hexAmmount0 = tokenInicial_ammout.get_str();
    hexAmmount0 = PolyHex::ToHex(hexAmmount0);
    hexAmmount0 = std::string(64-hexAmmount0.length(), '0') + hexAmmount0;

    std::string router = pair_data.exchange_router;
    router = StringConverter::remove0x(router);
    router = "000000000000000000000000" + router;


    std::string hopsHex = to_string(processed_path.length()/64);
    hopsHex = PolyHex::ToHex(hopsHex);
    hopsHex = std::string(64 - hopsHex.length(), '0') + hopsHex;

    const std::string request_back = "0xd565798e"+hexAmmount0 + Config::server.server_id + router  +"0000000000000000000000000000000000000000000000000000000000000080"+hopsHex+processed_path;

    std::string& buyerAddress = Config::server.backrun_addr;

    std::string ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
                          "\t\"params\":[\n"
                          "        {\n"
                          "        \"from\": \""+buyerAddress+"\",\n"
                          "        \"to\": \""+ Config::server.h3_addr + "\",\n"
                          +gasParams+
                          "        \"type\": \""+ tx.type + "\",\n"
                          "        \"nonce\": \"""0x"+ Wallet::walletMap[buyerAddress].next_nonce_hex + "\",\n"

                                                            "\"data\": \""+request_back+"\"\n"
                                                                                        "        } \n"
                                                                                        // "    \"latest\"\n"
                                                                                        "    ]";
    wsHandler::sendMessage(ws_data);
    last_tx_time = system_clock::now();

    Wallet::walletMap[buyerAddress].UpdateNonces();

    //Wallet::CallUpdateNonces();

    return true;
}



void Transactions::process_PendingTransactions_NEW(){
    Transaction tx;
    float tx_fee = 0.003;

    if(!Transactions::pending_transactions.next(tx)) return;

    if(tx.from == "0x673c3a65fb93ebb12180160c0192d4a45426b16c"){
        std::cout << "From propio detectado: " << tx.from  << " | Hash: " << tx.hash << std::endl;
        return;
    }

    if(tx.from == "0xd95a366a2c887033ba71743c6342e2df470e9db9") return; //Blacklist temp

    // Check last_tx_time availability
    if (    (std::chrono::duration_cast<std::chrono::seconds>(last_tx_time.time_since_epoch()).count() + 40)
            >
            (std::chrono::duration_cast<std::chrono::seconds>(system_clock::now().time_since_epoch()).count()))
        return;


    if(Config::addrBlacklist.contains(tx.from)) return;



    //auto start = std::chrono::high_resolution_clock::now();
    //Start processig the transaction.

    //! /!\ Time is critical.
    tx.input = StringConverter::remove0x(tx.input);
    std::string method_signature = tx.input.substr(0,8);

    if(method_signature != "8803dbee" && method_signature != "38ed1739") return;




    tx.input = tx.input.substr(8,(tx.input.length()-8));//Remove the function signature.
    std::vector<std::string> splited_data = StringConverter::split(tx.input, 64);


    //Check if we have the first token.

    mpz_class ammout_tInitial(PolyHex::ToDecimal(splited_data[0]));


    //If the token initial is not oe of ourr wallet then we see if we can directly buy it with one of the tokens we have.
    std::string starting_token = "0x"+splited_data[6].substr(24, 40);
    std::string& og_token_inicial = splited_data[6];


    bool buy_tokenInitial = false;
    int decimals_tI = 0;
    if(!Wallet::base_tokens.contains(starting_token)){

        std::string token;
        mpz_class temp_ammout_tI;
        mpf_class lowest_price(0); //We want the pair that give us the most t1.
        for (const auto &[wallet_token_addr, balance] : Wallet::base_tokens) {

            Pair* pair = PairData::getPair[starting_token][wallet_token_addr][tx.to];

            if(pair == nullptr){
                //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
                continue;
            }

            Pair& pair_data = *pair;

            mpz_class reserves_t0 = pair_data.reserve_token0;
            mpz_class reserves_t1 = pair_data.reserve_token1;

            if(reserves_t0 <= 0 || reserves_t1 <= 0) continue;
            int decimals_t = pair_data.decimals_token0;
            if(pair_data.token0 != starting_token){
                swap(reserves_t0, reserves_t1);
                decimals_t = pair_data.decimals_token1;
            }

            mpf_class price(reserves_t0/reserves_t1);

            if(price < lowest_price){
                lowest_price = price;
                token = wallet_token_addr;
                temp_ammout_tI = ammout_tInitial*price;
                //temp_ammout_tI = temp_ammout_tI - (temp_ammout_tI * tx_fee); //Dissable so the effet on victims slippage is minimum.
                decimals_tI = decimals_t;
            }

        }

       // if(token.empty()) return; //We don't have a token that can directly buy the starting token of the swap.

        ammout_tInitial = temp_ammout_tI;

        auto token0Pos = splited_data.begin() + 6;

        //Add the additional swap to the transaction.

        splited_data.insert(token0Pos, "000000000000000000000000" + StringConverter::remove0x(token));
        buy_tokenInitial = true;

    }


    bool multi_hoop = false;
    mpf_class price_tf_ti(1);
    mpz_class ammount_token0_victim;
    if(splited_data.size() == 8){
        ammount_token0_victim = mpz_class(PolyHex::ToDecimal(splited_data[0]));
    }else{
        multi_hoop = true;
        //Calc the ammount of the token0 of the last swap of a multi-hoop swap.
        mpz_class starting_ammout(PolyHex::ToDecimal(splited_data[0]));
        for(int i = 7; i < (splited_data.size()-1); i++){ //We don't want to calc the last ammount.
            std::string token0 = "0x"+splited_data[i-1].substr(24, 40);
            std::string token1 = "0x"+splited_data[i].substr(24, 40);


            Pair* pair = PairData::getPair[token0][token1][tx.to];

            if(pair == nullptr){
                //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
                return;
            }

            Pair& pair_data = *pair;


            mpf_class reserves_t0 = pair_data.reserve_token0;
            mpf_class reserves_t1 = pair_data.reserve_token1;
            int decimals_t = pair_data.decimals_token0;
            if(token1 != pair_data.token1){
                reserves_t0 = pair_data.reserve_token1;
                reserves_t1 = pair_data.reserve_token0;
                decimals_t = pair_data.decimals_token1;
            }

            mpf_class price_t(reserves_t1/reserves_t0);

            starting_ammout = starting_ammout * price_t;
            starting_ammout = starting_ammout - (starting_ammout * tx_fee);

            price_tf_ti = price_tf_ti * price_t;

            if(decimals_tI == 0){
                decimals_tI = decimals_t;
            }

        }

        ammount_token0_victim = starting_ammout;

    }


    mpz_class ammount_token1_victim(PolyHex::ToDecimal(splited_data[1]));

    //Temporal from this point.
    std::string token0 = "0x"+splited_data[splited_data.size()-2].substr(24, 40);
    std::string token1 = "0x"+splited_data.back().substr(24, 40);

    std::string token1_with0x = token1;

    bool needs_buy_t0 = false;


    //swapTokensForExactTokens has the tokens inverted.
    if(method_signature == "8803dbee"){
        std::swap(ammount_token0_victim, ammount_token1_victim);//Change ammount0 for ammount1 and vice versa.
    }



    Pair* pair = PairData::getPair[token0][token1][tx.to];

    if(pair == nullptr){
        //std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
        return;
    }

    Pair& pair_data = *pair;


    //Calc gas params.

    std::string gasParams;
    Transaction tx_copy = tx;
    std::string buygasParams;
    std::string temp;

    bool isType0x2 = tx.type == "0x2";

    if ( !isType0x2 ){
        gasParams += "        \"gasPrice\": \"" + tx.gasPrice + "\",\n";
        temp = mpz_class(mpz_class(mpz_class(PolyHex::ToDecimal(tx_copy.gasPrice)) * mpf_class(Config::server.gasMultiplier))).get_str();
        buygasParams += "        \"gasPrice\": \"0x" + PolyHex::ToHex(temp)  + "\",\n";

        if (Gas::CheckGas(tx.gasPrice, tx)) return;//Check if the transactions gas is superior to the actual promedium gas price.
    }

    if(isType0x2){
        if ( !(tx.maxPriorityFeePerGas != "" && tx.maxPriorityFeePerGas.empty()) ){
            gasParams += "        \"maxPriorityFeePerGas\": \"" + tx.maxPriorityFeePerGas + "\",\n";
            temp = mpz_class(mpz_class(mpz_class(PolyHex::ToDecimal(tx_copy.maxPriorityFeePerGas))* mpf_class(Config::server.gasMultiplier))).get_str();
            buygasParams += "        \"maxPriorityFeePerGas\": \"0x" + PolyHex::ToHex(temp) + "\",\n";
        }

        if ( !(tx.maxFeePerGas != "" && tx.maxFeePerGas.empty()) ){
            gasParams += "        \"maxFeePerGas\": \"" + tx.maxFeePerGas + "\",\n";
            temp = mpz_class(mpz_class(mpz_class(PolyHex::ToDecimal(tx_copy.maxFeePerGas))* mpf_class(Config::server.gasMultiplier))).get_str();
            buygasParams += "        \"maxFeePerGas\": \"0x" + PolyHex::ToHex(temp) + "\",\n";
        }

        if (Gas::CheckGas(tx.maxFeePerGas, tx)) return;//Check if the transactions gas is superior to the actual promedium gas price.
    }


    if ( !(tx.gas != "" && tx.gas.empty()) ){
        gasParams += "        \"gas\": \"" + tx.gas + "\",\n";
        buygasParams += "        \"gas\": \"0xf4240\",\n";
    }

    //QS:
    if(pair_data.exchange_router != "0xa5e0829caced8ffdd4de3c43696c57f7d7a678ff") return; //TODO: implement other dex on smart contract.
    //Sushi:
    //if(pair_data.exchange_router != "0x1b02da8cb0d097eb8d57a175b88c7d8b47997506") return; //TODO: implement other dex on smart contract.

    //if( !PairServer::Seed.FactoryToContractMap.contains(pair_data.factory_address)) return; // Only DeX than we have.




    Pair ordered_pair_data = pair_data;

    std::string router = pair_data.exchange_router;

    mpf_class reserves_to_use = pair_data.reserve_token1;

    if(token1 != pair_data.token1){
        reserves_to_use = pair_data.reserve_token0;

        swap(ordered_pair_data.decimals_token1, ordered_pair_data.decimals_token0);
        swap(ordered_pair_data.reserve_token0, ordered_pair_data.reserve_token1);

    }


    if(reserves_to_use <= 0) return;

    /*
    if(!multi_hoop){
        price_tf_ti = ordered_pair_data.reserve_token1/ordered_pair_data.reserve_token0;
    }
     */

    mpf_class PI = (ammount_token1_victim+reserves_to_use)/reserves_to_use;

    if( PI > 1.30) return; //If price impact is greater than 30% we don't trust the tx.

    if(PI < 1+( (splited_data.size() - 6) * tx_fee * 2) ) {
      std::cout << "Not enought PI: "<<PI<<" paths: Buy count: " << pair_data.paths[token0][0].size()<< "|" <<pair_data.paths[token1][0].size() << " Sell count: " << pair_data.paths[token0][1].size() << "|" << pair_data.paths[token1][1].size() << std::endl;
      if(multi_hoop) std::cout << "Tx Multi-Hoop" << std::endl;

      return;
    }

    mpf_class price(ordered_pair_data.reserve_token1/ordered_pair_data.reserve_token0);
    if(price <= 0) {
        std::cout << "Price is 0 or bellow." << std::endl;
        return;
    }
    mpf_class victim_slippage(ammount_token1_victim/ammount_token0_victim);
    victim_slippage = victim_slippage/price;

    if(victim_slippage >= 0.999 || victim_slippage <= 0) {
        std::cout << "Not enough slippage" << std::endl;
        return; //Minimum slippage is 0.1% so if diference of pricce is avove (1-0.001) then the tx has almost no slippage and it will not execute.
    }

    victim_slippage = 1 - victim_slippage; // get the actual slippage.

    //Avoid too much slippage.
    if(victim_slippage >= 0.15 || victim_slippage <= 0){
        std::cout << "Too much slippage: " << victim_slippage << std::endl;
        return;
    }

    //return (pair.reserve0*maxSlipagge / ((BigDecimal(1)-maxSlipagge) * (BigDecimal(1)- this->fee)));
    mpf_class max_entry(ordered_pair_data.reserve_token0*victim_slippage);
    max_entry = max_entry/price_tf_ti;//Convert the ammout of token final to token inical of our wallet.

    price = price - (price*0.02); //Add 2% slippage



    mpf_class input_ammout(20);
    mpz_class pow_decimals;
    if(decimals_tI == 0){//In case we have token0 in our wallet then the first loop it will not execute and we have to assign the number of decimals.
        decimals_tI = ordered_pair_data.decimals_token0;
    }

    mpz_ui_pow_ui(pow_decimals.get_mpz_t(), 10, decimals_tI);//Decimals of the inital token.
    input_ammout = input_ammout*pow_decimals;

    mpz_class ammount_t(input_ammout);//Ammout of token 0 .

    mpz_class victims_firtsToken_ammout(PolyHex::ToDecimal(splited_data[0]));
    if(ammount_t >= (victims_firtsToken_ammout/2)){
        ammount_t = victims_firtsToken_ammout/2;
    }

    if( ammount_t > max_entry){
        ammount_t = max_entry*0.9;
    }

    mpf_class output_t1 = ammount_t*price;
    mpz_class ammount_t1(output_t1);

    std::string hexAmmount0 = ammount_t.get_str();
    hexAmmount0 = PolyHex::ToHex(hexAmmount0);
    hexAmmount0 = std::string(64-hexAmmount0.length(), '0') + hexAmmount0;

    std::string hexAmmount1 = ammount_t1.get_str();
    hexAmmount1 = PolyHex::ToHex(hexAmmount1);
    hexAmmount1 = std::string(64-hexAmmount1.length(), '0') + hexAmmount1;

    std::string hexAmmountZERO = std::string(64, '0');
    std::string walletAddr_withzeros = "000000000000000000000000673c3a65fB93ebB12180160c0192d4a45426B16c";

    std::string deadline = to_string(std::time(nullptr) + 30000); //current timestamp + 30 seconds
    std::string deadlineHex = PolyHex::ToHex(deadline);

    std::string deadLineWithZerosHex = std::string(64 - deadlineHex.length(), '0') + deadlineHex;

    token0 = "000000000000000000000000" + StringConverter::remove0x(token0);
    token1 = "000000000000000000000000" + StringConverter::remove0x(token1);



    //38ed1739

    /*

    std::string request = "0x095ea7b3000000000000000000000000"+StringConverter::remove0x(contract_addr_coppy)+"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff";

    //"        \"nonce\": \"0x"+ PolyHex::ToHex(to_string(nonce)) + "\",\n"
    std::string ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
                      "\t\"params\":[\n"
                      "        {\n"
                      "        \"from\": \"0x673c3a65fB93ebB12180160c0192d4a45426B16c\",\n"
                                                          "        \"to\": \""+ token1_with0x + "\",\n"
                      +buygasParams+
                                                                                    "        \"type\": \""+ tx.type + "\",\n"

                                                                                                                                                                       "\"data\": \""+request+"\"\n"
                                                                                                                                                                                              "        } \n"
                                                                                                                                                                                              // "    \"latest\"\n"
                                                                                                                                                                                          "    ]";
    wsHandler::sendMessage(ws_data); //Send approve
 */
    std::string array_size_abi;
    std::string attack_path_buy;
    std::string attack_path_sell;

    if(multi_hoop){
        std::string size = to_string(splited_data.size() - 6);
        array_size_abi = PolyHex::ToHex(size);
        std::vector<std::string> path_temp_buy(splited_data.begin()+6,splited_data.end());
        std::vector<std::string> path_temp_sell = path_temp_buy;
        std::reverse(path_temp_sell.begin(),path_temp_sell.end());

        for(int i = 0; i < path_temp_buy.size(); i++){
            attack_path_buy += path_temp_buy[i];
        }

        for(int i = 0; i < path_temp_sell.size(); i++){
            attack_path_sell += path_temp_sell[i];
        }


    }else{
        array_size_abi = "0000000000000000000000000000000000000000000000000000000000000002";
        attack_path_buy = token0+token1;
        attack_path_sell = token1+token0;
    }


    array_size_abi = std::string(64-array_size_abi.length(), '0') + array_size_abi;

    std::string prepared_from_address = StringConverter::prepareAddres(tx.from);


    std::string& buyerAddress = Config::server.backrun_addr;
    std::string sellerAddress = "0xac572Fdb3FcB6B567DF7ba6AeF3EAa87BF826332";

    //SELL
    std::string request = "0x6eff13e7"+Config::server.server_id+prepared_from_address+false_abi+og_token_inicial+"00000000000000000000000000000000000000000000000000000000000000a0"+array_size_abi+attack_path_sell;
    Wallet::walletMap[sellerAddress].busy = true;

    std::string ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
              "\t\"params\":[\n"
              "        {\n"
              "        \"from\": \"" + sellerAddress + "\",\n"
                                                       "        \"to\": \""+ Config::server.h3_addr + "\",\n"
              +gasParams+
              "        \"type\": \""+ tx.type + "\",\n"
                                                "        \"nonce\": \"""0x"+ Wallet::walletMap[sellerAddress].next_nonce_hex + "\",\n"

                                                                                                                               "\"data\": \""+request+"\"\n"
                                                                                                                                                      "        } \n"
                                                                                                                                                      // "    \"latest\"\n"
                                                                                                                                                      "    ]";
    wsHandler::sendMessage(ws_data);


    //BUY og_token_inicial
    request = "0x4b8ce765"+Config::server.server_id+prepared_from_address+og_token_inicial+hexAmmount0+"00000000000000000000000000000000000000000000000000000000000000a0"+array_size_abi+attack_path_buy;

    ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
                          "\t\"params\":[\n"
                          "        {\n"
                          "        \"from\": \""+ buyerAddress + "\",\n"
                          "        \"to\": \""+ Config::server.h3_addr + "\",\n"
                          +buygasParams+
                          "        \"type\": \""+ tx.type + "\",\n"
                          "        \"nonce\": \"""0x"+ Wallet::walletMap[buyerAddress].next_nonce_hex + "\",\n"

                                                            "\"data\": \""+request+"\"\n"
                                                                                   "        } \n"
                                                                                   // "    \"latest\"\n"
                                                                                   "    ]";
    wsHandler::sendMessage(ws_data);

    int& total_extra_sells = Config::server.extra_sells;

    for(int i = 0; i < total_extra_sells; i++){
        Wallet::walletMap[sellerAddress].UpdateNonces();
        std::this_thread::sleep_until(system_clock::now() + microseconds (Config::server.delay_extra_sells));

        std::string& bool_abi = false_abi;
        if( (i+1) == total_extra_sells){
            bool_abi = true_abi;
        }

        request = "0x6eff13e7"+Config::server.server_id+prepared_from_address+bool_abi+og_token_inicial+"00000000000000000000000000000000000000000000000000000000000000a0"+array_size_abi+attack_path_sell;


        ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
                              "\t\"params\":[\n"
                              "        {\n"
                              "        \"from\": \"" + sellerAddress + "\",\n"
                                                                       "        \"to\": \""+ Config::server.h3_addr + "\",\n"
                              +gasParams+
                              "        \"type\": \""+ tx.type + "\",\n"
                                                                "        \"nonce\": \"""0x"+ Wallet::walletMap[sellerAddress].next_nonce_hex + "\",\n"

                                                                                                                                               "\"data\": \""+request+"\"\n"
                                                                                                                                                                      "        } \n"
                                                                                                                                                                      // "    \"latest\"\n"
                                                                                                                                                                      "    ]";
        wsHandler::sendMessage(ws_data);

    }

    Wallet::walletMap[sellerAddress].busy = false;


    //Wait and send the other sells




    /*
    auto stop = std::chrono::high_resolution_clock::now();
    auto duration = duration_cast<std::chrono::microseconds>(stop - start);
     */

    //Decode input to individual 64 bits strips.

    //Check if the signature is one of the stored ones "swap signature, other bot detcted signatures"
    //Check if signature is from one of our Exchanges.

    //std::cout << "Queue: "<< std::to_string(Transactions::pending_transactions.pending_count())  << " " << ammount_token0_victim << "/"<< " Time to process: "<< duration.count() << " New transaction: " << tx.hash << " PI: " << PI <<" Pair addr: "<< ordered_pair_data.pair_addr <<" GasLimit: " << tx.gas  << " ammount_token0: " << ammount_token0_victim << " ammount_token1: " <<ammount_token1_victim<< std::endl ;
    std::cout << "Queue: "<< std::to_string(Transactions::pending_transactions.pending_count())  << " " << ammount_token0_victim << "/" << " New transaction: " << tx.hash << " PI: " << PI <<" Pair addr: "<< ordered_pair_data.pair_addr <<" GasLimit: " << tx.gas  << " ammount_token0: " << ammount_token0_victim << " ammount_token1: " <<ammount_token1_victim<< std::endl ;
    std::cout << "From: " << tx.from << std::endl;
    std::cout << "Pow10 decimals t0: " << pow_decimals << std::endl;
    std::cout << "Buying " << ammount_t1 << " t1 with " << ammount_t << " t0"  << " Price (t1/t0): "<< price  << "  Reserves: t0: " << ordered_pair_data.reserve_token0 << " t1: " << ordered_pair_data.reserve_token1 << "  Decimals t1: " << ordered_pair_data.decimals_token1<< std::endl;
    std::cout << "Max Slippage" << victim_slippage << " Max ammout: " << max_entry << std::endl;

    std::vector<Path>& buy_path = pair_data.paths[token0][0];
    std::vector<Path>& sell_path = pair_data.paths[token0][1];
    std::cout << "Num of paths: " << pair_data.paths.size() << std::endl;

    for (Path &path: buy_path) {
        std::cout << "Path to buy: " << path.swap_path_str << std::endl;
    }

    for (Path &path: sell_path) {
        std::cout << "Path to sell: " << path.swap_path_str << std::endl;
    }


    last_tx_time = system_clock::now();
    SendDiscordMessage(tx, PI, ordered_pair_data.pair_addr, 0);
    Wallet::CallUpdateNonces();

    std::cout << std::endl << std::endl;
}

void Transactions::SendDiscordMessage(const Transaction& tx, const mpf_class& PI, addr pairAddr, int mms) {

    if (Config::server.server_id != "0000000000000000000000000000000000000000000000000000000000000001") // Only server one sends this.
        return;

    std::stringstream PI_stream;
    PI_stream << PI;

    //std::string message = "<:discohook:736648398081622016> Transacción enviada!\\n\\n**From**: " + tx.from + "\\n\\n**Target TxHash**: " + tx.hash + "\\n\\n-------\\n\\nPair Address: " + pairAddr + "\\nPrice Impact: " + PI_stream.str() + "\\n\\n@everyone\\n\\n";
    std::string message = "<:discohook:736648398081622016> Transacción enviada!\\n\\n**From**: " + tx.from + "\\n\\n**Target TxHash**: " + "https://polygonscan.com/tx/" + tx.hash + "\\n\\n-------\\n\\nPair Address: " + "https://www.dextools.io/app/polygon/pair-explorer/" +pairAddr + " \\nDuration: " + std::to_string(mms) + " microseconds" + "\\n\\n" + "Profit: " + PI_stream.str() + "\\n\\n@everyone\\n\\n";

    std::string jsonPayload = "{\n"
                              "\"content\": \"" + message + "\",\n"
                              "\"embeds\": null,\n"
                              "\"attachments\": []\n"
                              "} \n";

    Http discordClient(WebhookUrl, HttpMethod::Post, {}, jsonPayload);
    discordClient.WebRequest();

    std::cout << std::endl << "Sent notification to transactions channel." << std::endl;

}





