//
// Created by Victor Ruiz Suñe on 02/06/2022.
//
#pragma once

#include <boost/lockfree/queue.hpp>


extern boost::lockfree::queue<char[400]> update_queue;


