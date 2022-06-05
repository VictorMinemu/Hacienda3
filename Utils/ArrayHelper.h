//
// Created by Victor Ruiz Suñe on 05/06/2022.
//

#pragma once

#include <boost/range/sub_range.hpp>
#include <iostream>
#include <algorithm>

#include <vector>
#include <map>
#include <unordered_map>



template <typename C>
using CItRange = boost::sub_range<const C>;

class ArrayHelper{

public:

    template <typename C>
    static std::vector<CItRange<C>> split(const C& c, size_t parts) {
        const size_t step = c.size() / parts;
        int remainder = c.size() % parts;
        std::vector<CItRange<C>> slices;
        auto it = begin(c);
        while(it != end(c)) {
            auto sliceBegin = it;
            size_t remainderSpread = remainder-- > 0 ? 1 : 0;
            std::advance(it, std::min(step + remainderSpread, (size_t)std::distance(it, end(c))));
            slices.push_back(CItRange<C>{sliceBegin, it});
        }

        return slices;
    }

};
