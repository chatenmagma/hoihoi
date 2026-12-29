#include "value.hh"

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

Value Value::take() const {
    if(obj->is_terminal())
        return Value(obj);
    return static_cast<Cluster*>(obj.get())->take();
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

std::shared_ptr<ClusterTerminal> Value::get_terminal() const {
    if(obj->is_terminal())
        return dynamic_pointer_cast<ClusterTerminal>(this->obj);
    throw runtime_error("Value does not contain a ClusterTerminal");
}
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
