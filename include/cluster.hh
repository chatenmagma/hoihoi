#pragma once

#include "object.hh"

namespace hoihoi {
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
             * @brief Count the occurrences of a value inside the cluster
             * @param value the value to look for
             * @return int64_t the number of occurrences of the value; it is negative if the cluster holds its opposite.
             */
            int64_t count(const ObjectPtr& value) const;

            size_t size() const override { return values.size(); }

            void push(ObjectPtr obj);
            ObjectPtr pop();
            ObjectPtr take() const;

            void add(const std::shared_ptr<Cluster>& value);
            void sub(const std::shared_ptr<Cluster>& value);
            void mul(const std::shared_ptr<Cluster>& value);

            void opposite() override;
            ObjectPtr get_opposite() const override;

            size_t hash() const override;
            ObjectPtr clone() const override;
            std::string to_string() const override;
            std::string to_string_fast() const override;
            std::string to_format(size_t depth, size_t indent) const override;

            const std::vector<ObjectPtr>& get_values() const { return values; }
    };
}
