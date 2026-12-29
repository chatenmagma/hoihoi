#include "compiler/compiler.hh"
#include "compiler/lexer.hh"
#include "value.hh"
#include "vm/runtime.hh"
 
#include <sstream>
 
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

    symbols.emplace_back(TableSymbol());
}

size_t Compiler::compile_expr(const ASTNode &node, vector<Instruction>& code, size_t scope) {
    if(auto* terminal = dynamic_cast<const ASTTerminal*>(&node))
        return compile_literal(terminal->value, code, scope);

    if(auto* unarop = dynamic_cast<const ASTUnarop*>(&node)) {
        size_t n = compile_expr(*unarop->value, code, scope);

        code.emplace_back(Opcode::UNAROP, static_cast<int32_t>(unarop->op));

        return n + 1UL;
    }

    if(auto* binarop = dynamic_cast<const ASTBinarop*>(&node)) {
        size_t n = compile_expr(*binarop->left, code, scope) + compile_expr(*binarop->right, code, scope);

        code.emplace_back(Opcode::BINAROP, static_cast<int32_t>(binarop->op));

        return n + 1UL;
    }

    if(auto* var = dynamic_cast<const ASTVar*>(&node)) {
        code.emplace_back(symbols[scope].get_instruction(var->name, true));
     
        return 1UL;
    }

    if(auto* assign = dynamic_cast<const ASTAssign*>(&node)) {
        size_t n = compile_expr(*assign->value, code, scope);

        if(scope == 0UL) {
            code.emplace_back(Opcode::GLOBAL_STORE, symbols[scope].get_name(assign->name));
        } else {
            code.emplace_back(Opcode::LOCAL_STORE, symbols[scope].get_local(assign->name));
        }
        
        return n + 1UL;
    }

    if(auto* cluster = dynamic_cast<const ASTCluster*>(&node)) {
        size_t n = 1UL;

        for(size_t i = 0UL; i < cluster->values.size(); i++)
            n += compile_expr(*cluster->values[i].get(), code, scope);
        
        code.emplace_back(Opcode::CLUSTER_BUILD,  cluster->negative? -cluster->values.size(): cluster->values.size());

        return n;
    }

    if(auto* call = dynamic_cast<const ASTCall*>(&node)) {
        size_t n = 1UL;

        for(size_t i=call->args.size() - 1; i != SIZE_MAX; i -= 1)
            n += compile_expr(*call->args[i].get(), code, scope);

        code.emplace_back(symbols[scope].get_instruction(call->name, true));

        code.emplace_back(Opcode::CALL, static_cast<int32_t>(call->args.size()));
        return n + 1UL;
    }

    if(auto* if_stmt = dynamic_cast<const ASTIf*>(&node))
        return compile_if(*if_stmt, code, scope);

    if(auto* while_stmt = dynamic_cast<const ASTWhile*>(&node))
        return compile_while(*while_stmt, code, scope);

    if(auto* def = dynamic_cast<const ASTDef*>(&node))
        return compiler_def(*def, code, scope);

    if(auto* ret = dynamic_cast<const ASTReturn*>(&node)) {
        if(!ret->value) {
            code.emplace_back(Opcode::CLUSTER_BUILD);
            code.emplace_back(Opcode::RETURN);
            return 2UL;
        }
        size_t n = compile_expr(*ret->value, code, scope);
        code.emplace_back(Opcode::RETURN);
        return n + 1UL;
    }
    
    static_assert(1, "You are missing an AST node...");
    return 0UL;
}

size_t Compiler::compile_literal(const ASTTerminal &node, vector<Instruction>& code, size_t scope) {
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

            code.emplace_back(Opcode::CONST_LOAD, symbols[scope].get_const(constant));

            return 1UL;
        } else {
            throw runtime_error("Empty constant");
        }
    }, node.value);
}

size_t Compiler::compile_if(const ASTIf &node, vector<Instruction>& code, size_t scope) {
    size_t n = compile_expr(*node.condition, code, scope);

    size_t idx_jmp_else = code.size();
    code.emplace_back(Opcode::JMP_IF_HIGH);

    size_t sz_else = 1UL;

    for (const auto& o : node.else_branch)
        sz_else += compile_expr(*o.get(), code, scope);

    size_t idx_jmp_abs = code.size();
    code.emplace_back(Opcode::JMP_ABS);

    code[idx_jmp_else].operand = sz_else;

    size_t sz_then = 0UL;

    for (const auto& o : node.then_branch)
        sz_then += compile_expr(*o, code, scope);

    code[idx_jmp_abs].operand = sz_then;

    return n + sz_else + sz_then + 1;
}

size_t Compiler::compile_while(const ASTWhile &node, vector<Instruction>& code, size_t scope) {
    size_t sz_condition = compile_expr(*node.condition, code, scope);

    code.emplace_back(Opcode::JMP_IF_HIGH, 1UL);

    size_t idx_jmp_abs = code.size();
    code.emplace_back(Opcode::JMP_ABS);

    size_t n = 0UL;

    for (const auto& o : node.body)
        n += compile_expr(*o, code, scope);

    code.emplace_back(
        Opcode::JMP_ABS,
        -static_cast<int32_t>(n) -
        static_cast<int32_t>(sz_condition) - 3
    );

    code[idx_jmp_abs].operand = static_cast<int32_t>(n) + 1;

    return sz_condition + n + 3;
}

size_t Compiler::compiler_def(const ASTDef &node, vector<Instruction>& code, size_t scope) {
    std::vector<Instruction> n_code;


    symbols.emplace_back(TableSymbol(node.args));

    for(const auto& o: node.body)
        compile_expr(*o, n_code, scope + 1UL);
    if(n_code.back().opcode != Opcode::RETURN) {
        n_code.emplace_back(Opcode::CLUSTER_BUILD, 0UL);
        n_code.emplace_back(Opcode::RETURN);
    }
    
    //Compiler c = Compiler(node.body, node.args);
    code.emplace_back(Opcode::CONST_LOAD, symbols[scope].get_const(Value(
        make_shared<Function>(
            symbols[scope + 1UL].co_local.size(),
            n_code,
            symbols[scope + 1UL].co_names,
            symbols[scope + 1UL].co_consts
        )))
    );
    symbols.pop_back();
    code.emplace_back(Opcode::CONST_LOAD, symbols[scope].get_const(Value(node.name)));
    code.emplace_back(Opcode::FUNCTION_BUILD);

    return 3UL;
}
