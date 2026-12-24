#pragma once

#include "config.h"
#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <variant>
#include <vector>

namespace hoihoi {
    class Object;

    using ObjectPtr = std::shared_ptr<Object>;

    class Object {
        protected:
            bool negative;

            virtual size_t size() const = 0;
        public:
            Object(bool negative)
                : negative(negative) {}
            virtual ~Object() = default;

            virtual bool equals(const ObjectPtr& other) const = 0;
            virtual bool equals_inside(const ObjectPtr& other) const = 0;

            virtual size_t hash() const = 0;
            virtual ObjectPtr clone() const = 0;

            virtual std::string to_string() const = 0;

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
        StringPtr
    >;

    class ClusterTerminal final: public Object {
        private:
            ClusterTerminalValue value;
            size_t size() const override { return 1UL; }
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
            ~ClusterTerminal() override {}

            bool equals(const ObjectPtr& other) const override;
            bool equals_inside(const ObjectPtr& other) const override;

            template<typename T>
            T& get() {
                if constexpr (std::is_same_v<T, std::string>) {
                    return *std::get<StringPtr>(value);
                }
                return std::get<T>(value);
            }
            inline ClusterTerminalValue& get_value() noexcept { return value; }
            template<typename T>
            const T& get() const {
                if constexpr (std::is_same_v<T, std::string>) {
                    return *std::get<StringPtr>(value);
                }
                return std::get<T>(value);
            }
            inline const ClusterTerminalValue& get_value() const noexcept { return value; }

            template<typename T>
            bool is() const {
                if constexpr (std::is_same_v<T, std::string>)
                    return std::holds_alternative<StringPtr>(value);
                return std::holds_alternative<T>(value);
            }

            size_t hash() const override;
            ObjectPtr clone() const override { return std::make_shared<ClusterTerminal>(value, negative); }
            std::string to_string() const override;
    };

    struct ObjectPtrHash {
        size_t operator()(const ObjectPtr& o) const {
            return o? o->hash(): 0UL;
        }
    };

    class Cluster final: public Object {
        private:
            std::vector<ObjectPtr> values;
            size_t size() const override { return values.size(); }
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

            void push(ObjectPtr obj);
            ObjectPtr pop();

            size_t hash() const override;
            ObjectPtr clone() const override { return std::make_shared<Cluster>(values, negative); }
            std::string to_string() const override;
    };

    class Value {
        private:
            ObjectPtr obj;

            Value(ObjectPtr object)
                : obj(object) {}
        public:
            Value(bool negative = false) 
                : obj(std::make_shared<ClusterTerminal>(negative)) {}
            Value(ternary_t ternary, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(ternary, negative)) {}
            Value(int_t integer, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(integer, negative)) {}
            template<typename T,
                std::enable_if_t<std::is_arithmetic_v<T> && !std::is_same_v<std::decay_t<T>, int_t>, int> = 0
            >
            Value(T number, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(num_t{static_cast<num_t>(number)}, negative)) {}
            Value(std::string str, bool negative = false)
                : obj(std::make_shared<ClusterTerminal>(str, negative)) {}

            inline bool equals(const Value& value) const { return obj->equals(value.obj); }
            inline bool operator==(const Value& value) const { return equals(value); }
            inline bool operator!=(const Value& value) const { return !equals(value); }

            inline size_t hash() const { return obj->hash(); }
            inline std::string to_string() const { return obj->to_string(); }

            void push(Value value);
            Value pop();

            inline bool is_low() const { return obj->is_low(); }
            inline bool is_neutral() const { return obj->is_neutral(); }
            inline bool is_high() const { return obj->is_high(); }
            inline ternary_t get_signed() const { return obj->get_signed(); }

            friend std::ostream& operator<<(std::ostream& os, const Value& value) {
                return os << value.to_string();
            }
    };
}

namespace std {

    template <> 
    struct hash<hoihoi::Value>{
        size_t operator()(const hoihoi::Value& v) const { return v.hash(); }
    };

}