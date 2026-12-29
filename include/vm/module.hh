#pragma once

#include "value.hh"
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "runtime.hh"

namespace hoihoi {
    struct Frame {
        std::vector<Value> locals;
        FunctionPtr code;
        size_t pc;

        inline Instruction& current() { return code->code[pc]; }

        Frame(FunctionPtr code)
            : code(code), pc(0UL) { locals.resize(code->n_locals); }
        Frame(FunctionPtr code, std::vector<Value> args)
            : code(code), pc(0UL) {
                locals.resize(code->n_locals);
                for(size_t i=0UL; i<args.size(); i++)
                    locals[i] = args[i];
            }
        ~Frame() = default;
    };

    class Module {
        private:
            std::string name;
            size_t max_callstack;

            std::unordered_map<std::string, Value> globals;
            std::vector<Frame> callstack;

            std::vector<Value> stack;

            void unarop(Unarop op, Value&& dst);
            void binarop(Binarop op, Value&& dst, const Value& other);
        public:
            Module(std::string name = HOI_MODULE_MAIN, size_t max_callstack = HOI_MAX_CALLSTACK)
                : name(std::move(name)), max_callstack(max_callstack) {}
            ~Module() = default;

            static Runtime runtime;

            Value get_global(const std::string& name) {
                if(globals.count(name) > 0UL) return globals.at(name);
                return Module::runtime[name];
            }

            inline Frame& current() noexcept { return callstack.back(); }
            inline Frame& call(FunctionPtr code, std::vector<Value> args) {
                if(callstack.size() >= max_callstack) 
                    throw std::overflow_error("Stack overflow: you are limited to " + std::to_string(max_callstack) + " calls");
                return callstack.emplace_back(code, args); 
            }
            inline Frame& callback() { callstack.pop_back(); return callstack.back(); }

            void push(const Value& value) { stack.push_back(value); }
            void push(Value&& value) { stack.push_back(std::move(value)); }
            Value pop() noexcept {
                Value v = stack.back();
                stack.pop_back();
                return v;
            }

            status_t execute(const FunctionPtr& code);
            status_t execute(const std::string& source_code);
    };
}
