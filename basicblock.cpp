/* 
Copyright (C) 2026 Simon Bezemer 
This file is part of simic.

simic is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Foobar is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with simic. If not, see <https://www.gnu.org/licenses/>. */
#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <set>
#include <arpa/inet.h>
#include <stdint.h>
#include "inline_assembler.cpp"
#include <unordered_map>
#include <fstream>

bool fitsI8(int32_t x){
    return x >= INT8_MIN && x <= INT8_MAX;
}

class BasicBlock{
    public:
        BasicBlock(std::string newLabel) : label(newLabel) {};
        ~BasicBlock() {};
        std::string getLabel() {return label;};
        void relabel(std::string newLabel) {label = newLabel;};
        size_t size(){return instructions.size();};

        void addInstruction(uint8_t opCode, uint16_t arg1, uint8_t arg2);
        void addJumpInstruction(uint8_t opCode, std::string destination);
        bool write(const std::unordered_map<std::string, uint32_t>& basicBlockOffsets, uint32_t ownOffset, std::ofstream& output);//offset from the start of the function (after the function header)
        void print();
    private:
        void write16(uint16_t value);
        std::vector<uint8_t> instructions;
        std::set<std::pair<std::string, uint32_t>> jumpTargets;
        std::string label;
};

void BasicBlock::write16(uint16_t value){
    uint16_t bigEndian = htons(value);
    instructions.push_back(bigEndian & 0xff);
    instructions.push_back(bigEndian >> 8);
}

void BasicBlock::addInstruction(uint8_t opCode, uint16_t arg1 = 0, uint8_t arg2 = 0){

    switch(opCode){
        case OP_DUP:
        case OP_ERR:
        case OP_HALT:
        case OP_IADD:
        case OP_IAND:
        case OP_IN:
        case OP_IOR:
        case OP_IRETURN:
        case OP_ISUB:
        case OP_NOP:
        case OP_OUT:
        case OP_POP:
        case OP_SWAP:
        case OP_WIDE:

        case OP_NEWARRAY:
        case OP_IALOAD:
        case OP_IASTORE:
        case OP_GC:
        case OP_ANEWARRAY:
        case OP_AIALOAD:
        case OP_AIASTORE:
        case OP_NETBIND:
        case OP_NETCONNECT:
        case OP_NETIN:
        case OP_NETOUT:
        case OP_NETCLOSE:{//0 arg instructions
            instructions.push_back(opCode);
            break;
        }
        case OP_BIPUSH:{
            if(!fitsI8((int16_t)arg1)){//cast to signed 16 bit because arg1 is unsigned, but in BIPUSH the byte is signed
                std::cerr << "Cannot use BIPUSH for values bigger than 0x7f (127) or smaller than -0x80 (-127)" << std::endl;
                return;
            }
            instructions.push_back(opCode);
            instructions.push_back((uint8_t)arg1);
            break;
        }
        case OP_GOTO:
        case OP_IFEQ:
        case OP_IFLT:
        case OP_ICMPEQ:
        case OP_INVOKEVIRTUAL:
        case OP_LDC_W:

        case OP_TAILCALL:{
            instructions.push_back(opCode);
            write16(arg1);
            break;
        }
        case OP_IINC:{
            if(arg1 > 0xff){
                instructions.push_back(OP_WIDE);
                instructions.push_back(opCode);
                write16(arg1);
            }
            else{
                instructions.push_back(opCode);
                instructions.push_back(arg1);
            }
            instructions.push_back(arg2);
            break;
        }
        case OP_ILOAD:
        case OP_ISTORE:{
            if(arg1 > 0xff){
                instructions.push_back(OP_WIDE);
                instructions.push_back(opCode);
                write16(arg1);
            }
            else{
                instructions.push_back(opCode);
                instructions.push_back(arg1);
            }
            break;
        }
        default:{
            throw "Internal error, unknown instruction";
        }
    }
}

void BasicBlock::addJumpInstruction(uint8_t opCode, std::string destination){
    uint32_t position = instructions.size();//position of the jump instruction (goto, ifeq, etc) relative to the start of the basic block
    addInstruction(opCode, 0, 0);
    jumpTargets.insert({destination, position});
}

bool BasicBlock::write(const std::unordered_map<std::string, uint32_t>& basicBlockOffsets, uint32_t ownOffset, std::ofstream& output){
    //fix the jump targets, from destinations as strings (the target block label) to an offset from the own position
    for(std::pair<std::string, uint32_t> jumpTarget : jumpTargets){

        if(basicBlockOffsets.count(jumpTarget.first) != 1){

            if(jumpTarget.first.find("user_defined_") == 0){
                std::cerr << "Encountered a jump to a label that does not exist: \"" << jumpTarget.first.substr(std::string("user_defined_").size()) << "\"" << std::endl;    
            }
            else{
                std::cerr << "Internal error, encounterd a jump to a label that does not exist: \"" << jumpTarget.first << "\"" << std::endl;
            }
            return false;
        }
        uint32_t target = basicBlockOffsets.at(jumpTarget.first);
        int32_t delta = target - ownOffset - jumpTarget.second;

        if(delta > INT16_MAX || delta < INT16_MIN){
            throw "The distance between two basic blocks is too big!";
        }
        //add the delta after the jump instruction
        instructions.at(jumpTarget.second + 1) = (delta >> 8);
        instructions.at(jumpTarget.second + 2) = (delta & 0xff);
    }
    output.write((char*)instructions.data(), instructions.size());

    if(!output.good()){
        std::cerr << "Failed to write" << std::endl;
        return false;
    }
    return true;
}


int instructionSize(std::vector<uint8_t> instructions, size_t pc, bool wideInstruction = false){

    switch(instructions.at(pc)){
        case OP_BIPUSH:{
            return 2;
        }
        case OP_IINC:{
            return (wideInstruction)? 4 : 3;
        }
        case OP_ILOAD:
        case OP_ISTORE:{
            return (wideInstruction)? 3 : 2;
        }
        case OP_GOTO:
        case OP_IFEQ:
        case OP_IFLT:
        case OP_ICMPEQ:
        case OP_INVOKEVIRTUAL:
        case OP_LDC_W:
        
        case OP_TAILCALL:{
            return 3;
        }
        case OP_ERR:
        case OP_HALT:
        case OP_IADD:
        case OP_IAND:
        case OP_IN:
        case OP_IOR:
        case OP_IRETURN:
        case OP_DUP:
        case OP_ISUB:
        case OP_NOP:
        case OP_OUT:
        case OP_POP:
        case OP_SWAP:

        case OP_NEWARRAY:
        case OP_IALOAD:
        case OP_IASTORE:
        case OP_GC:
        case OP_ANEWARRAY:
        case OP_AIALOAD:
        case OP_AIASTORE:
        case OP_NETBIND:
        case OP_NETCONNECT:
        case OP_NETIN:
        case OP_NETOUT:
        case OP_NETCLOSE:{
            return 1;
        }
        case OP_WIDE:{
            return 1 + instructionSize(instructions, pc +1, true);
        }
        default:{
            std::cerr << "Unknown instruction at pc: " << pc << " assuming size to be 1" << std::endl;
            return 1;
        }
    }
}

bool canBeWide(uint8_t opCode){
    return opCode == OP_IINC || opCode == OP_ILOAD || opCode == OP_ISTORE;
}

void BasicBlock::print(){
    std::cout << label << ":" << std::endl;

    for(size_t i = 0; i < instructions.size(); i+=instructionSize(instructions, i)){

        std::cout << "    ";
        switch(instructions.at(i)){
            case OP_BIPUSH:{
                int8_t byte = instructions.at(i +1);
                std::cout << "BIPUSH " + std::to_string((int)byte) << std::endl;
                break;
            }
            case OP_DUP:{
                std::cout << "DUP" << std::endl;
                break;
            }
            case OP_ERR:{
                std::cout << "ERR" << std::endl;
                break;
            }
            case OP_GOTO:{
                bool targetFound = false;
                for(const std::pair<std::string, uint32_t>& jumpTarget : jumpTargets){
                    if(jumpTarget.second == i){
                        std::cout << "GOTO L_" + jumpTarget.first << std::endl;
                        targetFound = true;
                        break;
                    }
                }
                if(!targetFound){
                    std::cout << "GOTO L_UNKNOWN" << std::endl;  
                }
                break;
            }
            case OP_HALT:{
                std::cout << "HALT" << std::endl;
                break;
            }
            case OP_IADD:{
                std::cout << "IADD" << std::endl;
                break;
            }
            case OP_IAND:{
                std::cout << "IAND" << std::endl;
                break;
            }
            case OP_IFEQ:{
                bool targetFound = false;
                for(std::pair<std::string, uint32_t> jumpTarget : jumpTargets){
                    if(jumpTarget.second == i){
                        std::cout << "IFEQ L_" + jumpTarget.first << std::endl;
                        targetFound = true;
                        break;
                    }
                }
                if(!targetFound){
                    std::cout << "IFEQ L_UNKNOWN" << std::endl;
                }
                break;
            }
            case OP_IFLT:{
                bool targetFound = false;
                for(std::pair<std::string, uint32_t> jumpTarget : jumpTargets){
                    if(jumpTarget.second == i){
                        std::cout << "IFLT L_" + jumpTarget.first << std::endl;
                        targetFound = true;
                        break;
                    }
                }
                if(!targetFound){
                    std::cout << "IFLT L_UNKNOWN" << std::endl;
                }
                break;
            }
            case OP_ICMPEQ:{
                bool targetFound = false;
                for(std::pair<std::string, uint32_t> jumpTarget : jumpTargets){
                    if(jumpTarget.second == i){
                        std::cout << "ICMPEQ L_" + jumpTarget.first << std::endl;
                        targetFound = true;
                        break;
                    }
                }
                if(!targetFound){
                    std::cout << "ICMPEQ L_UNKNOWN" << std::endl;
                }
                break;
            }
            case OP_IINC:{
                std::cout << "IINC" << std::endl; 
                break;
            }
            case OP_ILOAD:{
                std::cout << "ILOAD" << std::endl;
                break;
            }
            case OP_IN:{
                std::cout << "IN" << std::endl;           
                break;
            }
            case OP_INVOKEVIRTUAL:{
                std::cout << "INVOKEVIRTUAL" << std::endl;
                break;
            }
            case OP_IOR:{
                std::cout << "IOR" << std::endl;
                break;
            }
            case OP_IRETURN:{
                std::cout << "IRETURN" << std::endl;
                break;
            }
            case OP_ISTORE:{
                std::cout << "ISTORE" << std::endl;
                break;
            }
            case OP_ISUB:{
                std::cout << "ISUB" << std::endl;
                break;
            }
            case OP_LDC_W:{
                uint16_t index = instructions.at(i + 1) << 8 | instructions.at(i+2);
                std::cout << "LDC_W " + std::to_string(index) << std::endl;
                break;
            }
            case OP_NOP:{
                std::cout << "NOP" << std::endl;
                break;
            }
            case OP_OUT:{
                std::cout << "OUT" << std::endl;
                break;
            }
            case OP_POP:{
                std::cout << "POP" << std::endl;
                break;
            }
            case OP_SWAP:{
                std::cout << "SWAP" << std::endl;
                break;
            }
            case OP_WIDE:{
                std::cout << "WIDE" << std::endl;
                break;
            }
            default:{
                std::cout << "UNKNOWN" << std::endl;
                break;
            }
        }
    }
}
