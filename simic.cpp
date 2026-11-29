/* 
Copyright (C) 2026 Simon Bezemer 
This file is part of simic.

simic is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Foobar is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with simic. If not, see <https://www.gnu.org/licenses/>. */

#include <stdint.h>
#include <iostream>
#include <string>
#include <fstream>
#include <vector>

#include "lexer.cpp"
#include "parser.cpp"
#include "linker.cpp"

int compile(std::string in, std::string out){
    
    try{
        startLexer(in);
        std::pair<std::set<Method>,std::vector<int32_t>> methodsAndConstants = parseGlobal();

        if(!link(methodsAndConstants.first, methodsAndConstants.second, out)){
            return 1;
        }
        else{
            std::cout << "Success! Saved file: \"" << out << "\"" << std::endl;
            return 0;
        }
    }
    catch(const char* exception){
        std::cerr << exception << " at:" << printLocation() << std::endl;
        return 1;
    }
    return 1;
}

int reconstruct(std::string in){
    try{
        startLexer(in);

        while(true){
            getNextToken().print();
            std::cout << ' ';
        }
        return 0;
    }
    catch(const char* exception){
        std::cerr << exception << " at:" << printLocation() << std::endl;
        return 1;
    }
    return 1;
}


int main(int argc, char* argv[]){
    std::string inputFileName;
    std::string outputFileName = "out.ijvm";

    if(argc == 1){
        std::cout << "Enter a .simi file:";
        std::cin >> inputFileName;
    }
    if(argc > 1){
        inputFileName = std::string(argv[1]);
    }
    if(argc > 2){
        outputFileName = std::string(argv[2]);
    }
    if(argc > 3){
        for(int i = 3; i < argc; i++){
            if(std::string(argv[i]) == "--reconstruct"){
                return reconstruct(inputFileName);
            }
            if(std::string(argv[i]) == "--help"){
                std::cout << "Usage: \"" << argv[0] << " [source code.simi] [out.ijvm]\"" << std::endl;
                std::cout << "or use: \"" << argv[0] << " [source code.simi] [out.ijvm] --reconstruct\" to only run the lexer" << std::endl;
                return 0;
            }
        }
    }
    return compile(inputFileName, outputFileName);
}


//TODO remove all assert, make internal error
//TODO rename tokenizer

//TODO refactor Method class into method and parser and assembler for inline asm
//TODO check that symbols never overlap; labels can overlap with everything except keywords.
//the following belong to the same and cannot overlap: constants, variables/arguments, literals, methods, keywords
//TODO check that only one function signature matches. No more, no less

//TODO add user defined types

//TODO later handle default arguments.
//TODO handle all compiler directives in one place.
//VERY MUCH LATER IN THE FUTURE IDEAS:
//TODO add clear printing when no function call was found, show possible candidates with their arguments
//TODO add smart include: search local relative before compiler workdir relative
//TODO make stdlib shift actually arithmatic, instead of binary.
//TODO check compare < >, <= >= with INT_MAX and INT_MIN values, they fail
//TODO make testing more focussed, e.g. a test for comparisons, int min, int max, different types, 0, 1, -1 
//TODO add default arguments. either in function definintion or declaration, but never overlapping for a given argument.
//default initializer values. e.g. in: typedef a = 3;  then in a functionL: a myA;   if([myA] == 3).
//similar to classes: typedef stack;    stack myStack.   myStack.push(); where myStack becomes the first argument of push(stack s, ...)
//enums
//todo compile evaluated constants.
//support for very long gotos.
//make the code perform better by making it faster, parseCondition e.g. faster block finding.
//considering HEAP stdlib with strings, arrays, sets, list, queue, stack, graph, 
//then, work on standard library with mul() div(), print() not(), bit shift, bit rotate, xor, endian swap
//unsigned compare in std lib, unsigned mul 
//string functions?
//security features: bounds checking, zero initialized.
//then and ieee754 32bit float f32mul f32div f32print f32toi32 
//TODO change set<Method> to vector<Method>
//TODO somewhere check and make sure that all methods end in a return for all execution paths. (i.e. the last code block since that one is the last to be reached (or infinite loop))
//TODO later make errors more accurate, expected statemnet end etc.
//TODO make error location printing a stringstream, add include trace