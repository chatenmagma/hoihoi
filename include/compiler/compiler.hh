#pragma once

#include "ast.hh"
#include "value.hh"
#include "vm/instruction.hh"
#include <algorithm>
#include <iterator>
#include <memory>
#include <set>
#include <vector>
#include <string>

namespace hoihoi {

    class Compiler {
        private:
            std::vector<std::unique_ptr<ASTNode>> ast;

            std::vector<Instruction> code;
            std::vector<std::string> co_names;
            std::vector<Value> co_const;

            std::set<std::string> name_local;

            size_t compile_expr(const ASTNode& node);

            size_t compile_cluster(const ASTCluster& node, bool root = true);
            size_t compile_litteral(const ASTTerminal& node);
            size_t compile_if(const ASTIf& node);
            size_t compile_while(const ASTWhile& node);

            size_t get_co_const(const Value& value) {
                auto it = std::find(co_const.begin(), co_const.end(), value);
                if(it != co_const.end()) return std::distance(co_const.begin(), it);
                co_const.emplace_back(value);
                return co_const.size() - 1UL;
            }

            size_t get_co_name(const std::string& name) {
                auto it = std::find(co_names.begin(), co_names.end(), name);

                if(it != co_names.end()) return std::distance(co_names.begin(), it);
                co_names.emplace_back(name);
                return co_names.size() - 1UL;
            }
            size_t get_local_name(const std::string& name) {
                auto it = std::find(co_names.begin(), co_names.end(), name);

                if(it != co_names.end()) return std::distance(co_names.begin(), it);
                co_names.emplace_back(name);
                return co_names.size() - 1UL;
            }
        public:
            Compiler(const std::string& source_code);

            static FunctionPtr compile(const std::string& source_code) {
                Compiler c = Compiler(source_code);
                return c.compile_main();
            }

            static FunctionPtr compile_for_function(const std::string& source_code) {
                Compiler c = Compiler(source_code);
                return c.compile_function();
            }

            FunctionPtr compile_function() {
                for(const auto& o: ast)
                    compile_expr(*o.get());
                return std::make_shared<Function>(name_local.size(), code, co_names, co_const); 
            }
            FunctionPtr compile_main() {
                for(const auto& o: ast)
                    compile_expr(*o.get());
                code.emplace_back(Opcode::HALT, 0);
                return std::make_shared<Function>(name_local.size(), code, co_names, co_const); 
            }

            const std::vector<std::unique_ptr<ASTNode>>& getAST() const {
                return ast;
            }
    };

}