//
// Created by Victor Ruiz Suñe on 31/05/2022.
//

#pragma once
#include <string>
#include <map>
#include <vector>

#include <fstream>

// include headers that implement a archive in simple text format
#include <boost/archive/text_oarchive.hpp>
#include <boost/archive/text_iarchive.hpp>

struct Path {
    friend class boost::serialization::access;

    int hoops;

    std::vector<std::string> swap_path;
    std::string swap_path_str;

    template<class Archive>
    void serialize(Archive & ar, const unsigned int version)
    {
        ar & swap_path;
        ar & swap_path_str;
    }
};
