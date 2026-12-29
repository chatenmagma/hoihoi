#pragma once

#include "config.h"
#include <string>

namespace hoihoi {
    enum class Unarop: uint8_t {
        NOT,
        OPPOSITE,

        POP
    };

    enum class Binarop: uint8_t {
        ADD,
        SUB,
        MUL,
        DIV,

        IS,

        EQ,
        NE,
        CMP,
        LT,
        LE,
        GT,
        GE,

        PUSH,
    };

    enum class Opcode: uint32_t {
        NOPE,

        UNAROP,
        BINAROP,

        JMP_ABS,
        JMP_IF_HIGH,

        GLOBAL_LOAD,
        GLOBAL_STORE,
        LOCAL_LOAD,
        LOCAL_STORE,

        CONST_LOAD,
        CONST_LOAD_NUM,
        CONST_TERNARY,
        CONST_NUM_LOW,
        CONST_NUM_HIGH,
        CONST_INT_LOW,
        CONST_INT_HIGH,

        CLUSTER_BUILD,
        FUNCTION_BUILD,
        STRING_BUILD,

        IMPORT,

        CALL,
        RETURN,

        HALT = UINT32_MAX
    };

    struct Instruction {
        Opcode opcode;
        int32_t operand;

        Instruction(Opcode opcode, int32_t operand = 0UL)
            : opcode(opcode), operand(operand) {}
        ~Instruction() = default;

        std::string to_string() const {
            switch(opcode) {
                case Opcode::NOPE: 
                    return "NOPE";

                case Opcode::UNAROP:
                    return "UNAROP " + std::to_string(operand);
                case Opcode::BINAROP:
                    return "BINAROP " + std::to_string(operand);
                
                case Opcode::JMP_ABS:
                    return "JMP_ABS " + std::to_string(operand);
                case Opcode::JMP_IF_HIGH:
                    return "JMP_IF_HIGH " + std::to_string(operand);

                case Opcode::GLOBAL_LOAD:
                    return "GLOBAL_LOAD " + std::to_string(operand);
                case Opcode::GLOBAL_STORE:
                    return "GLOBAL_STORE " + std::to_string(operand);
                case Opcode::LOCAL_LOAD:
                    return "LOCAL_LOAD " + std::to_string(operand);
                case Opcode::LOCAL_STORE:
                    return "LOCAL_STORE " + std::to_string(operand);
                
                case Opcode::CONST_LOAD:
                    return "CONST_LOAD " + std::to_string(operand);
                case Opcode::CONST_LOAD_NUM:
                    return "CONST_LOAD_NUM " + std::to_string(operand);
                case Opcode::CONST_TERNARY:
                    return "CONST_TERNARY " + std::to_string(operand);
                case Opcode::CONST_NUM_LOW:
                    return "CONST_NUM_LOW " + std::to_string(operand);
                case Opcode::CONST_NUM_HIGH:
                    return "CONST_NUM_HIGH " + std::to_string(operand);
                case Opcode::CONST_INT_LOW:
                    return "CONST_INT_LOW " + std::to_string(operand);
                case Opcode::CONST_INT_HIGH:
                    return "CONST_INT_HIGH " + std::to_string(operand);

                case Opcode::CLUSTER_BUILD:
                    return "CLUSTER_BUILD " + std::to_string(operand);
                case Opcode::FUNCTION_BUILD:
                    return "FUNCTION_BUILD";

                case Opcode::CALL:
                    return "CALL " + std::to_string(operand);
                case Opcode::RETURN:
                    return "RETURN";

                case Opcode::HALT:
                    return "HALT " + std::to_string(operand);
            }

            return "UNKNOWN " + std::to_string(operand);
        }
    };
}
