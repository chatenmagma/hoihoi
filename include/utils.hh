#pragma once

#include <string>

namespace hoihoi {
    inline std::string print_ident(size_t ident) {
        std::string res;
        for(size_t i=0UL; i<ident; i++)
            res += " ";
        return res;
    }
}
