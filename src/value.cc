#include "value.hh"
#include "config.h"
#include <algorithm>
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <type_traits>
#include <vector>

using namespace std;
using namespace hoihoi;

const char* hoi_ternary_get_char(hoi_ternary_t ternary) {
    switch(ternary) {
        case HOI_TERNARY_LOW:
            return "Low";
        case HOI_TERNARY_NEUTRAL:
            return "Neutral";
        case HOI_TERNARY_HIGH:
            return "High";
    }

    return "";
}

bool ClusterTerminal::equals(const ObjectPtr &other) const {
    return (other->get_signed() == get_signed()) && equals_inside(other);
}

bool ClusterTerminal::equals_inside(const ObjectPtr &other) const {
    if(this == other.get()) return true;

    ClusterTerminal* tother = dynamic_cast<ClusterTerminal*>(other.get());

    if(!tother || (tother->value.index() != value.index())) return false;
    if(holds_alternative<StringPtr>(value))
        return *std::get<StringPtr>(value) == *std::get<StringPtr>(tother->value);

    return value == tother->value;
}


string ClusterTerminal::to_string() const {
    return ((get_signed() == HOI_TERNARY_LOW)? "-|": "") + visit([](auto&& v) -> string {
        using T = decay_t<decltype(v)>;

        if constexpr (is_same_v<T, StringPtr>) {
            return *v;
        } else if constexpr (is_same_v<T, ternary_t>) {
            return hoi_ternary_get_char(static_cast<hoi_ternary_t>(v));
        } else if constexpr (is_same_v<T, int_t>) {
            return std::to_string(v);
        } else if constexpr (is_same_v<T, num_t>) {
            return std::to_string(v);
        }

        return "None";
    }, value) + ((get_signed() == HOI_TERNARY_LOW)? "|": "");
}

size_t ClusterTerminal::hash() const {
    size_t seed = std::hash<bool>{}(negative);

    return visit([seed](auto&& v) -> size_t {
        using T = decay_t<decltype(v)>;

        if constexpr (is_same_v<T, StringPtr>) {
            return seed ^ std::hash<string>{}(*v) + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
        }

        return seed ^ std::hash<T>{}(v) + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    }, value);
}

bool Cluster::equals(const ObjectPtr &other) const {
    return (get_signed() == other->get_signed()) && equals_inside(other);
}

bool Cluster::equals_inside(const ObjectPtr &other) const {
    if(this == other.get()) return true;

    Cluster* cother = dynamic_cast<Cluster*>(other.get());

    if(!cother || (values.size() != cother->values.size())) return false;

    for(const ObjectPtr& o: cother->values) {
        if(this->count(o) != cother->count(o))
            return false;
    }

    return true;
}

size_t Cluster::hash() const {
    size_t seed = std::hash<bool>{}(negative);

    for(const ObjectPtr& o: values) {
        seed ^= o->hash() + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    }

    return seed;
}

string Cluster::to_string() const {
    string res = (get_signed() == HOI_TERNARY_LOW)? "-{": "{";

    vector<ObjectPtr> tmp = values;
    
    static thread_local mt19937 gen{ random_device{}() };
    
    std::shuffle(tmp.begin(), tmp.end(), gen);

    for(size_t i=0ul; i<tmp.size(); i++) {
        res += tmp[i]->to_string();
        if(i < tmp.size() - 1) res += ", ";
    }

    return res + "}";
}

int64_t Cluster::count(const ObjectPtr& value) const {
    int64_t c = 0;

    for(const ObjectPtr& o: values) {
        if(o->equals_inside(value))
            c += (o->get_signed() == value->get_signed())? 1: -1;
    }

    return c;
}

void Cluster::push(ObjectPtr obj) {
    int64_t c = this->count(obj);

    if(c >= 0)
        this->values.push_back(obj);
    else {
        auto it = std::find_if(values.begin(), values.end(), [obj](const ObjectPtr& o) {
            return obj->equals_inside(o);
        });
        *it = std::move(values.back());
        values.pop_back();
    }
}

ObjectPtr Cluster::pop() {
    static thread_local mt19937 gen{ random_device{}() };
    
    uniform_int_distribution<size_t> dist(0, values.size() - 1);
    size_t pos = dist(gen);

    ObjectPtr o = std::move(values[pos]);
    values[pos] = std::move(values.back());
    values.pop_back();

    return o;
}

void Value::push(Value value) {
    if(auto cluster = dynamic_cast<Cluster*>(this->obj.get())) {
        cluster->push(value.obj);
    } else { // it is a clusterTerminal
        shared_ptr<Cluster> c = make_shared<Cluster>();
        c->push(this->obj);
        c->push(value.obj);
        this->obj = c;
    }
}

Value Value::pop() {
    if(auto cluster = dynamic_cast<Cluster*>(this->obj.get())) {
        return Value(cluster->pop());
    } else { // it is a clusterTerminal
        ObjectPtr res = this->obj;
        this->obj = make_shared<Cluster>();
        return Value(res);
    }
}
