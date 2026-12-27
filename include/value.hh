#pragma once

#include "config.h"
#include "vm/instruction.hh"

#include <cstdint>
#include <functional>
#include <memory>
#include <ostream>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

namespace hoihoi {
    class Object;
    struct Function;
    class Value;

    using Builtin = std::function<Value(std::vector<Value>)>;

    using BuiltinPtr = std::shared_ptr<Builtin>;
    using FunctionPtr = std::shared_ptr<Function>;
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
            virtual std::string to_format(size_t deep = 1UL, size_t ident = 0UL) const = 0;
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

    using StringPtr = std::shared_ptr<std::string>;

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
            ClusterTerminal(ternary_t ternary, bool negative = false)
                : Object(negative), value(ternary) {}
            ClusterTerminal(std::string str, bool negative = false)
                : Object(negative), value(std::make_shared<std::string>(str)) {};
            ClusterTerminal(StringPtr str, bool negative = false)
                : Object(negative), value(str) {};
            ClusterTerminal(ClusterTerminalValue value, bool negative = false)
                : Object(negative), value(std::move(value)) {}
            ~ClusterTerminal() override = default;

            bool equals(const ObjectPtr& other) const override;
            bool equals_inside(const ObjectPtr& other) const override;

            size_t size() const override { return 1UL; }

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
                else if constexpr (std::is_same_v<T, FunctionPtr>)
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
            std::string to_format(size_t, size_t ident) const override { return this->to_string(); }

            bool is_terminal() const override { return true; }
    };

    struct ObjectPtrHash {
        size_t operator()(const ObjectPtr& o) const {
            return o? o->hash(): 0UL;
        }
    };

    class Cluster final: public Object {
        private:
            std::vector<ObjectPtr> values;
        public:
            Cluster(bool negative = false)
                : Object(negative) {}
            Cluster(std::vector<ObjectPtr> values, bool negative)
                : Object(negative), values(std::move(values)) {}
            ~Cluster() override = default;

            bool equals(const ObjectPtr& other) const override;
            bool equals_inside(const ObjectPtr& other) const override;
            /**
             * @brief Give the count inside the cluster
             * @param value the value find
             * @return int64_t give the count of the value seach, if the value is oppiste the int64_t is negative.
             */
            int64_t count(const ObjectPtr& value) const;

            size_t size() const override { return values.size(); }

            void push(ObjectPtr obj);
            ObjectPtr pop();

            void add(const std::shared_ptr<Cluster>& value);
            void sub(const std::shared_ptr<Cluster>& value);
            void mul(const std::shared_ptr<Cluster>& value);

            void opposite() override;
            ObjectPtr get_opposite() const override;

            size_t hash() const override;
            ObjectPtr clone() const override;
            std::string to_string() const override;
            std::string to_string_fast() const override;
            std::string to_format(size_t deep, size_t ident) const override;

            const std::vector<ObjectPtr>& get_values() const { return values; }
    };

    class Value {
        private:
            ObjectPtr obj;

            Value(ObjectPtr object)
                : obj(object) {}
        public:
            Value(bool negative = false) 
                : obj(std::make_shared<Cluster>(negative)) {}
            Value(std::string str, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(str, negative)) {}
            Value(ternary_t ternary, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(ternary, negative)) {}
            Value(int_t integer, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(integer, negative)) {}
            template<typename T,
                std::enable_if_t<std::is_arithmetic_v<T> && !std::is_same_v<std::decay_t<T>, int_t>, int> = 0
            >
            Value(T number, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(num_t{static_cast<num_t>(number)}, negative)) {}

            static Value make_builtin(Builtin builtin) { 
                return Value(std::make_shared<ClusterTerminal>(std::make_shared<Builtin>(builtin), false)); 
            }

            inline bool equals(const Value& value) const { return obj->equals(value.obj); }
            inline bool operator==(const Value& value) const { return equals(value); }
            inline bool operator!=(const Value& value) const { return !equals(value); }

            void add(const Value& value);
            inline Value operator+(const Value& value) const {
                Value v = Value(obj->clone());
                v.add(value);
                return v;
            }
            inline Value& operator+=(const Value& value) {
                this->add(value);
                return *this;
            }
            void sub(const Value& value);
            inline Value operator-(const Value& value) const {
                Value v = Value(obj->clone());
                v.sub(value);
                return v;
            }
            inline Value& operator-=(const Value& value) {
                this->sub(value);
                return *this;
            }
            void mul(const Value& value);

            inline size_t hash() const { return obj->hash(); }
            inline std::string to_string() const { return obj->to_string(); }
            inline std::string to_string_fast() const { return obj->to_string_fast(); }
            inline std::string to_format(size_t deep = 1UL) const { return obj->to_format(deep); }

            inline Value clone() const { return Value(obj->clone()); }
            inline void opposite() { obj->opposite(); }

            void push(Value value);
            Value pop();

            inline bool is_low() const { return obj->is_low(); }
            inline bool is_neutral() const { return obj->is_neutral(); }
            inline bool is_high() const { return obj->is_high(); }
            inline ternary_t get_signed() const { return obj->get_signed(); }

            inline bool is_terminal() const { return obj->is_terminal(); }
            std::shared_ptr<Cluster> get_cluster() const;
            std::shared_ptr<ClusterTerminal> get_terminal() const;

            friend std::ostream& operator<<(std::ostream& os, const Value& value) {
                return os << value.to_string();
            }
    };

    struct Function {
        size_t n_locals;

        std::vector<Instruction> code;
        std::vector<std::string> co_names;
        std::vector<Value> co_const;

        Function(size_t n_locals, std::vector<Instruction> code, std::vector<std::string> co_names, std::vector<Value> co_const)
            : n_locals(n_locals), code(std::move(code)), co_names(std::move(co_names)), co_const(std::move(co_const)) {}
        ~Function() = default;

        std::string to_string() const;
    };
}

namespace std {
    template <> 
    struct hash<hoihoi::Value>{
        size_t operator()(const hoihoi::Value& v) const { return v.hash(); }
    };

}