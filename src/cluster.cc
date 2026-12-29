#include "cluster.hh"
#include "utils.hh"

#include <random>
#include <execution>

using namespace hoihoi;
using namespace std;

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

ObjectPtr Cluster::take() const {
    static thread_local mt19937 gen{ random_device{}() };
    
    uniform_int_distribution<size_t> dist(0, values.size() - 1);
    size_t pos = dist(gen);

    return values[pos];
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
