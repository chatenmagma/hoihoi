#pragma once

#include "vm/instruction.hh"
#include "config.h"
#include <memory>
#include <unordered_map>
#include <variant>
#include <vector>

namespace hoihoi {
    struct ASTNode {
        virtual ~ASTNode() = default;
    };

    class ASTPrinter {
        private:
            static std::string to_string_node(const ASTNode& expr, size_t indent = 0UL);
        public:
            static std::string to_string(const std::vector<std::unique_ptr<ASTNode>>& programAST, size_t indent = 0UL) {
                std::string res;
                for(size_t i=0UL; i<programAST.size(); i++) {
                    res += ASTPrinter::to_string_node(*programAST[i].get(), indent);
                    if(i < programAST.size() - 1UL) res += "\n";
                }
                return res;
            }
    };

    using ASTTerminalValue = std::variant<
        std::monostate,
        ternary_t,
        int_t, num_t,
        std::string
    >;

    struct ASTTerminal final: public ASTNode {
        ASTTerminalValue value;

        ASTTerminal(ASTTerminalValue value)
            : value(std::move(value)) {}
        ~ASTTerminal() override = default;
    };

    struct ASTCluster final: public ASTNode {
        std::vector<std::unique_ptr<ASTNode>> values;
        bool negative;

        ASTCluster(): negative(false) {}
        ASTCluster(std::vector<std::unique_ptr<ASTNode>> values, bool negative = false):
            values(std::move(values)), negative(negative) {}
        ~ASTCluster() override = default;
    };

    struct ASTVar final: public ASTNode {
        std::string name;
        
        ASTVar(std::string name)
            : name(std::move(name)) {}
        ~ASTVar() override = default;
    };

    struct ASTAssign final: public ASTNode {
        std::string name;
        std::unique_ptr<ASTNode> value;

        ASTAssign(std::string name, std::unique_ptr<ASTNode> value)
            : name(std::move(name)), value(std::move(value)) {}
        ~ASTAssign() override = default;
    };

    struct ASTCall final: public ASTNode {
        std::string name;
        std::vector<std::unique_ptr<ASTNode>> args;
        std::unordered_map<std::string, std::unique_ptr<ASTNode>> kwargs;

        ASTCall(std::string name, std::vector<std::unique_ptr<ASTNode>> args)
            : name(std::move(name)), args(std::move(args)) {}
        ASTCall(std::string name, std::unordered_map<std::string, std::unique_ptr<ASTNode>> kwargs)
            : name(std::move(name)), kwargs(std::move(kwargs)) {}
        ASTCall(std::string name, std::vector<std::unique_ptr<ASTNode>> args, std::unordered_map<std::string, std::unique_ptr<ASTNode>> kwargs)
            : name(std::move(name)), args(std::move(args)), kwargs(std::move(kwargs)) {}
        ~ASTCall() override = default;
    };

    struct ASTUnarop final: public ASTNode {
        Unarop op;
        std::unique_ptr<ASTNode> value;

        ASTUnarop(Unarop op, std::unique_ptr<ASTNode> value)
            : op(op), value(std::move(value)) {}
        ~ASTUnarop() override = default;
    };

    struct ASTBinarop final: public ASTNode {
        Binarop op;
        std::unique_ptr<ASTNode> left;
        std::unique_ptr<ASTNode> right;

        ASTBinarop(Binarop op, std::unique_ptr<ASTNode> left, std::unique_ptr<ASTNode> right)
            : op(op), left(std::move(left)), right(std::move(right)) {}
        ~ASTBinarop() override = default;
    };

    struct ASTIf final: public ASTNode {
        std::unique_ptr<ASTNode> condition;
        std::vector<std::unique_ptr<ASTNode>> then_branch;
        std::vector<std::unique_ptr<ASTNode>> else_branch;

        ASTIf(std::unique_ptr<ASTNode> condition, std::vector<std::unique_ptr<ASTNode>> then_branch)
            : condition(std::move(condition)), then_branch(std::move(then_branch)) {}
        ASTIf(std::unique_ptr<ASTNode> condition, std::vector<std::unique_ptr<ASTNode>> then_branch, std::vector<std::unique_ptr<ASTNode>> else_branch)
            : condition(std::move(condition)), then_branch(std::move(then_branch)), else_branch(std::move(else_branch)) {}
        ~ASTIf() override = default;
    };

    struct ASTWhile final: public ASTNode {
        std::unique_ptr<ASTNode> condition;
        std::vector<std::unique_ptr<ASTNode>> body;

        ASTWhile(std::unique_ptr<ASTNode> condition, std::vector<std::unique_ptr<ASTNode>> body)
            : condition(std::move(condition)), body(std::move(body)) {}
        ~ASTWhile() override = default;
    };

    struct ASTDef final: public ASTNode {
        std::string name;
        std::vector<std::string> args;
        std::unordered_map<std::string, std::unique_ptr<ASTNode>> kwargs;
        std::vector<std::unique_ptr<ASTNode>> body;

        ASTDef(std::string name, std::vector<std::unique_ptr<ASTNode>> body)
            : name(std::move(name)), body(std::move(body)) {}
        ASTDef(std::string name, std::vector<std::string> args, std::vector<std::unique_ptr<ASTNode>> body)
            : name(std::move(name)), args(std::move(args)), body(std::move(body)) {}
        ASTDef(std::string name, std::unordered_map<std::string, std::unique_ptr<ASTNode>> kwargs, std::vector<std::unique_ptr<ASTNode>> body)
            : name(std::move(name)), kwargs(std::move(kwargs)), body(std::move(body)) {}
        ASTDef(std::string name, std::vector<std::string> args, std::unordered_map<std::string, std::unique_ptr<ASTNode>> kwargs, std::vector<std::unique_ptr<ASTNode>> body)
            : name(std::move(name)), args(std::move(args)), kwargs(std::move(kwargs)), body(std::move(body)) {}
        ~ASTDef() override = default;
    };

    struct ASTImport final: public ASTNode {
        std::string name;
        std::vector<std::string> fields;
        std::string as;

        ASTImport(std::string name)
            : name(std::string(name)), as("") {}
        ASTImport(std::string name, std::string as)
            : name(std::move(name)), as(std::move(as)) {}
        ASTImport(std::string name, std::vector<std::string> fields)
            : name(std::move(name)), fields(std::move(fields)), as("") {}
        ~ASTImport() override = default;
    };

    struct ASTReturn final: public ASTNode {
        std::unique_ptr<ASTNode> value;

        ASTReturn(): value(nullptr) {}
        ASTReturn(std::unique_ptr<ASTNode> value): value(std::move(value)) {}
        ~ASTReturn() override = default;
    };

    struct ASTGlobal final: public ASTNode {
        std::vector<std::string> var;

        ASTGlobal(std::string var) { this->var.push_back(var); }
        ASTGlobal(std::vector<std::string> var)
            : var(std::move(var)) {}
        ~ASTGlobal() override = default;
    };
}
