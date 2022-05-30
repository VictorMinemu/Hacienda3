#include <iostream>

int main() {

    //TODO: Load config.

    //TODO: Update the pair data form server.

    //TODO: check if pair data lenth is different from last time paths were generated, if is diferent calculate paths.

    //TODO: start the pair data upddater thread.

    //TODO start the thread pool to handle the pending transactions. "Aprox 3 threads for 150 transactions/sec"
    //* If the program is very fast maybe we can do it all in one thread and get better performance, this needs to be checked.
    //* no processing shoud be done in this thread, all the processing is delegrated to the threads on the thread pool.

    //TODO: start the trhead/s that check the logs so we can detect bots and attack them in the future.
    //*We shoud detect backrunning bots to avoid them, because we will loose money for sure if we atatck them. "if we add more gas to be in front of them we will also be infront of their victim so we can't atatck them and make profit"

    //TODO: Start the websocket client and set the message handles for each respectivbe function.

    //TODO: Make profit!!!!


    std::cout << "Hello, World!" << std::endl;
    return 0;
}
