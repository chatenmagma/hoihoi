#pragma once

#include "ast.hh"
#include "value.hh"
#include <algorithm>

namespace hoihoi {
    struct TableSymbol {
        std::vector<std::string> co_names;
        std::vector<Value> co_consts;
        std::vector<std::string> co_local;

        bool contain_local(const std::string& name) const {
            auto it = std::find(co_local.begin(), co_local.end(), name);

            return it != co_local.end();
        }

        size_t get_name(const std::string& name) {
            auto it = std::find(co_names.begin(), co_names.end(), name);

            if(it != co_names.end()) return std::distance(co_names.begin(), it);
            co_names.push_back(name);
            return co_names.size() - 1UL;
        }

        size_t get_const(const Value& value) {
            auto it = std::find(co_consts.begin(), co_consts.end(), value);

            if(it != co_consts.end()) return std::distance(co_consts.begin(), it);
            co_consts.push_back(value);
            return co_consts.size() - 1UL;
        }

        size_t get_local(const std::string& name) {
            auto it = std::find(co_local.begin(), co_local.end(), name);
            
            if(it != co_local.end()) return std::distance(co_local.begin(), it);
            co_local.push_back(name);
            
            return co_local.size() - 1UL;
        }

        Instruction get_instruction(const std::string& name, bool load) {
            if(contain_local(name)) {
                return Instruction(load? Opcode::LOCAL_LOAD: Opcode::LOCAL_STORE, get_local(name));
            }

            return Instruction(load? Opcode::GLOBAL_LOAD: Opcode::GLOBAL_STORE, get_name(name));
        }

        TableSymbol() {}
        TableSymbol(std::vector<std::string> args) {
            for(const std::string& str: args) get_local(str);
        }
        ~TableSymbol() = default;
    };

    class Compiler {
        private:
            std::vector<std::unique_ptr<ASTNode>> ast;
            std::vector<TableSymbol> symbols;

            std::vector<Instruction> code;

            size_t compile_expr(const ASTNode& node, std::vector<Instruction>& code, size_t scope);

            size_t compile_literal(const ASTTerminal& node, std::vector<Instruction>& code, size_t scope);
            size_t compile_if(const ASTIf& node, std::vector<Instruction>& code, size_t scope);
            size_t compile_while(const ASTWhile& node, std::vector<Instruction>& code, size_t scope);
            size_t compiler_def(const ASTDef& node, std::vector<Instruction>& code, size_t scope);
        public:
            Compiler(const std::string& source_code);
            Compiler(std::vector<std::unique_ptr<ASTNode>> ast, const std::vector<std::string>& args_name)
                : ast(std::move(ast)) {
                    this->symbols.emplace_back(TableSymbol(args_name));
                }

            static FunctionPtr compile(const std::string& source_code) {
                Compiler c = Compiler(source_code);
                return c.compile_main();
            }

            FunctionPtr compile_function(size_t scope) {
                for(const auto& o: ast)
                    compile_expr(*o.get(), code, 0UL);
                if(code.back().opcode != Opcode::RETURN)
                    code.emplace_back(Opcode::RETURN);
                return std::make_shared<Function>(symbols[scope].co_local.size(), code, symbols[scope].co_names, symbols[scope].co_consts); 
            }

            FunctionPtr compile_main() {
                for(const auto& o: ast)
                    compile_expr(*o.get(), code, 0UL);
                code.emplace_back(Opcode::HALT, 0);
                return std::make_shared<Function>(symbols[0].co_local.size(), code, symbols[0].co_names, symbols[0].co_consts); 
            }

            const std::vector<std::unique_ptr<ASTNode>>& getAST() const {
                return ast;
            }
    };

}