//
// Created by Victor Ruiz Suñe on 02/06/2022.
//

#include "Transactions.h"




SafeQueue<Transaction> Transactions::pending_transactions;

//TRANS DATA:
//{"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0xb66bf587c9f5fa593756a606ce2fd063","result":{"blockHash":null,"blockNumber":null,"from":"0xbd42e4aca6c3f08ac8860c8884c35d6d3cc8344d","gas":"0x103b4","gasPrice":null,"maxFeePerGas":"0x6fc23ae4e","maxPriorityFeePerGas":"0x6fc23ac00","hash":"0xcf9bc0e5312af1907e2e52e6b1d8ba50018eaf33f2ae9082053fb57cbff176ed","input":"0xc21aa00e000000000000000000000000d50d167dd35d256e19e2fb76d6b9bf9f4c571a3e00000000000000000000000000000000000000000000000000000000000cebb3","nonce":"0x6ed","to":"0x226004a7c4cce2f8649efb936b32782a6b9665af","transactionIndex":null,"value":"0x0","type":"0x2","accessList":[],"chainId":"0x89","v":"0x0","r":"0x78ac4ec8a7d54e92d9081d0bdb34bdda83506624d9e1ce3a23cc345b65d54bf0","s":"0x345beca34a294ca8c40e0ed0e4cfb32fcd2ed0ef286c4e18c796f50ecc278081"}}}

void Transactions::handleWS_PendingTransactions(Value& data){


    Value& result = data["params"]["result"];
    Transaction tx;

    tx.hash = result["hash"].GetString();
    tx.from = result["from"].GetString();
    Value& to = result["to"];
    if (to.GetType() != 5) return;


    tx.to = to.GetString();

    tx.value = result["value"].GetString();
    tx.input = result["input"].GetString();
    tx.type = result["type"].GetString();
    tx.gas = result["gas"].GetString();

    Value& gasPrice = result["gasPrice"];
    if(gasPrice.GetType() != 5){ //5: string
        tx.maxFeePerGas = result["maxFeePerGas"].GetString();
        tx.maxPriorityFeePerGas = result["maxPriorityFeePerGas"].GetString();
    }else{
        tx.gasPrice = result["gasPrice"].GetString();
    }

    Transactions::pending_transactions.push(tx);



}


void Transactions::process_PendingTransactions(){
    Transaction tx;
    float tx_fee = 0.003;

    if(!Transactions::pending_transactions.next(tx)) return;

    if(tx.from == "0x673c3a65fb93ebb12180160c0192d4a45426b16c"){
        std::cout << "From propio detectado: " << tx.from  << " | Hash: " << tx.hash << std::endl;
        return;
    }

    if(tx.from == "0xd95a366a2c887033ba71743c6342e2df470e9db9") return;


    if(Config::addrBlacklist.contains(tx.from)) return;



    auto start = std::chrono::high_resolution_clock::now();
    //Start processig the transaction.

    //! /!\ Time is critical.
    tx.input = StringConverter::remove0x(tx.input);
    std::string method_signature = tx.input.substr(0,8);

    if(method_signature != "8803dbee" && method_signature != "38ed1739") return;




    tx.input = tx.input.substr(8,(tx.input.length()-8));
    std::vector<std::string> splited_data = StringConverter::split(tx.input, 64);

    if(splited_data.size() > 8 ) return; //TEMPORAL

    mpz_class ammount_token0_victim(PolyHex::ToDecimal(splited_data[0]));
    mpz_class ammount_token1_victim(PolyHex::ToDecimal(splited_data[1]));

    //Temporal from this point.
    std::string token0 = "0x"+splited_data[splited_data.size()-2].substr(24, 40);
    std::string token1 = "0x"+splited_data.back().substr(24, 40);

    std::string token1_with0x = token1;


    //TEMP filter only tokens in our wallet.
    if(!Wallet::base_tokens.contains(token0)) return;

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

    Pair ordered_pair_data = pair_data;

    std::string router = pair_data.exchange_router;

    mpf_class reserves_to_use = pair_data.reserve_token1;

    if(token1 != pair_data.token1){
        reserves_to_use = pair_data.reserve_token0;

        swap(ordered_pair_data.decimals_token1, ordered_pair_data.decimals_token0);
        swap(ordered_pair_data.reserve_token0, ordered_pair_data.reserve_token1);

    }


    if(reserves_to_use <= 0) return;

    mpf_class PI = (ammount_token1_victim+reserves_to_use)/reserves_to_use;

    if(PI < 1.004){
      std::cout << "Not enought PI: paths: Buy count: " << pair_data.paths[token0][0].size()<< "|" <<pair_data.paths[token1][0].size() << " Sell count: " << pair_data.paths[token0][1].size() << "|" << pair_data.paths[token1][1].size() << std::endl;
        return;
    }

    mpf_class price(ordered_pair_data.reserve_token1/ordered_pair_data.reserve_token0);

    mpf_class victim_slippage(((ammount_token1_victim/ammount_token0_victim)/price));

    //return (pair.reserve0*maxSlipagge / ((BigDecimal(1)-maxSlipagge) * (BigDecimal(1)- this->fee)));
    mpf_class max_entry(ordered_pair_data.reserve_token0*victim_slippage);

    price = price - (price*0.02); //Add 2% slippage

    std::string gasParams;
    Transaction tx_copy = tx;
    std::string buygasParams;
    std::string temp;

    bool isType0x2 = tx.type == "0x2";

    if ( !isType0x2 ){
        gasParams += "        \"gasPrice\": \"" + tx.gasPrice + "\",\n";
        temp = mpz_class(mpz_class(PolyHex::ToDecimal(tx_copy.gasPrice))+100).get_str();
        buygasParams += "        \"gasPrice\": \"0x" + PolyHex::ToHex(temp)  + "\",\n";

        if (Gas::CheckGas(tx.gasPrice, tx)) return;//Check if the transactions gas is superior to the actual promedium gas price.
    }

    if(isType0x2){
        if ( !(tx.maxPriorityFeePerGas != "" && tx.maxPriorityFeePerGas.empty()) ){
            gasParams += "        \"maxPriorityFeePerGas\": \"" + tx.maxPriorityFeePerGas + "\",\n";
            temp = mpz_class(mpz_class(PolyHex::ToDecimal(tx_copy.maxPriorityFeePerGas))+100).get_str();
            buygasParams += "        \"maxPriorityFeePerGas\": \"0x" + PolyHex::ToHex(temp) + "\",\n";
        }

        if ( !(tx.maxFeePerGas != "" && tx.maxFeePerGas.empty()) ){
            gasParams += "        \"maxFeePerGas\": \"" + tx.maxFeePerGas + "\",\n";
            temp = mpz_class(mpz_class(PolyHex::ToDecimal(tx_copy.maxFeePerGas))+100).get_str();
            buygasParams += "        \"maxFeePerGas\": \"0x" + PolyHex::ToHex(temp) + "\",\n";
        }

        if (Gas::CheckGas(tx.maxFeePerGas, tx)) return;//Check if the transactions gas is superior to the actual promedium gas price.
    }


    if ( !(tx.gas != "" && tx.gas.empty()) ){
        gasParams += "        \"gas\": \"" + tx.gas + "\",\n";
        buygasParams += "        \"gas\": \"" + tx.gas + "\",\n";
    }

    mpf_class input_ammout(0.1);
    mpz_class pow_decimals;
    mpz_ui_pow_ui(pow_decimals.get_mpz_t(), 10, ordered_pair_data.decimals_token0);
    input_ammout = input_ammout*pow_decimals;
    mpz_class ammount_t(input_ammout);//Ammout of token 0 .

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


    std::string contract_addr = "0xc5a94ff468f13abd292532fdc149609a9d29b26f";
    std::string contract_addr_coppy = contract_addr;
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



    //SELL
    std::string request = "0x34c3567900000000000000000000000000000000000000000000000000000000000000200000000000000000000000000000000000000000000000000000000000000002"+token1+token0;

    std::string ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
                          "\t\"params\":[\n"
                          "        {\n"
                          "        \"from\": \"0xac572Fdb3FcB6B567DF7ba6AeF3EAa87BF826332\",\n"
                          "        \"to\": \""+ contract_addr + "\",\n"
                          +gasParams+
                          "        \"type\": \""+ tx.type + "\",\n"

                                                            "\"data\": \""+request+"\"\n"
                                                                                   "        } \n"
                                                                                   // "    \"latest\"\n"
                                                                                   "    ]";
    wsHandler::sendMessage(ws_data);

    //BUY
    request = "0x8998e815"+hexAmmount0+"00000000000000000000000000000000000000000000000000000000000000400000000000000000000000000000000000000000000000000000000000000002"+token0+token1;

    ws_data = "\t\"method\":\"eth_sendTransaction\",\n"
                          "\t\"params\":[\n"
                          "        {\n"
                          "        \"from\": \"0x673c3a65fB93ebB12180160c0192d4a45426B16c\",\n"
                          "        \"to\": \""+ contract_addr + "\",\n"
                          +buygasParams+
                          "        \"type\": \""+ tx.type + "\",\n"

                                                            "\"data\": \""+request+"\"\n"
                                                                                   "        } \n"
                                                                                   // "    \"latest\"\n"
                                                                                   "    ]";
    wsHandler::sendMessage(ws_data);




    auto stop = std::chrono::high_resolution_clock::now();
    auto duration = duration_cast<std::chrono::microseconds>(stop - start);

    //Decode input to individual 64 bits strips.

    //Check if the signature is one of the stored ones "swap signature, other bot detcted signatures"
    //Check if signature is from one of our Exchanges.

    std::cout << "Queue: "<< std::to_string(Transactions::pending_transactions.pending_count())  << " " << ammount_token0_victim << "/"<< " Time to process: "<< duration.count() << " New transaction: " << tx.hash << " PI: " << PI <<" Pair addr: "<< ordered_pair_data.pair_addr <<" GasLimit: " << tx.gas  << " ammount_token0: " << ammount_token0_victim << " ammount_token1: " <<ammount_token1_victim<< std::endl ;
    std::cout << "From: " << tx.from << std::endl;
    std::cout << "Pow10 decimals t0: " << pow_decimals << std::endl;
    std::cout << "Buying " << ammount_t1 << " t1 with " << ammount_t << " t0"  << " Price (t1/t0): "<< price  << "  Reserves: t0: " << ordered_pair_data.reserve_token0 << " t1: " << ordered_pair_data.reserve_token1 << "  Decimals t1: " << ordered_pair_data.decimals_token1<< std::endl;
    std::vector<Path>& buy_path = pair_data.paths[token0][0];
    std::vector<Path>& sell_path = pair_data.paths[token0][1];
    std::cout << "Num of paths: " << pair_data.paths.size() << std::endl;

    for (Path &path: buy_path) {
        std::cout << "Path to buy: " << path.swap_path_str << std::endl;
    }

    for (Path &path: sell_path) {
        std::cout << "Path to sell: " << path.swap_path_str << std::endl;
    }



    std::cout << std::endl << std::endl;
}