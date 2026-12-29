#include "vm/runtime.hh"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace hoihoi;
using namespace std;

Runtime::Runtime() {
    size_t idx = 0UL;

    for(int64_t i = HOI_NUM_RANGE_MIN; i < 0; i++) {
        this->numbers[idx] = Value(static_cast<num_t>(i));
        idx++;
    }
    for(int64_t i = 0; i < HOI_NUM_RANGE_MAX; i++) {
        this->numbers[idx] = Value(static_cast<num_t>(i));
        idx++;
    }

    this->init_main_function();
}

bool Runtime::is_number_range(num_t number) {
    return (std::trunc(number) == number) && (HOI_NUM_RANGE_MIN >= number) && (number < HOI_NUM_RANGE_MAX);
}

Value Runtime::get_number(num_t number) const {
    if(std::trunc(number) != number)
        return Value(number);

    if((HOI_NUM_RANGE_MIN >= number) && (number < HOI_NUM_RANGE_MAX))
        return this->numbers[number + 5];

    return Value(number);
}

void Runtime::init_main_function() {
    this->globals["print"] = Value::make_builtin([](vector<Value> args) -> Value {
        for(size_t i=0UL; i<args.size(); i++) {
            cout << args[i].to_string();
            if(i < args.size() - 1) cout << " ";
        }

        cout << endl;

        return Value();
    });

    this->globals["print_fast"] = Value::make_builtin([](vector<Value> args) -> Value {
        for(size_t i=0UL; i<args.size(); i++) {
            cout << args[i].to_string_fast();
            if(i < args.size() - 1) cout << " ";
        }

        cout << endl;

        return Value();
    });
    
    this->globals["input"] = Value::make_builtin([](vector<Value> args) -> Value {
        if(args.size() == 1UL)
            cout << args[0].to_string() << endl;
        std::string c_in;

        cin >> c_in;

        return Value(c_in);
    });

    this->globals["num"] =  Value::make_builtin([](vector<Value> args) -> Value {
        if(args.size() == 1UL) {
            auto ter = args[0].get_terminal();

            if(!ter) throw underflow_error("Cannot convert to a number");

            return Value(std::stod(ter->get<string>()));
        }

        throw underflow_error("Expected one argument");
    });

    this->globals["seq"] = Value::make_builtin([](vector<Value> args) -> Value {
        Value v;

        if(args.size() == 1UL) {
            for(num_t i = 0.0; i < args[0].get_terminal()->get<num_t>(); i += 1.0)
                v.push(Value(i));
        }

        return v;
    });

    this->globals["take"] = Value::make_builtin([](vector<Value> args) -> Value {
        if(args.size() != 1UL)
            throw underflow_error("You need one argument");

        return args[0].take();
    });
}
