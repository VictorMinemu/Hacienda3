//
// Created by Alberto Romero on 1/6/22.
//
#pragma once
//{"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0xb66bf587c9f5fa593756a606ce2fd063","result":{"blockHash":null,"blockNumber":null,"from":"0xbd42e4aca6c3f08ac8860c8884c35d6d3cc8344d",
// "gas":"0x103b4","gasPrice":null,"maxFeePerGas":"0x6fc23ae4e","maxPriorityFeePerGas":"0x6fc23ac00",
// "hash":"0xcf9bc0e5312af1907e2e52e6b1d8ba50018eaf33f2ae9082053fb57cbff176ed",
// "input":"0xc21aa00e000000000000000000000000d50d167dd35d256e19e2fb76d6b9bf9f4c571a3e00000000000000000000000000000000000000000000000000000000000cebb3",
// "nonce":"0x6ed","to":"0x226004a7c4cce2f8649efb936b32782a6b9665af",
// "transactionIndex":null,
// "value":"0x0",
// "type":"0x2","accessList":[],"chainId":"0x89","v":"0x0","r":"0x78ac4ec8a7d54e92d9081d0bdb34bdda83506624d9e1ce3a23cc345b65d54bf0","s":"0x345beca34a294ca8c40e0ed0e4cfb32fcd2ed0ef286c4e18c796f50ecc278081"}}}
using namespace std;
struct Transaction {
    std::string from;
    std::string to;
    std::string hash;

    //GAS PARAMS:
    string gas;
    string gasPrice;
    string maxFeePerGas;
    string maxPriorityFeePerGas;

    string input;

    string value;

    string type;


};
