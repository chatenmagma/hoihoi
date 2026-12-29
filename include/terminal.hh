#pragma once

#include "object.hh"

#include <variant>

namespace hoihoi {
    using ClusterTerminalValue = std::variant<
        std::monostate,
        ternary_t,
        int_t, num_t,

        BuiltinPtr,
        FunctionPtr,
        StringPtr
    >;

    class ClusterTerminal final: public Object {
        private:
            ClusterTerminalValue value;
        public:
            ClusterTerminal(bool negative = false)
                : Object(negative), value(std::monostate{}) {}
            ClusterTerminal(int_t integer, bool negative = false)
                : Object(negative), value(integer) {}
            ClusterTerminal(num_t number, bool negative = false)
                : Object(negative), value(number) {}
            ClusterTerminal(ternary_t ternary)
                : Object(HOI_TERNARY_LOW == ternary), value(ternary) {}
            ClusterTerminal(std::string str, bool negative = false)
                : Object(negative), value(std::make_shared<std::string>(str)) {};
            ClusterTerminal(StringPtr str, bool negative = false)
                : Object(negative), value(str) {};
            ClusterTerminal(ClusterTerminalValue value, bool negative = false)
                : Object(negative), value(std::move(value)) {}
            ~ClusterTerminal() override = default;

            bool equals(const ObjectPtr& other) const override;
            bool equals_inside(const ObjectPtr& other) const override;

            size_t size() const override { 
                if(std::holds_alternative<ternary_t>(value))
                    return (std::get<ternary_t>(value) == HOI_TERNARY_NEUTRAL)? 0UL: 1UL;
                return 1UL; 
            }

            template<typename T>
            T& get() {
                if constexpr (std::is_same_v<T, std::string>)
                    return *std::get<StringPtr>(value);
                else if constexpr (std::is_same_v<T, Builtin>)
                    return *std::get<BuiltinPtr>(value);
                else if constexpr (std::is_same_v<T, Function>)
                    return *std::get<FunctionPtr>(value);
                else
                    return std::get<T>(value);
            }
            inline ClusterTerminalValue& get_value() noexcept { return value; }
            template<typename T>
            const T& get() const {
                if constexpr (std::is_same_v<T, std::string>)
                    return *std::get<StringPtr>(value);
                else if constexpr (std::is_same_v<T, Builtin>)
                    return *std::get<BuiltinPtr>(value);
                else if constexpr (std::is_same_v<T, Function>)
                    return *std::get<FunctionPtr>(value);
                else
                    return std::get<T>(value);
            }
            inline const ClusterTerminalValue& get_value() const noexcept { return value; }

            template<typename T>
            bool is() const {
                if constexpr (std::is_same_v<T, std::string>)
                    return std::holds_alternative<StringPtr>(value);
                else if constexpr (std::is_same_v<T, Builtin>)
                    return std::holds_alternative<BuiltinPtr>(value);
                else if constexpr (std::is_same_v<T, Function>)
                    return std::holds_alternative<FunctionPtr>(value);
                else
                    return std::holds_alternative<T>(value);
            }

            void opposite() override { negative = !negative; }
            ObjectPtr get_opposite() const override {
                ObjectPtr o = this->clone();
                o->opposite();
                return o;
            }

            size_t hash() const override;
            ObjectPtr clone() const override {
                if(std::holds_alternative<StringPtr>(value))
                    return std::make_shared<ClusterTerminal>(*std::get<StringPtr>(value), negative);
                return std::make_shared<ClusterTerminal>(value, negative);
            }
            std::string to_string() const override;
            std::string to_string_fast() const override { return this->to_string(); }
            std::string to_format(size_t, size_t indent) const override { return this->to_string(); }

            bool is_terminal() const override { return true; }
    };
}
