#pragma once

#include "config.h"
#include "value.hh"
#include <array>
#include <cstdlib>
#include <unordered_map>
#include <vector>

namespace hoihoi {

    class Runtime {
        private:
            std::array<Value, HOI_NUM_RANGE_SIZE> numbers;
            std::unordered_map<std::string, Value> globals;

            void init_main_function();
        public:
            Runtime();
            ~Runtime() = default;

            static bool is_number_range(num_t number);
            Value get_number(num_t number) const;
            Value get_number_from_idx(size_t idx) const { return numbers[idx]; }

            Value operator[](const std::string& name) const { return globals.at(name); }
    };
}
