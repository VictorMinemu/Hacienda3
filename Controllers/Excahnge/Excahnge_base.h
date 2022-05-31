//
// Created by Victor Ruiz Suñe on 31/05/2022.
//


#ifndef HACIENDA3_EXCAHNGE_BASE_H
#define HACIENDA3_EXCAHNGE_BASE_H

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>
using namespace boost::multiprecision;

class Excahnge_base {

protected:
    std::string name;
    float fee;
    std::string router_address;
    std::string factory_address;
public:
    virtual float calculateSlippage(uint256_t ammount_token0, uint256_t ammount_token1);


};


#endif //HACIENDA3_EXCAHNGE_BASE_H
