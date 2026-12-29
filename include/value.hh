#pragma once

#include "vm/instruction.hh"
#include "terminal.hh"
#include "cluster.hh"

#include <vector>

namespace hoihoi {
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
            Value(ternary_t ternary)
                : obj(std::make_shared<ClusterTerminal>(ternary)) {}
            Value(int_t integer, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(integer, negative)) {}
            template<typename T,
                std::enable_if_t<std::is_arithmetic_v<T> && !std::is_same_v<std::decay_t<T>, int_t>, int> = 0
            >
            Value(T number, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(num_t{static_cast<num_t>(number)}, negative)) {}
            Value(FunctionPtr function, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(function, negative)) {}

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
            inline std::string to_format(size_t depth = 1UL) const { return obj->to_format(depth); }

            inline Value clone() const { return Value(obj->clone()); }
            inline void opposite() { obj->opposite(); }

            void push(Value value);
            Value pop();

            Value take() const;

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