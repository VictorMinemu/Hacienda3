//
// Created by Alberto Romero on 2/6/22.
//

#include "PairServer.h"

bool PairServer::Initialized;
DataSeed PairServer::Seed;

void PairServer::DoDataSeed()
{
    if (!Seed.FactoryToContractMap.empty()) {
        std::cout << std::endl << "DataSeed already done." << std::endl;
        return;
    }

    // Quickswap
    auto qs = "0x5757371414417b8C6CAad45bAeF941aBc7d3Ab32";
    Seed.FactoryToContractMap.emplace(qs, std::unordered_map<std::string, std::string>());
        Seed.FactoryToContractMap[qs].emplace("0xb8b3f33938f6b62e28df6a4d7060fb88e90db68f", "0xa5e0829caced8ffdd4de3c43696c57f7d7a678ff");

    // Sushiswap
    auto sw = "0xc35DADB65012eC5796536bD9864eD8773aBc74C4";
    Seed.FactoryToContractMap.emplace(sw,
                                      std::unordered_map<std::string, std::string>());
        Seed.FactoryToContractMap[sw].emplace("0x869e50f28e59d4996f7042cf9ee8991b2cb96a97", "0x1b02da8cb0d097eb8d57a175b88c7d8b47997506");

    // Any other DataSeed here.

    std::cout << std::endl << "DataSeed done." << std::endl;
}



void PairServer::Fetch()
{
    if (Initialized) {
        std::cout << std::endl << "PairServer already fetched." << std::endl;
        return;
    }



    for (auto& map : Seed.FactoryToContractMap)
    {
        const std::string& factoryAddr = map.first;

        Http clientForCount = Http("http://" + Config::server.explorerIP + ":" + Config::server.explorerPort + "/v1/explorer/count/" + factoryAddr
                , HttpMethod::Get);

        std::string jsonResponseForCount = clientForCount.WebRequest();
        Document docForCount;
        docForCount.Parse(jsonResponseForCount.c_str());

        int pairsCount = 0;

        try {
            pairsCount = docForCount.GetInt();
            if (pairsCount == 0)
                throw std::runtime_error("c murio");

        } catch (std::exception& ex) {
            std::cout << std::endl << "Error parsing PairExplorer.Count" << std::endl;
            break;
        }

        std::cout << std::endl << "About to catch " << pairsCount << " pairs for Factory: " << factoryAddr << std::endl;

        int pairsCountDone = 0;
        int greeple = 10000;

        while (pairsCount - 1 > pairsCountDone) {

            Http clientForPairs = Http("http://" + Config::server.explorerIP + ":" + Config::server.explorerPort + "/v1/explorer/get/" + factoryAddr
                 + "/" + std::to_string(pairsCountDone) + "/" + std::to_string(greeple), HttpMethod::Get);

            std::string jsonResponseForPairs = clientForPairs.WebRequest();
            Document docForPairs;
            docForPairs.Parse(jsonResponseForPairs.c_str());

            if (docForPairs.HasParseError() || docForPairs.GetType() != 4) { // type 4 is array.
                std::cout << std::endl << "Error parsing raw Pair document." << std::endl;
                break;
            }

            for(auto& pairRaw : docForPairs.GetArray()){
                Pair newPair;

                //std::cout << "debug:: " << pairsCountDone << std::endl;

                try {
                    newPair.pair_addr = pairRaw["pairAddr"].GetString();
                    newPair.exchange_router = map.second.begin()->second;
                    newPair.pool_decimals = pairRaw["pairDecimals"].GetInt();
                    newPair.factory_address = factoryAddr;
                    newPair.token0 = pairRaw["token0Addr"].GetString();
                    newPair.decimals_token0 = pairRaw["token0Decimals"].GetInt();
                    newPair.token1 = pairRaw["token1Addr"].GetString();
                    newPair.decimals_token1 = pairRaw["token1Decimals"].GetInt();

                    if (newPair.decimals_token0 == 0 || newPair.decimals_token1 == 0) // Es un token prehistorico!
                    {
                        pairsCountDone++;
                        continue;
                    }

                    // Reserves
                    newPair.reserve_token0 = mpz_class(pairRaw["token0Reserves"].GetString());
                    newPair.reserve_token1 = mpz_class(pairRaw["token1Reserves"].GetString());

                    if (newPair.reserve_token0 == mpz_class(0) || newPair.reserve_token1 == mpz_class(0))
                    {
                        pairsCountDone++;
                        continue;
                    }
                }

                catch (std::exception& ex) {
                    std::cout << std::endl << "Error parsing a Pair from the Explorer. Current catch-point: " << pairsCountDone << std::endl;
                    break;
                }

                // Save Pair and continue
                PairData::pairList.emplace(newPair.pair_addr, newPair);
                PairData::helper_add_to_map(newPair);

                pairsCountDone++;
            }
        }

        std::cout << "Pairs are ready for Factory: " << factoryAddr << std::endl;
    }

    Initialized = true;

    std::cout << "Trying to load paths from file" << std::endl;

    std::ifstream pairFileia;

    pairFileia.open ("pairPaths.bin");

    if(pairFileia && pairFileia.peek() != std::ifstream::traits_type::eof()){
        std::cout << "We have paths saved in file, loading them..." << std::endl;

        boost::archive::text_iarchive ia(pairFileia);

        static std::unordered_map<std::string, Pair> pairList_temp;

        ia >> pairList_temp;

        for (auto &[pairAddr, pair_file]: pairList_temp) {

            Pair& local_pair = PairData::pairList[pairAddr];

            local_pair.paths = pair_file.paths;

            local_pair.processed = pair_file.processed;
            local_pair.hasBothPath = pair_file.hasBothPath;

        }

        pairFileia.close();
        std::cout << "Pairs loaded from file." << std::endl;

    }


    PairData::generatePaths_MT();

    std::cout << "Saving new paths to local file...." << std::endl;
    std::ofstream pairFileOut;

    pairFileOut.open ("pairPaths.bin");

    boost::archive::text_oarchive oarch(pairFileOut);

    oarch << PairData::pairList;

    pairFileOut.close();

    std::cout << "All done, path loaded and saved." << std::endl;



}