#include "value.hh"
#include "utils.hh"
#include "vm/instruction.hh"

#include <charconv>
#include <random>
#include <execution>
#include <stdexcept>
#include <string>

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

    ClusterTerminal* other_terminal = dynamic_cast<ClusterTerminal*>(other.get());

    if(!other_terminal || (other_terminal->value.index() != value.index())) return false;
    if(holds_alternative<StringPtr>(value))
        return *std::get<StringPtr>(value) == *std::get<StringPtr>(other_terminal->value);

    return value == other_terminal->value;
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
            std::array<char, 64> buffer;

            auto[ptr, ec] = std::to_chars(
                buffer.data(),
                buffer.data() + buffer.size(),
                v,
                std::chars_format::general
            );
            if(ec != errc{})
                return "NaN";

            return std::string(buffer.data(), ptr);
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

    Cluster* other_cluster = dynamic_cast<Cluster*>(other.get());

    if(!other_cluster || (values.size() != other_cluster->values.size())) return false;

    for(const ObjectPtr& o: other_cluster->values) {
        if(this->count(o) != other_cluster->count(o))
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

string Cluster::to_string_fast() const {
    string res = (get_signed() == HOI_TERNARY_LOW)? "-{": "{";

    for(size_t i=0ul; i<values.size(); i++) {
        res += values[i]->to_string();
        if(i < values.size() - 1) res += ", ";
    }

    return res + "}";
}

string Cluster::to_format(size_t depth, size_t indent) const {
    if(empty()) return "{}";
 
    string res = (get_signed() == HOI_TERNARY_LOW)? "-{\n": "{\n";

    vector<ObjectPtr> seen;

    for(const ObjectPtr& o: values) {
        auto it = find_if(seen.begin(), seen.end(), [o](const ObjectPtr& of) { return o->equals(of); });

        if(it == seen.end()) {
            seen.push_back(o);
            res += print_indent(indent + 2UL) + std::to_string(this->count(o)) + " of ";
            if(depth > 1)
                res += o->to_format(depth - 1UL, indent + 2UL) + "\n";
            else
                res += o->to_string() + "\n";
        }
    }

    return res + print_indent(indent) + "}";
}

int64_t Cluster::count(const ObjectPtr& value) const {
    int64_t c = 0;

    for(const ObjectPtr& o: values) {
        if(o->equals(value))
            c += 1;
        if(o->equals(value->get_opposite()))
            c -= 1;
    }

    return c;
}

void Cluster::push(ObjectPtr obj) {
    int64_t c = this->count(obj);

    if(c >= 0)
        this->values.push_back(obj);
    else {
        auto it = std::find_if(values.begin(), values.end(), [obj](const ObjectPtr& o) {
            return obj->equals(o->get_opposite());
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

ObjectPtr Cluster::clone() const {
    vector<ObjectPtr> v;

    for(const ObjectPtr& o: values)
        v.push_back(o->clone());

    return make_shared<Cluster>(v, negative);
}

void Cluster::opposite() {
    negative = !negative;

    for_each(
        execution::unseq,
        values.begin(), 
        values.end(), 
        [](const ObjectPtr& o) { o->opposite(); }
    );
}

ObjectPtr Cluster::get_opposite() const {
    ObjectPtr o = clone();
    o->opposite();
    return o;
}

void Cluster::add(const std::shared_ptr<Cluster>& o) {
    if(empty()) return;

    if(negative == o->negative) {
        for(const ObjectPtr& v: o->values) {
            this->push(v);
        }
    } else {
        for(const ObjectPtr& v: o->values)
            this->push(v->get_opposite());
    }
}

void Cluster::sub(const std::shared_ptr<Cluster>& o) {
    if(empty()) return;

    if(negative != o->negative) {
        for(const ObjectPtr& v: o->values)
            this->push(v);
    } else {
        for(const ObjectPtr& v: o->values)
            this->push(v->get_opposite());
    }
}

void Value::push(Value value) {
    auto cluster = dynamic_cast<Cluster*>(this->obj.get());
    if(cluster && !cluster->empty()) {
        cluster->push(value.obj);
    } else if(cluster && cluster->empty()) {
        this->obj = value.obj;
    } else { // it is a ClusterTerminal
        shared_ptr<Cluster> c = make_shared<Cluster>();
        c->push(this->obj);
        c->push(value.obj);
        this->obj = c;
    }
}

Value Value::pop() {
    if(auto cluster = dynamic_cast<Cluster*>(this->obj.get())) {
        return Value(cluster->pop());
    } else { // it is a ClusterTerminal
        ObjectPtr res = this->obj;
        this->obj = make_shared<Cluster>();
        return Value(res);
    }
}

void Value::add(const Value &value) {
    if(obj->empty()) {
        obj = value.obj;
        return;
    }

    if(auto* m_cluster = dynamic_cast<Cluster*>(obj.get())) {
        if(auto o_cluster = dynamic_pointer_cast<Cluster>(value.obj))
            m_cluster->add(o_cluster);
        else
            m_cluster->push(value.obj);
    } else {
        shared_ptr<Cluster> c = make_shared<Cluster>();
        c->push(obj);
        this->obj = c;

        if(auto o_cluster = dynamic_pointer_cast<Cluster>(value.obj))
            c->add(o_cluster);
        else
            c->push(value.obj);
    }
}

void Value::sub(const Value &value) {
    if(obj->empty()) {
        obj = value.obj->get_opposite();
        return;
    }

    if(auto* m_cluster = dynamic_cast<Cluster*>(obj.get())) {
        if(auto o_cluster = dynamic_pointer_cast<Cluster>(value.obj))
            m_cluster->sub(o_cluster);
        else
            m_cluster->push(value.obj->get_opposite());
    } else {
        shared_ptr<Cluster> c = make_shared<Cluster>();
        c->push(obj);
        this->obj = c;

        if(auto o_cluster = dynamic_pointer_cast<Cluster>(value.obj))
            c->sub(o_cluster);
        else
            c->push(value.obj->get_opposite());
    }
}

std::shared_ptr<ClusterTerminal> Value::get_terminal() const { return dynamic_pointer_cast<ClusterTerminal>(this->obj); }
std::shared_ptr<Cluster> Value::get_cluster() const {
    auto c = dynamic_pointer_cast<Cluster>(this->obj);

    if(nullptr != c.get()) return c;

    c = make_shared<Cluster>();
    c->push(this->obj);

    return c;
}

string Function::to_string() const {
    string res;

    for(size_t i=0UL; i<code.size(); i++) {
        res += code[i].to_string();

        if(i < code.size() - 1) res += "\n";
    }

    return res;
}
