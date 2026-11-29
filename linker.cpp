/* 
Copyright (C) 2026 Simon Bezemer 
This file is part of simic.

simic is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Foobar is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with simic. If not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include <set>
#include <list>
#include <fstream>
#include <string>
#include <vector>
#include <arpa/inet.h>//for ntohl
#include <stdint.h>

#include "parser.cpp"
#include "basicblock.cpp"


const uint32_t IJVM_MAGIC = 0x1deadfad;
const uint32_t METHOD_HEADER_SIZE = 4;//4 bytes, 2 for argcount, 2 for varcount


bool link(std::set<Method> methods, std::vector<int32_t> constantValues, std::string fileName){//returns true if success
    std::ofstream file(fileName, std::ios_base::out | std::ios_base::binary);
    
    if(!file){
        std::cerr << "Failed to open file: \"" << fileName << "\" for output";
        return false;
    }
    if(constantValues.size() > 0xffff){
        std::cerr << "Too many constants defined. Define at most: " << 0xffff << std::endl;
        file.close();
        return false;
    }
    uint32_t bigEndian = ntohl(IJVM_MAGIC);
    file.write((char*)&bigEndian, sizeof(uint32_t));
    
    //do the linking here
    size_t mainMethods = 0;
    std::set<Method>::iterator mainMethod = methods.end();

    for(std::set<Method>::iterator it = methods.begin(); it != methods.end(); it++){
        if(it->isMain()){
            mainMethod = it;
            mainMethods++;
        }
    }
    if(mainMethods == 0){
        std::cerr << "Define a \"main\" method." << std::endl;
        file.close();
        return false;
    }
    if(mainMethods > 1){
        std::cerr << "Make sure to define exactly one \"main\" method. Found: " << mainMethods << std::endl;
        file.close();
        return false;
    }
    Method main = *mainMethod;
    methods.erase(mainMethod);
    size_t pc = 0;//the program counter
    pc += main.size();

    for(Method m : methods){
        uint16_t constantsIndex = m.getConstantsIndex();
        constantValues.at(constantsIndex) = pc;
        pc += METHOD_HEADER_SIZE + m.size();
    }
    if(pc > UINT32_MAX){
        std::cerr << "The executable is too big: " << pc << " exceeds the limit: " << UINT32_MAX << std::endl;
        file.close();
        return false;
    }
    uint32_t codeSize = pc;
    pc = 0;

    //write constants.
    const uint32_t ZERO = 0;//for unused values
    file.write((char*)&ZERO, sizeof(uint32_t));//constant origin (depreciated)
    uint32_t constantsSize = ntohl(constantValues.size() * sizeof(int32_t));
    file.write((char*)&constantsSize, sizeof(uint32_t));

    for(int32_t constant : constantValues){
        int32_t tmp = ntohl(constant);
        file.write((char*)&tmp, sizeof(int32_t));
    }
    file.write((char*)&ZERO, sizeof(uint32_t));//code origin (depreciated)
    uint32_t tmp = ntohl(codeSize);
    file.write((char*)&tmp, sizeof(uint32_t));

    if(!main.write(file)){
        std::cerr << "Failed to write the main method to file: \"" << fileName << "\"" << std::endl;
        file.close();
        return false;
    }

    for(Method m : methods){
        if(!m.write(file)){
            file.close();
            return false;
        }
    }
    if(!file.good()){
        std::cerr << "Failed to write to file: \"" << fileName << "\"" << std::endl;
        file.close();
        return false;
    }
    file.close();
    return true;
}


