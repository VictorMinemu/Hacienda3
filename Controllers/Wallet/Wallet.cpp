//
// Created by Alberto Romero on 3/6/22.
//

#include "Wallet.h"


std::unordered_map<std::string, mpz_class> Wallet::base_tokens;
std::map<std::string, Wallet> Wallet::walletMap;
bool Wallet::seedDone = false;
bool Wallet::NonceThreadRunning = false;

void Wallet::FetchNonces() {
    /*
    if (this->nonceFetched) {
        std::cout << "Nonce already fetched for Wallet: " << this->address  << std::endl;
        return;
    }
     **/

    if (!Wallet::NonceThreadRunning)
        std::cout << "About to fetch nonces for Wallet: " << this->address << std::endl;

    std::string payload = "{"

            "\t\"method\":\"eth_getTransactionCount\",\n"
                          "\t\"params\":[\n"
                          "\""+this->address+"\",\n"
                          "\"latest\"\n"
                          "],"
                          "\"id\": 1"
                          "}";

    Http nonceClient("http://" + Config::server.ip + ":" + Config::server.webPort + "/"
            , HttpMethod::Post, {}, payload
    );

    std::string jsonResponse = nonceClient.WebRequest();

   // std::cout << payload << std::endl;
    //std::cout << jsonResponse;

    Document nonceDoc;
    nonceDoc.Parse(jsonResponse.c_str());

    if ((nonceDoc.HasParseError()) || (nonceDoc["id"].GetType() != 6)) {
        std::cout << "Error fetching nonces for Wallet: " << this->address;

        throw std::runtime_error("Error fetching nonces");
        return;
    }

    std::string nonceHex = nonceDoc["result"].GetString();
    std::string nonceDecimal = PolyHex::ToDecimal(nonceHex);

    this->next_nonce_int = std::stoi(nonceDecimal);
    this->next_nonce_hex = nonceHex;
    this->current_nonce = this->next_nonce_int - 1;

    this->nonceFetched = true;

    if (!Wallet::NonceThreadRunning)
        std::cout << "(Debug) Sucessfully fetched nonces for Wallet: " << this->address << std::endl << "Next nonce: " << this->next_nonce_int << std::endl;

}

void Wallet::UpdateNonces() {
    if (!(this->nonceFetched)) {
        throw std::runtime_error("Cant update nonces, they were not fetched before");
        return;
    }

    this->next_nonce_int++;
    std::string next_nonce_str = std::to_string(this->next_nonce_int);
    this->next_nonce_hex = PolyHex::ToHex(next_nonce_str);

    this->current_nonce++;

    std::cout << "(Debug) Updated nonce for Wallet: " << this->address << std::endl;
}

void Wallet::Seed() {
    if (Wallet::seedDone) {
        std::cout << "Wallet seed was already done." << std::endl;
        return;
    }

  // Buyer
  Wallet::walletMap.emplace(Config::server.backrun_addr, Wallet(Config::server.backrun_addr));

  // Seller
  std::string sellerAddr = "0xac572Fdb3FcB6B567DF7ba6AeF3EAa87BF826332";
  Wallet::walletMap.emplace(sellerAddr, Wallet(sellerAddr));

  // Request
  for (auto& [key, wallet] : Wallet::walletMap)
  {
      Wallet& walletObj = wallet;
      walletObj.FetchNonces();
  }


  Wallet::seedDone = true;
}

void Wallet::CallUpdateNonces() {
    for (auto& [key, wallet] : Wallet::walletMap)
    {
        Wallet walletObj = wallet;
        walletObj.UpdateNonces();

        // Make sure
        wallet = walletObj;
        Wallet::walletMap[wallet.address] = wallet;
    }
}

void Wallet::CallUpdateNoncesThreaded() {

    if (Wallet::NonceThreadRunning)
        return;

    NonceThreadRunning = true;

    while (NonceThreadRunning) {
        for (auto& [key, wallet] : Wallet::walletMap)
        {
            Wallet& walletObj = wallet;

            if (walletObj.busy)
                continue;

            walletObj.FetchNonces();

            // Make sure
            wallet = walletObj;
            Wallet::walletMap[wallet.address] = wallet;
        }

        std::this_thread::sleep_until(system_clock::now() + seconds(2));
    }
}



Wallet::Wallet(std::string address) {
    this->address = address;
    this->pending_transactions = {};
}

Wallet::Wallet() {

}