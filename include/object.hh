#pragma once

#include <functional>
#include <memory>

#include "config.h"

namespace hoihoi {
    class Object;
    struct Function;

    using Builtin = std::function<Value(std::vector<Value>)>;

    using BuiltinPtr = std::shared_ptr<Builtin>;
    using FunctionPtr = std::shared_ptr<Function>;
    using StringPtr = std::shared_ptr<std::string>;
    using ObjectPtr = std::shared_ptr<Object>;

    class Object {
        protected:
            bool negative;
        public:
            Object(bool negative)
            : negative(negative) {}
            virtual ~Object() = default;

            virtual size_t size() const = 0;

            virtual bool equals(const ObjectPtr& other) const = 0;
            virtual bool equals_inside(const ObjectPtr& other) const = 0;

            virtual size_t hash() const = 0;
            virtual ObjectPtr clone() const = 0;

            virtual std::string to_string() const = 0;
            virtual std::string to_string_fast() const = 0;
            virtual std::string to_format(size_t depth = 1UL, size_t indent = 0UL) const = 0;
            inline bool empty() const { return 0UL == size(); }

            virtual void opposite() = 0;
            virtual ObjectPtr get_opposite() const = 0;

            virtual bool is_terminal() const { return false; }
             
            inline bool is_low() const { return negative && (0UL != size()); }
            inline bool is_neutral() const { return 0UL == size(); }
            inline bool is_high() const { return !negative && (0UL != size()); }
            inline ternary_t get_signed() const {
                return is_neutral()? HOI_TERNARY_NEUTRAL:
                       is_high()? HOI_TERNARY_HIGH: HOI_TERNARY_LOW;
            }
    };
}
