//
// Created by Victor Ruiz Suñe on 02/06/2022.
//

#pragma once

#include <queue>
#include <mutex>
template<class T>
class SafeQueue {

    std::queue<T> q;

    std::mutex m;

public:

    SafeQueue() {}

    void push(T elem) {
        std::lock_guard<std::mutex> lock(m);
        q.push(elem);
    }

    bool next(T& elem) {

        std::lock_guard<std::mutex> lock(m);
        if (q.empty()) {
            return false;
        }
        elem = q.front();
        q.pop();
        return true;

    }

    int pending_count() {
        return q.size();
    }

};
