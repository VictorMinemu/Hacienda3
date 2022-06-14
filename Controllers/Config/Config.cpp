//
// Created by Victor Ruiz Suñe on 01/06/2022.
//

#include "Config.h"

Server Config::server;
Matic Config::matic;

bool Config::CacheLoaded = false;

std::set<addr> Config::addrBlacklist;
std::set<addr> Config::tempAddrBlacklist;

void Config::StartupConfig()
{
    if (Config::CacheLoaded)
    {
        std::cout << "Startup cache is already loaded" << std::endl << std::endl;
        return;
    }

    Document document;

    FILE *fp = fopen("../data/config.json", "r");
    char buf[0XFFFF];

    rapidjson::FileReadStream input(fp, buf, sizeof(buf));
    document.ParseStream(input);
    fclose(fp);

    Server preparedServer;
    preparedServer.config_name = document["config_name"].GetString();
    preparedServer.ip = document["ip"].GetString();
    preparedServer.port = document["port"].GetString();
    preparedServer.webPort = document["webPort"].GetString();
    preparedServer.explorerIP = document["explorerIP"].GetString();
    preparedServer.explorerPort = document["explorerPort"].GetString();
    preparedServer.secure = true;
    preparedServer.polygonscanApiKey = document["polygonscanApiKey"].GetString();
    preparedServer.quickswapSmartContractAddress = document["quickswapSmartContractAddress"].GetString();
    preparedServer.sushiswapSmartContractAddress = document["sushiswapSmartContractAddress"].GetString();
    preparedServer.gasLimit = document["gasLimit"].GetDouble();
    preparedServer.gasLimitMinimum = document["gasLimitMinimum"].GetDouble();
    preparedServer.maxGasPriceGwei = document["maxGasPriceGwei"].GetDouble();
    preparedServer.minGasPriceGwei = document["minGasPriceGwei"].GetDouble();
    preparedServer.gasUsedPromedium = document["gasUsedPromedium"].GetDouble();
    preparedServer.gasLimitPromedium = document["gasLimitPromedium"].GetDouble();
    preparedServer.gasLimitMaximum = document["gasLimitMaximum"].GetDouble();
    preparedServer.gasWaveTresholdGwei = document["gasWaveTresholdGwei"].GetDouble();
    preparedServer.maxPercentageBelowStandardGas = document["maxPercentageBelowStandardGas"].GetDouble();
    preparedServer.chain = document["chain"].GetString();
    preparedServer.swapSign = document["swapSign"].GetString();

    Config::CacheLoaded = true;

    if ( (preparedServer.quickswapSmartContractAddress.empty() || preparedServer.sushiswapSmartContractAddress.empty()) ) {
        throw std::runtime_error("enableSmartContract is true but there is no smartContractAddress (quick/sushi (or both) are empty)");
    }

    Config::server = preparedServer;

    std::cout << ">> config.json is loaded. Running on: " << Config::server.chain << " <<" << std::endl << std::endl;
}

void Config::StartupBlacklist() {

    std::string fileName = "../data/blacklist.txt";

    char* tempLine = nullptr;
    size_t len = 0;

    FILE* input_file = fopen(fileName.c_str(), "r");
    if (input_file == nullptr)
        throw std::runtime_error("blacklist.txt is missing (IN)");


    while ((getline(&tempLine, &len, input_file)) != -1) {
        if (tempLine && !tempLine[0])
            continue;

        Config::addrBlacklist.emplace(tempLine);
    }

    // Cerrar
    fclose(input_file);
    free(tempLine);

}

bool Config::SaveToBlacklist(addr address) {

    std::ofstream stream("../data/blacklist.txt", std::ios_base::app);
    if (!stream.is_open()) {
        throw std::runtime_error("blacklist.txt is missing (IN)");
        std::cout << std::endl << "Where is blacklist.txt (IN) ?" << std::endl;

        return false;
    }

    Config::addrBlacklist.emplace(address);

    stream << "\n" + address;

    stream.close();
    return true;
}

void Config::PedroFromBlacklist(addr address) {

    if (Config::tempAddrBlacklist.count(address) == 0) {
        std::cout << std::endl << "(!) Pedro da un ultimatum al From: " << address << std::endl;
        Config::tempAddrBlacklist.emplace(address);

        return;
    }

     std::cout << std::endl << "(!) Pedro ha castigado al From: " << address << std::endl;
     Config::SaveToBlacklist(address);
}