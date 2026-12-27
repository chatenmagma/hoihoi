#include "compiler/ast.hh"
#include "config.h"
#include "utils.hh"
#include "vm/instruction.hh"
#include <string>
#include <type_traits>

using namespace std;
using namespace hoihoi;

string ASTPrinter::to_string_node(const ASTNode& expr, size_t ident) {
    string res = print_ident(ident);

    if(auto* terminal = dynamic_cast<const ASTTerminal*>(&expr)) {
        return res + visit([](auto&& v) -> string {
            using T = decay_t<decltype(v)>;

            if constexpr (is_same_v<T, int_t> || is_same_v<T, num_t>)
                return std::to_string(v);
            else if constexpr (is_same_v<T, ternary_t>) {
                return hoi_ternary_get_char(v);
            } else if constexpr (is_same_v<T, string>) {
                return v;
            }

            return "None";
        }, terminal->value);
    }

    if(auto* var = dynamic_cast<const ASTVar*>(&expr)) {
        return res + "AST Variable:\n" + print_ident(ident + 2) + "name: " + var->name;
    }

    if(auto* cluster = dynamic_cast<const ASTCluster*>(&expr)) {
        res += "AST Cluster:\n";

        for(size_t i=0UL; i<cluster->values.size(); i++) {
            res += ASTPrinter::to_string_node(*cluster->values[i].get(), ident + 2);
            if(i < cluster->values.size() - 1) res += "\n";
        }

        return res;
    }

    if(auto* assign = dynamic_cast<const ASTAssign*>(&expr)) {
        return res + "AST Assign:\n" + 
                print_ident(ident + 2) + 
                "variable name: " + assign->name + "\n" + 
                print_ident(ident + 2) + 
                "assign:\n" + ASTPrinter::to_string_node(*assign->value.get(), ident + 4);
    }

    if(auto* binarop = dynamic_cast<const ASTBinarop*>(&expr)) {
        res += "AST Binarop:\n" + print_ident(ident + 2) + "operation: ";
        switch(binarop->op) {
            case Binarop::ADD: res += "ADD"; break;
            case Binarop::SUB: res += "SUB"; break;
            case Binarop::MUL: res += "MUL"; break;
            case Binarop::DIV: res += "DIV"; break;
        }
        res += "\n" + print_ident(ident + 2) + "left:\n" + ASTPrinter::to_string_node(*binarop->left.get(), ident + 4) + "\n";
        return res + print_ident(ident + 2) + "right:\n" + ASTPrinter::to_string_node(*binarop->right.get(), ident + 4);
    }

    return res;
}
