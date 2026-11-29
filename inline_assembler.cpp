/* 
Copyright (C) 2026 Simon Bezemer 
This file is part of simic.

simic is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Foobar is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with simic. If not, see <https://www.gnu.org/licenses/>. */

#include <iostream>
#include <string>
#include <stdint.h>

const uint8_t OP_BIPUSH = 0x10;
const uint8_t OP_DUP = 0x59;
const uint8_t OP_ERR = 0xFE;
const uint8_t OP_GOTO = 0xA7;
const uint8_t OP_HALT = 0xFF;
const uint8_t OP_IADD = 0x60;
const uint8_t OP_IAND = 0x7E;
const uint8_t OP_IFEQ = 0x99;
const uint8_t OP_IFLT = 0x9B;
const uint8_t OP_ICMPEQ = 0x9F;
const uint8_t OP_IINC = 0x84;
const uint8_t OP_ILOAD = 0x15;
const uint8_t OP_IN = 0xFC;
const uint8_t OP_INVOKEVIRTUAL = 0xB6;
const uint8_t OP_IOR = 0xB0;
const uint8_t OP_IRETURN = 0xAC;
const uint8_t OP_ISTORE = 0x36;
const uint8_t OP_ISUB = 0x64;
const uint8_t OP_LDC_W = 0x13;
const uint8_t OP_NOP = 0x00;
const uint8_t OP_OUT = 0xFD;
const uint8_t OP_POP = 0x57;
const uint8_t OP_SWAP = 0x5F;
const uint8_t OP_WIDE = 0xC4;

//extensions:
const uint8_t OP_TAILCALL = 0xCB;

const uint8_t OP_NEWARRAY = 0xD1;
const uint8_t OP_IALOAD = 0xD2;
const uint8_t OP_IASTORE = 0xD3;
const uint8_t OP_GC = 0xD4;

const uint8_t OP_ANEWARRAY = 0xBD;
const uint8_t OP_AIALOAD = 0x32;
const uint8_t OP_AIASTORE = 0x53;

const uint8_t OP_NETBIND = 0xE1;
const uint8_t OP_NETCONNECT = 0xE2;
const uint8_t OP_NETIN = 0xE3;
const uint8_t OP_NETOUT = 0xE4;
const uint8_t OP_NETCLOSE = 0xE5;

uint8_t toOpCode(std::string instruction){
    for(char& c : instruction){
        c = std::toupper(c);
    }
    if(instruction == "BIPUSH"){
        return OP_BIPUSH;
    }
    if(instruction == "DUP"){
        return OP_DUP;
    }
    if(instruction == "ERR"){
        return OP_ERR;
    }
    if(instruction == "GOTO"){
        return OP_GOTO;
    }
    if(instruction == "HALT"){
        return OP_HALT;
    }
    if(instruction == "IADD"){
        return OP_IADD;
    }
    if(instruction == "IAND"){
        return OP_IAND;
    }
    if(instruction == "IFEQ"){
        return OP_IFEQ;
    }
    if(instruction == "IFLT"){
        return OP_IFLT;
    }
    if(instruction == "ICMPEQ"){
        return OP_ICMPEQ;
    }
    if(instruction == "IINC"){
        return OP_IINC;
    }
    if(instruction == "ILOAD"){
        return OP_ILOAD;
    }
    if(instruction == "IN"){
        return OP_IN;
    }
    if(instruction == "INVOKEVIRTUAL"){
        return OP_INVOKEVIRTUAL;
    }
    if(instruction == "IOR"){
        return OP_IOR;
    }
    if(instruction == "IRETURN"){
        return OP_IRETURN;
    }
    if(instruction == "ISTORE"){
        return OP_ISTORE;
    }
    if(instruction == "ISUB"){
        return OP_ISUB;
    }
    if(instruction == "LDC_W"){
        return OP_LDC_W;
    }
    if(instruction == "NOP"){
        return OP_NOP;
    }
    if(instruction == "OUT"){
        return OP_OUT;
    }
    if(instruction == "POP"){
        return OP_POP;
    }
    if(instruction == "SWAP"){
        return OP_SWAP;
    }
    if(instruction == "WIDE"){
        return OP_WIDE;
    }
    //extensions:
    if(instruction == "TAILCALL"){
        return OP_TAILCALL;
    }
    if(instruction == "NEWARRAY"){
        return OP_NEWARRAY;
    }
    if(instruction == "IALOAD"){
        return OP_IALOAD;
    }
    if(instruction == "IASTORE"){
        return OP_IASTORE;
    }
    if(instruction == "GC"){
        return OP_GC;
    }
    if(instruction == "ANEWARRAY"){
        return OP_ANEWARRAY;
    }
    if(instruction == "AIALOAD"){
        return OP_AIALOAD;
    }
    if(instruction == "AIASTORE"){
        return OP_AIASTORE;
    }
    if(instruction == "NETBIND"){
        return OP_NETBIND;
    }
    if(instruction == "NETCONNECT"){
        return OP_NETCONNECT;
    }
    if(instruction == "NETIN"){
        return OP_NETIN;
    }
    if(instruction == "NETOUT"){
        return OP_NETOUT;
    }
    if(instruction == "NETCLOSE"){
        return OP_NETCLOSE;
    }
    std::cerr << "instruction: " << instruction << std::endl;
    throw "Unknown instruction";
}
