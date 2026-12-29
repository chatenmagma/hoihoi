#include "compiler/compiler.hh"
#include "vm/module.hh"

#include <cstring>
#include <exception>
#include <iostream>

using namespace std;
using namespace hoihoi;

Runtime Module::runtime = Runtime();

status_t Module::execute(const std::string& source_code) {
    FunctionPtr code;

    try {
        code = Compiler::compile(source_code);
    } catch(const exception& e) {
        cerr << "Error from module `" + name + "`: " << e.what() << endl;
        return HOI_ERR;
    }

    return execute(Compiler::compile(source_code));
}

void Module::unarop(Unarop op, Value&& dst) {
    switch(op) {
        case Unarop::OPPOSITE:
            dst.opposite();
            push(dst);
        break;
    }
}

void Module::binarop(Binarop op, Value&& dst, const Value& other) {
    switch(op) {
        case Binarop::ADD:
            dst.add(other);
            push(dst);
        break;
        case Binarop::SUB:
            dst.sub(other);
            push(dst);
        break;
    }
}

status_t Module::execute(const FunctionPtr& code) {
    this->call(code, {});

    for(;;) {
        Instruction& inst = callstack.back().current();

        switch(inst.opcode) {
            case Opcode::NOPE:break;

            case Opcode::UNAROP:
                switch(static_cast<Unarop>(inst.operand)) {
                    case Unarop::POP:
                        push(pop().pop());
                    break;
                    default:
                        unarop(static_cast<Unarop>(inst.operand), pop().clone()); 
                }
            break;
            case Opcode::BINAROP:
                switch(static_cast<Binarop>(inst.operand)) {
                    case Binarop::EQ:
                        if(pop().equals(pop()))
                            push(Value(HOI_TERNARY_HIGH));
                        else
                            push(Value(HOI_TERNARY_LOW));                            
                    break;
                    case Binarop::NE:
                        if(!pop().equals(pop()))
                            push(Value(HOI_TERNARY_HIGH));
                        else
                            push(Value(HOI_TERNARY_LOW));                            
                    break;
                    case Binarop::IS:
                        if(pop().get_signed() == pop().get_signed())
                            push(Value(HOI_TERNARY_HIGH));
                        else
                            push(Value(HOI_TERNARY_LOW));
                    break;
                    default: 
                        binarop(static_cast<Binarop>(inst.operand), pop().clone(), pop()); break;
                }
            break;

            case Opcode::JMP_ABS: callstack.back().pc += inst.operand; break;
            case Opcode::JMP_IF_HIGH: if(pop().is_high()) callstack.back().pc += inst.operand; break;

            case Opcode::GLOBAL_LOAD:
                try {
                    push( get_global(callstack.back().code->co_names[inst.operand]));
                } catch(exception& e) {
                    cerr << "Error from module " + name + ": unknown global name `" + callstack.back().code->co_names[inst.operand] + "`" << endl;
                    return HOI_ERR;
                }
            break;
            case Opcode::GLOBAL_STORE:
                globals[callstack.back().code->co_names[inst.operand]] = pop();
            break;
            case Opcode::LOCAL_LOAD:
                push(callstack.back().locals[inst.operand]);
            break;
            case Opcode::LOCAL_STORE:
                callstack.back().locals[inst.operand] = pop();
            break;

            case Opcode::CONST_LOAD: push(callstack.back().code->co_const[inst.operand]); break;
            case Opcode::CONST_LOAD_NUM: push(Module::runtime.get_number_from_idx(static_cast<size_t>(inst.operand))); break;
            case Opcode::CONST_TERNARY: push(Value(static_cast<ternary_t>(inst.operand))); break;
            case Opcode::CONST_NUM_LOW: {
                Instruction& nInst = callstack.back().code->code[callstack.back().pc + 1UL];

                uint64_t bits = (static_cast<uint64_t>(nInst.operand) << 32) | static_cast<uint32_t>(inst.operand);
                num_t d;
                memcpy(&d, &bits, sizeof(d));
                push(Value(d));

                callstack.back().pc += 1UL;
            } break;
            case Opcode::CONST_NUM_HIGH:
                cerr << "Unexpected instruction CONST_NUM_HIGH" << endl;
                return HOI_ERR;
            break;
            case Opcode::CONST_INT_LOW: {
                Instruction& nInst = callstack.back().code->code[callstack.back().pc + 1UL];
                uint64_t bits = ((Opcode::CONST_INT_HIGH == nInst.opcode)?
                    (static_cast<uint64_t>(nInst.operand) << 32): 0UL) | static_cast<uint32_t>(inst.operand);

                if(Opcode::CONST_INT_HIGH == nInst.opcode)
                    callstack.back().pc += 1UL;

                push(Value(int_t{static_cast<int_t>(bits)}));
            } break;
            case Opcode::CONST_INT_HIGH:
                cerr << "Unexpected instruction CONST_INT_HIGH" << endl;
                return HOI_ERR;
            break;

            case Opcode::CLUSTER_BUILD: {
                Value tmp = Value();
                
                for(size_t i=0UL; i<std::abs(inst.operand); i++) {
                    tmp.push(pop());
                }

                push(tmp);
            } break;
            case Opcode::FUNCTION_BUILD: {
                auto str = pop().to_string();
                globals[str] = pop();
            } break;

            case Opcode::CALL: {
                try {
                    auto term = pop().get_terminal();
                
                vector<Value> args;

                for(int32_t i=0UL; i < inst.operand; i++)
                    args.push_back(pop());

                if(term->is<Builtin>()) {
                    try {
                        push(term->get<Builtin>()(args));
                    } catch(const exception& e) {
                        cerr << "Error from module " + name + ": The value is not a function\n" << e.what() << endl;
                        return HOI_ERR;
                    }
                } else if(term->is<Function>()) {
                    try {
                        call(term->get<FunctionPtr>(), args);
                        callstack.back().pc -= 1UL;
                    } catch(const exception& e) {
                        cerr << "Error from module " + name + ": The value is not a function\n" << e.what() << endl;
                        return HOI_ERR;
                    }
                } else {
                    cerr << "Error from module " + name + ": The value is not a function" << endl;
                    return HOI_ERR;
                }
                }  catch(const exception& e) {
                cerr << "Error from module " + name + ": The value is not a function\n" << e.what() << endl;
                    return HOI_ERR;
                }
            } break;

            case Opcode::RETURN: { callback(); } break;

            case Opcode::HALT: return static_cast<status_t>(inst.operand);
        }
        callstack.back().pc += 1UL;
    }
    
    return HOI_ERR;
}
