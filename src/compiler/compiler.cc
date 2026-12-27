#include "compiler/compiler.hh"
#include "compiler/ast.hh"
#include "compiler/lexer.hh"
#include "config.h"
#include "value.hh"
#include "vm/instruction.hh"
#include "vm/runtime.hh"
 
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <iostream>
#include <type_traits>
 
using namespace hoihoi;
using namespace std;
 
Compiler::Compiler(const std::string& src) {
    std::istringstream input(src);
 
    Lexer lexer(&input);
    Parser parser(lexer, ast);
 
    if (parser.parse() != 0) {
        ast.clear();
        throw std::runtime_error("Parsing failed");
    }
}

size_t Compiler::compile_expr(const ASTNode &node) {
    if(auto* terminal = dynamic_cast<const ASTTerminal*>(&node))
        return compile_litteral(terminal->value);

    if(auto* unarop = dynamic_cast<const ASTUnarop*>(&node)) {
        size_t n = compile_expr(*unarop->value);

        code.emplace_back(Opcode::UNAROP, static_cast<int32_t>(unarop->op));

        return n + 1UL;
    }

    if(auto* binarop = dynamic_cast<const ASTBinarop*>(&node)) {
        size_t n = compile_expr(*binarop->right) + compile_expr(*binarop->left);

        code.emplace_back(Opcode::BINAROP, static_cast<int32_t>(binarop->op));

        return n + 1UL;
    }

    if(auto* var = dynamic_cast<const ASTVar*>(&node)) {
        code.emplace_back(Opcode::GLOBAL_LOAD, get_co_name(var->name));
        return 1UL;
    }

    if(auto* assign = dynamic_cast<const ASTAssign*>(&node)) {
        size_t n = compile_expr(*assign->value);
        code.emplace_back(Opcode::GLOBAL_STORE, get_co_name(assign->name));
        return n + 1UL;
    }

    if(auto* cluster = dynamic_cast<const ASTCluster*>(&node)) {
        size_t n = 1UL;

        for(size_t i = 0UL; i < cluster->values.size(); i++)
            n += compile_expr(*cluster->values[i].get());
        
        code.emplace_back(Opcode::CLUSTER_BUILD, cluster->values.size());

        return n;
    }

    if(auto* call = dynamic_cast<const ASTCall*>(&node)) {
        size_t n = 1UL;
        
        code.emplace_back(Opcode::GLOBAL_LOAD, get_co_name(call->name));

        for(size_t i=call->args.size() - 1; i != SIZE_MAX; i -= 1)
            n += compile_expr(*call->args[i].get());

        code.emplace_back(Opcode::CALL, static_cast<int32_t>(call->args.size()));
        return n + 1UL;
    }
    
    static_assert(1, "You missing one AST...");
    return 0UL;
}

size_t Compiler::compile_litteral(const ASTTerminal &node) {
    return visit([&](auto&& v) -> size_t {
        using T = decay_t<decltype(v)>;

        if constexpr (is_same_v<T, num_t>) {
            if(Runtime::is_number_range(v)) {
                code.emplace_back(Opcode::CONST_LOAD_NUM, static_cast<int32_t>(v + 5));
                return 1UL;
            }

            uint64_t bin = *((uint64_t*) (&v));

            code.emplace_back(Opcode::CONST_NUM_LOW, static_cast<int32_t>(bin));
            code.emplace_back(Opcode::CONST_NUM_HIGH, static_cast<int32_t>(bin >> 32UL));
            return 2UL;
        } else if constexpr (is_same_v<T, int_t>) {
            code.emplace_back(Opcode::CONST_INT_LOW, static_cast<int32_t>(v));
                
            if(v <= 0x7FFF) return 1UL;

            code.emplace_back(Opcode::CONST_INT_HIGH, static_cast<int32_t>(v >> 32UL));
                
            return 2UL;
        } else if constexpr (is_same_v<T, ternary_t>) {
            code.emplace_back(Opcode::CONST_TERNARY, static_cast<int32_t>(v));
            return 1UL;
        } else if constexpr (is_same_v<T, std::string>) {
            Value constant(v, false);

            code.emplace_back(Opcode::CONST_LOAD, get_co_const(constant));

            return 1UL;
        } else {
            throw runtime_error("Const empty");
        }
    }, node.value);
}
