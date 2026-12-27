#pragma once

#include <string>

namespace hoihoi {
    inline std::string print_indent(size_t indent) {
        std::string res;
        for(size_t i=0UL; i<indent; i++)
            res += " ";
        return res;
    }
}
