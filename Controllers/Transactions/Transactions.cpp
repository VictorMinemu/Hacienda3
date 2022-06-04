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

    if(!Transactions::pending_transactions.next(tx)) return;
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

    //swapTokensForExactTokens has the tokens inverted.
    if(method_signature == "8803dbee"){
        std::swap(ammount_token0_victim, ammount_token1_victim);//Change ammount0 for ammount1 and vice versa.
    }



    Pair* pair = PairData::getPair[token0][token1][tx.to];

    if(pair == nullptr){
        std::cout << "Pair not found " << std::to_string(PairData::getPair[token0].size()) << " T0: " << token0 << " T1: " << token1 <<std::endl;
        return;
    }

    Pair& pair_data = *pair;

    mpf_class reserves_to_use = pair_data.reserve_token1;

    if(token1 != pair_data.token1){
        reserves_to_use = pair_data.reserve_token0;

    }


    if(reserves_to_use <= 0) return;

    mpf_class PI = (ammount_token1_victim+reserves_to_use)/reserves_to_use;

    auto stop = std::chrono::high_resolution_clock::now();
    auto duration = duration_cast<std::chrono::microseconds>(stop - start);

    if(PI > 2){
        std::cout << "PI grande: " << token0 << " res: " << reserves_to_use << " Ammount: " << ammount_token0_victim << std::endl;
    }
    //Decode input to individual 64 bits strips.

    //Check if the signature is one of the stored ones "swap signature, other bot detcted signatures"
    //Check if signature is from one of our Exchanges.

    std::cout << "Queue: "<< std::to_string(Transactions::pending_transactions.pending_count())  << " " << ammount_token0_victim << "/"<< " Time to process: "<< duration.count() << " New transaction: " << tx.hash << " PI: " << PI << " GasLimit: " << tx.gas  << " ammount_token0: " << ammount_token0_victim << " ammount_token1: " <<ammount_token1_victim<< std::endl ;
    std::vector<Path>& buy_path = pair_data.paths[token0][0];
    std::vector<Path>& sell_path = pair_data.paths[token0][1];

    for (auto &path: buy_path) {
        std::cout << "First path to buy: " << buy_path[0].swap_path_str << std::endl;
    }

    if(sell_path.size() >0){
        std::cout << "First path to sell: " << sell_path[0].swap_path_str << std::endl;
    }

    std::cout << std::endl;
}