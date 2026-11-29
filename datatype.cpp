/* 
Copyright (C) 2026 Simon Bezemer 
This file is part of simic.

simic is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Foobar is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with simic. If not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include <string>

#include "lexer.cpp"

enum DataType{
    TYPE_VOID, //no type, only used for function return value (implemented as BIPUSH 0x0, IRETURN, then after callsite: POP)
    TYPE_BOOL,//1 bit 1 = true, 0 = false
    TYPE_I32 //32 bit signed integer
};

DataType convertTypeToken(Token typeToken){
    
    switch(typeToken.getType()){
        case VOID:{
            return TYPE_VOID;
        }
        case BOOL:{
            return TYPE_BOOL;
        }
        case I32:{
            return TYPE_I32;
        }
    }
    throw "Expected a type";
}

std::string toString(DataType t){
    switch(t){
        case TYPE_VOID:{
            return "void";
        }
        case TYPE_BOOL:{
            return "bool";
        }
        case TYPE_I32:{
            return "i32";
        }
        default:{
            return "[unknown type]";
        }
    }
}
