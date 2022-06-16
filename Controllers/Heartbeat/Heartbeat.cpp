//
// Created by Alberto Romero on 15/6/22.
//

#include "Heartbeat.h"

bool Heartbeat::ProcessRunning;

void Heartbeat::StartBeating() {

    if (ProcessRunning) {
        throw std::runtime_error("Heartbeat is already running.");
        return;
    }
    else if (Config::server.explorerIP.empty()) {
        std::cout << std::endl << "ExplorerIP is missing and so, Heartbeat thread is closing." << std::endl;
        return;
    }
    else if (Config::server.server_id.empty()) {
        std::cout << "ServerID is missing and so, Heartbeat thread is closing.";
        return;
    }

    ProcessRunning = true;
    std::cout << std::endl << "♥ Heartbeat thread is now running." << std::endl;

    // Init client
    Http heartClient("http://" + Config::server.explorerIP + ":" + Config::server.explorerPort + "/v1/heartbeat/update/" + Config::server.server_id
    , HttpMethod::Get
    );

    // Start loop
    while (ProcessRunning) {

        auto start = std::chrono::high_resolution_clock::now();

        std::string jsonResponse = heartClient.WebRequest();
        Document doc;

        doc.Parse(jsonResponse.c_str());

        if (doc.HasParseError() || doc.GetType() != 2) { // Type 2 is kTrueType (true boolean)
            std::cout << std::endl << "WARNING! Error parsing raw Heartbeat document. Maybe PairExplorer is offline or ServerID doesnt exist on PairServer?" << std::endl;
            continue; // Try again.
        }

        auto stop = std::chrono::high_resolution_clock::now();
        auto duration = duration_cast<std::chrono::milliseconds>(stop - start);

        //std::cout << std::endl << std::endl << "♥ Heartbeat sent on " << duration.count() << "ms" << " ! I'm ServerID: " << Config::server.server_id << std::endl << std::endl;
        std::this_thread::sleep_until(system_clock::now() + seconds(5));
    }
}