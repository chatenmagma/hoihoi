#include "compiler/ast.hh"
#include "compiler/compiler.hh"
#include "config.h"
#include "value.hh"
#include "vm/instruction.hh"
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
    Frame& f = this->call(code);

    for(;;) {
        Instruction& inst = f.current();

        switch(inst.opcode) {
            case Opcode::NOPE:break;

            case Opcode::UNAROP:
                switch(static_cast<Unarop>(inst.operande)) {
                    case Unarop::POP:
                        push(pop().pop());
                    break;
                    default:
                        unarop(static_cast<Unarop>(inst.operande), pop().clone()); 
                }
            break;
            case Opcode::BINAROP:
                switch(static_cast<Binarop>(inst.operande)) {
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
                    default: 
                        binarop(static_cast<Binarop>(inst.operande), pop().clone(), pop()); break;
                }
            break;

            case Opcode::JMP_ABS: f.pc += inst.operande; break;
            case Opcode::JMP_IF_HIGH: if(pop().is_high()) f.pc += inst.operande; break;

            case Opcode::GLOBAL_LOAD:
                try {
                    push( get_global(f.code->co_names[inst.operande]));
                } catch(exception& e) {
                    cerr << "Error from module " + name + ": unknown global name `" + f.code->co_names[inst.operande] + "`" << endl;
                    return HOI_ERR;
                }
            break;
            case Opcode::GLOBAL_STORE:
                globals[f.code->co_names[inst.operande]] = pop();
            break;
            case Opcode::LOCAL_LOAD:
                push(f.locals[inst.operande]);
            break;
            case Opcode::LOCAL_STORE:
                f.locals[inst.operande] = pop();
            break;

            case Opcode::CONST_LOAD: push(f.code->co_const[inst.operande]); break;
            case Opcode::CONST_LOAD_NUM: push(Module::runtime.get_number_from_idx(static_cast<size_t>(inst.operande))); break;
            case Opcode::CONST_NUM_LOW: {
                Instruction& nInst = f.code->code[f.pc + 1UL];

                uint64_t bits = (static_cast<uint64_t>(nInst.operande) << 32) | static_cast<uint32_t>(inst.operande);
                num_t d;
                memcpy(&d, &bits, sizeof(d));
                push(Value(d));

                f.pc += 1UL;
            } break;
            case Opcode::CONST_NUM_HIGH:
                cerr << "Error instruction CONST_NUM_HIGH" << endl;
                return HOI_ERR;
            break;
            case Opcode::CONST_INT_LOW: {
                Instruction& nInst = f.code->code[f.pc + 1UL];
                uint64_t bits = ((Opcode::CONST_INT_HIGH == nInst.opcode)?
                    (static_cast<uint64_t>(nInst.operande) << 32): 0UL) | static_cast<uint32_t>(inst.operande);

                if(Opcode::CONST_INT_HIGH == nInst.opcode)
                    f.pc += 1UL;

                push(Value(int_t{static_cast<int_t>(bits)}));
            } break;
            case Opcode::CONST_INT_HIGH:
                cerr << "Error instruction CONST_INT_HIGH" << endl;
                return HOI_ERR;
            break;

            case Opcode::CLUSTER_BUILD: {
                Value tmp = Value();
                
                for(size_t i=0UL; i<inst.operande; i++) {
                    tmp.push(pop());
                }

                push(tmp);
            } break;
            case Opcode::FUNCTION_BUILD: {
                globals[pop().to_string()] = pop();
            } break;

            case Opcode::CALL: {
                vector<Value> args;

                for(int32_t i=0UL; i < inst.operande; i++)
                    args.push_back(pop());

                auto term = pop().get_terminal();

                try {
                    const auto& f = term->get<Builtin>();

                    try {
                        push(f(args));
                    } catch(const exception& e) {
                        cerr << "Error from module " + name + ": The value is not a function\n" << e.what() << endl;
                        return HOI_ERR;
                    }
                } catch(exception& e) {
                    cerr << "Error from module " + name + ": The value is not a function " << endl;
                    return HOI_ERR;
                }

                
            } break;

            case Opcode::HALT: return static_cast<status_t>(inst.operande);
        }

        f.pc += 1UL;
    }
    
    return HOI_ERR;
}
