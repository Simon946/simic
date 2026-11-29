/* 
Copyright (C) 2026 Simon Bezemer 
This file is part of simic.

simic is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Foobar is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with simic. If not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <list>
#include <unordered_map>
#include <stdint.h>
#include <cassert>

#include "datatype.cpp"
#include "lexer.cpp"
#include "basicblock.cpp"

class Method;


static std::unordered_map<std::string, std::pair<uint16_t, DataType>> constants;//name and index in constants array and type
static std::vector<int32_t> constantValues;//always in sync with constants
static std::set<Method> methods;

class Variable{
    public:
        Variable(){};
        Variable(std::string newName, DataType newType) : name(newName), type(newType) {};
        std::string name;
        DataType type;
        bool operator<(const Variable& rhs) const {
            return type < rhs.type;
        }
};

class Method{
    public://arguments, return type, local variables, basic blocks (which hold the labels)
        
        Method(DataType newReturnType, std::string newName, std::vector<Variable> newArguments, uint16_t newConstantsIndex) :
            returnType(newReturnType), name(newName), arguments(newArguments), constantsIndex(newConstantsIndex)  {
                arguments.insert(arguments.begin(), Variable("", TYPE_I32));
                startNewScope();
        };//objref argument
        bool signatureMatch(const Method& rhs);
        bool returnTypeMatch(const Method& rhs);
        bool isDefined(){return !code.empty();};
        void define();//expect the next token to be the start of an expression
        size_t size();
        bool operator<(const Method& rhs) const {
            if(this->name == rhs.name){
                if(this->arguments.size() == rhs.arguments.size()){
                    
                    for(size_t i = 0; i < arguments.size(); i++){
                        if(arguments.at(i) < rhs.arguments.at(i)){
                            return true;
                        }
                    }
                }
                return this->arguments.size() < rhs.arguments.size();
            }
            return this->name < rhs.name;
        }
        bool isMain() const {return name == "main";};
        bool hasName(std::string otherName) const {return name == otherName;}; 
        bool write(std::ofstream& output);//returns true if success
        uint16_t getConstantsIndex() const {return constantsIndex;};

    private:
        DataType returnType;
        std::vector<Variable> arguments;//note that the arguments are outside the scopestack
        std::vector<Variable> variables;
        std::stack<size_t> scopeStack;//the values are the index of the first variable in that scope
        size_t maxVariables = 0;//variables only, no arguments
        std::string name;

        DataType getType(uint16_t variableIndex);//also for arguments
        uint16_t getVariableOrArgument(std::string name, bool& found);
        uint16_t addVariable(Variable v);//returns the variable number
        void startNewScope();
        void endScope();
        bool isLiteral(Token t);//true if t is an identifier token and not a constant, argument, variable or method name

        std::list<BasicBlock>::iterator appendBasicBlock(std::string label);

        //expression parsing:
        DataType parseExpression();
        //helper functions:
        DataType parseExpressionLvl2();//pemdas 2  -, + <- parse until + or - e.g. a++ - b, but do parse e.g. -a 
        DataType parseExpressionLvl1();//pemdas 1  == != >= <= > <, <- parse until compare e.g. a + b + c > d
        DataType parseExpressionLvl0();//pemdas 0  () <- parse as much as possible, e.g. (a + b), first parse until && or ||, e.g. a == b + c && d, then also handles && and ||

        std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> parseCompareExpression(DataType lhs);//returns <trueblock, falseblock> and parseDestination being the end block
        std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> parseCondition();//returns <trueblock, falseblock> and parseDestination being the end block

        std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> parseConditionLvl1();//pemdas 1, parse until || or ?
        std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> parseConditionLvl0();//pemdas 0, parse as much as possible

        DataType parseTernary();//asumes top of stack (TOS) == 1 for true, 0 for false.
        DataType parseConstant(std::string name);
        DataType parseMethodCall(std::string name);
        
        void parseLabel(std::string labelName);
        void parseDeclaration(DataType type);

        void parseReturn();
        void parseDo();
        void parseIf();
        void parseWhile();
        void parseFor();
        void parseGoto();
        void parseBreak();
        void parseContinue();

        void parseJumpInstruction(uint8_t opCode);
        void parseConstantInstruction(uint8_t opCode);//an instruction that uses a constant: LDC_W, INVOKEVIRTUAL, TAILCALL
        void parseVariableInstruction(uint8_t opCode);
        void parseAssembly();
        void parseIdentifierStatement(std::string identifier, bool parseStatementEnd);

        void parseCompilerDirective(std::string directive);
        void parsePrintDirective(std::string str);

        void parseStatement(bool parseStatementEnd = true);
        void parseStatements();

        uint64_t uniqueBlockID = 0;//used to ensure unique labels for BasicBlocks in the code

        std::list<BasicBlock>::iterator parseDestination;
        std::list<BasicBlock> code;
        uint16_t constantsIndex = 0;//the index in the constants array which holds the start address of the function. In INVOKEVIRTUAL, the argument is this value
};

char toChar(Token identifierToken){//reads a constant value, the variableToken is not a variable, method or constant. Instead it is char, so 1 char or \n, \t \a etc
    if(identifierToken.getType() != IDENTIFIER){
        throw "Internal error, expected an identifier token";
    }
    std::string str = identifierToken.getValue();

    if(str.size() == 1){
        return str.front();
    }
    if(str.empty()){
        throw "Cannot read a constant character";
    }
    if(str.front() != '\\'){
        throw "Escape sequences must start with: \\";
    }
    switch(str.at(1)){
        case 'a':{
            return '\a';
        }
        case 'b':{
            return '\b';
        }
        case 'f':{
            return '\f';
        }
        case 'n':{
            return '\n';
        }
        case 'r':{
            return '\r';
        }
        case 't':{
            return '\t';
        }
        case 'v':{
            return '\v';
        }
        case '\\':{
            return '\\';//return a single backslash
        }
        case '\'':{
            return '\'';
        }
        case '0':{
            return '\0';
        }
        case '\"':{
            return '\"';
        }

        case 'x':{
            if(str.length() != 4){
                throw "Hex encoded characters should always consist of 4 characters, e.g. \x00";
            }
            try{
                size_t end;
                int tmp = std::stoi(str.substr(2), &end, 16);
                if(end != 2){
                    throw "Failed to read the last character in hex encoded character. Use e.g. \x0f";
                }
                return (char)tmp;
            }
            catch(const std::exception& e){
                throw "Failed to read hex encoded character. Use e.g. \x0f";
            }
            return '\0';//never happens
        }
        default:{
            throw "Unexpected escape character";
        }
    }
    return '\0';//never happens
}

int32_t toValue(Token literalToken){//reads a constant value, the literalToken is not a variable, method or constant. Instead it is i32 in decimal, hex or binary
    
    if(literalToken.getType() != IDENTIFIER){
        throw "Internal error, expected a literal";
    }
    std::string str = literalToken.getValue();
    int64_t result = 0;//note we have a bigger size
    size_t end;

    try{
        if(str.size() > 2 && ((str.substr(0, 2) == "0x") || str.substr(0, 2) == "0X")){
            str = str.substr(2);
            result = std::stoll(str, &end, 16);
        }
        else if(str.size() > 2 && (str.substr(0, 2) == "0b") || str.substr(0, 2) == "0B"){
            str = str.substr(2);
            result = std::stoll(str, &end, 2);
        }
        else{
            result = std::stoll(str, &end, 10);

            if(result > INT32_MAX){
                throw "That value is too big to fit in a value of type i32";
            }
            if(result < INT32_MIN){
                throw "That value is too negative to fit in a value of type i32";
            }
        }
    }
    catch(const std::exception& e ){
        throw "Cannot read that value. Make sure it is decimal (123), hex (0x12AB), or binary (0b0010)";
    }
    if(end != str.size()){
        std::cerr << "str: " << str << " end: " << end << " str size; " << str.size() << std::endl;
        throw "There are unreadable characters after the value. Make sure it is decimal (...), hex (0x...), or binary (0b...)";
    }
    if(result > UINT32_MAX || result < INT32_MIN){//unsigned max because in hex, the value can be above int32 max
        throw "That value is too large to fit in a value of type i32";
    }
    return result;
}

void addNewConstant(DataType type, std::string name, int32_t value){
    if(constants.count(name) != 0){
        throw "There is already another constant with that name";
    }
    if(constantValues.size() >= UINT16_MAX){
        throw "Too many constants declared";
    }
    uint16_t constantIndex = constantValues.size();
    constants.insert({name, {constantIndex, type}});
    constantValues.push_back(value);
}

bool Method::signatureMatch(const Method& rhs){
    if(this->name != rhs.name){
        return false;
    }
    if(this->arguments.size() != rhs.arguments.size()){
        return false;
    }
    for(int i = 0; i < this->arguments.size(); i++){
        if(this->arguments.at(i).type != rhs.arguments.at(i).type){
            return false;
        }
    }
    return true;
}

bool Method::returnTypeMatch(const Method& rhs){
    return returnType == rhs.returnType;
}

DataType Method::getType(uint16_t variableIndex){
    if(variableIndex >= arguments.size() + variables.size()){
        throw "Internal error, tried to find the type of a nonexistent variable";
    }
    if(variableIndex >= arguments.size()){
        return variables.at(variableIndex - arguments.size()).type;
    }
    return arguments.at(variableIndex).type;
}

uint16_t Method::getVariableOrArgument(std::string name, bool& found){
    //seach from inner scope to outer scope

    for(size_t i = variables.size(); i > 0; i--){
        if(variables.at(i - 1).name == name){
            found = true;
            if(i - 1 + arguments.size() > UINT16_MAX){
                throw "Internal error, too many variables";
            }
            return i - 1 + arguments.size();
        }
    }
    for(size_t i = 0; i < arguments.size(); i++){
        if(arguments.at(i).name == name){
            found = true;

            if(i > UINT16_MAX){
                throw "Internal error, too many arguments";
            }
            return i;
        }
    }
    found = false;
    return 0;
}

uint16_t Method::addVariable(Variable v){

    //first, find if variable exists
    bool found = false;
    uint16_t index = getVariableOrArgument(v.name, found);

    if(found){
        if(scopeStack.empty()){
            throw "Internal error, there is no scope";
        }
        size_t scopeStart = scopeStack.top();
        if(index - arguments.size() >= scopeStart){
            throw "That variable already exists in this scope";
        }
    }
    if(variables.size() + arguments.size() >= UINT16_MAX){
        throw "Too many variables in this method";
    }
    if(isMain() && (variables.size() >= 256)){
        throw "Too many variables in the main method, at most 256 allowed";
    }
    variables.push_back(v);
    maxVariables = std::max(maxVariables, variables.size());
    return variables.size() + arguments.size() -1;
}

void Method::startNewScope(){
    scopeStack.push(variables.size());
}
    
void Method::endScope(){
    if(scopeStack.empty()){
        throw "Internal error, closing nonexistent scope";
    }
    size_t newSize = scopeStack.top();

    if(variables.size() < newSize){
        throw "Internal error, scope out of sync with variables";
    }
    variables.resize(newSize);
    scopeStack.pop();
}

bool Method::isLiteral(Token t){
    if(t.getType() != IDENTIFIER){
        return false;
    }
    bool found = false;
    getVariableOrArgument(t.getValue(), found);
    
    if(found){
        return false;
    }
    if(constants.count(t.getValue()) != 0){
        return false;
    }
    for(Method m : methods){
        if(t.getValue() == m.name){
            return false;
        }
    }
    return true;
}

std::list<BasicBlock>::iterator Method::appendBasicBlock(std::string label){
    parseDestination = code.insert(std::next(parseDestination), BasicBlock(label));
    return parseDestination;
}

DataType Method::parseExpressionLvl2(){
    //here, parse as much as possible of any type:
    // true/false, 
    //hex, binary, decimal, character literals, 
    //constants, 
    //variables/arguments, 
    //method calls, 
    //negation (-a), 
    //in (for input), 
    //brackets: (expression),
    // increment/decrement (prefix and postfix) (a++)

    Token t = getNextToken({TRUE, FALSE, SINGLE_QUOTE, PLUS, MINUS, CURVE_OPEN, IDENTIFIER, IN, INCREMENT, DECREMENT});

    switch(t.getType()){
        case TRUE:{
            parseDestination->addInstruction(OP_BIPUSH, 0x1);
            return TYPE_BOOL;
        }
        case FALSE:{
            parseDestination->addInstruction(OP_BIPUSH, 0x0);
            return TYPE_BOOL;
        }

        case SINGLE_QUOTE:{
            char c = toChar(getNextToken({IDENTIFIER}));
            getNextToken({SINGLE_QUOTE});
            parseDestination->addInstruction(OP_BIPUSH, c);
            return TYPE_I32;
        }
        case PLUS:{
            DataType type = parseExpressionLvl2();

            if(type != TYPE_I32){
                throw "Can only do that operation on values with type i32";
            }
            return TYPE_I32;
        }
        case MINUS:{
            if(isLiteral(peekNextToken())){
                int32_t value = -toValue(getNextToken());

                if(fitsI8(value)){
                    parseDestination->addInstruction(OP_BIPUSH, value);
                }
                else{
                    std::string name = "expression_constant_" + std::to_string(constants.size());
                    addNewConstant(TYPE_I32, name, value);
                    parseDestination->addInstruction(OP_LDC_W, constants.at(name).first);
                }
            }
            else{
                parseDestination->addInstruction(OP_BIPUSH, 0);
                DataType type = parseExpressionLvl2();

                if(type != TYPE_I32){
                    throw "Can only take the negative of values with type i32";
                }
                parseDestination->addInstruction(OP_ISUB);
            }
            return TYPE_I32;
        }
        case CURVE_OPEN:{
            DataType result = parseExpressionLvl0();
            getNextToken({CURVE_CLOSE});
            return result;
        }
        case IDENTIFIER:{
            if(peekNextToken().getType() == CURVE_OPEN){
                return parseMethodCall(t.getValue());
            }
            if(constants.count("user_defined_constant_" + t.getValue()) != 0){
                return parseConstant("user_defined_constant_" + t.getValue());
            }
            bool found = false;
            uint16_t index = getVariableOrArgument(t.getValue(), found);

            if(found){
                parseDestination->addInstruction(OP_ILOAD, index);//addInstruction also handles wide instruction for big index values

                if(peekNextToken().getType() == INCREMENT){
                    getNextToken();
                    parseDestination->addInstruction(OP_IINC, index, 1);
                }
                else if(peekNextToken().getType() == DECREMENT){
                    getNextToken();
                    parseDestination->addInstruction(OP_IINC, index, -1);
                }
                return getType(index);
            }
            int32_t value = toValue(t);

            if(fitsI8(value)){
                parseDestination->addInstruction(OP_BIPUSH, value);
            }
            else{
                std::string name = "expression_constant_" + std::to_string(constants.size());
                addNewConstant(TYPE_I32, name, value);
                parseDestination->addInstruction(OP_LDC_W, constants.at(name).first);
            }
            return TYPE_I32;//it must be a literal (hard coded) value
        }
        case IN:{
            parseDestination->addInstruction(OP_IN);
            return TYPE_I32;
        }
        case INCREMENT:{//++var, meaning first increment, then use, also see var++
            Token variable = getNextToken({IDENTIFIER});
            bool found = false;
            uint16_t index = getVariableOrArgument(variable.getValue(), found);
            
            if(!found){
                throw "Undefined variable";
            }
            parseDestination->addInstruction(OP_IINC, index, 1);
            parseDestination->addInstruction(OP_ILOAD, index);
            return TYPE_I32;
        }
        case DECREMENT:{//--var, meaning first decrement, then use, also see var--
            Token variable = getNextToken({IDENTIFIER});
            bool found = false;
            uint16_t index = getVariableOrArgument(variable.getValue(), found);
            
            if(!found){
                throw "Undefined variable";
            }
            parseDestination->addInstruction(OP_IINC, index, -1);
            parseDestination->addInstruction(OP_ILOAD, index);
            return TYPE_I32;
        }
    }
    throw "Unexpected syntax";
}

DataType Method::parseExpressionLvl1(){
    DataType lhs = parseExpressionLvl2();
    Token next = peekNextToken();

    while(!next.isEndOfExpression() && !next.isCompareToken() && next.getType() != BOOLEAN_AND && next.getType() != BOOLEAN_OR && next.getType() != TERNARY){
        getNextToken();//consume the operator
        if(next.getType() == LABEL){
            throw "Internal error, did not expect a label";
        }
        DataType rhs = parseExpressionLvl2();

        if(lhs != rhs || lhs != TYPE_I32){
            throw "This calculation only works if both sides are of type i32";
        }
        switch(next.getType()){
            case PLUS:{
                parseDestination->addInstruction(OP_IADD);
                break;
            }
            case MINUS:{
                parseDestination->addInstruction(OP_ISUB);
                break;
            }
            case AND:{
                parseDestination->addInstruction(OP_IAND);
                break;
            }
            case OR:{
                parseDestination->addInstruction(OP_IOR);
                break;
            }
            default:{
                throw "Unexpected syntax. Use +, -, & or |";
            }
        }
        next = peekNextToken();
    }
    return lhs;
}

DataType Method::parseExpressionLvl0(){
    DataType lhs = parseExpressionLvl1();
    //cases: lhs == ... (or !=, >= <= > <)
    // lhs == rhs ? ... : ...
    // lhs == rhs && ... ? ... : ...
    // lhs && ...
    // lhs || ...
    // lhs ? .... : ...

    Token next = peekNextToken();

    //handle ternary type (1/2) here (for cases such as: true ? a : b;)
    if(next.getType() == TERNARY){
        return parseTernary();
    }
    std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> trueFalse = {parseDestination, parseDestination};
    std::list<BasicBlock>::iterator end = parseDestination;   

    bool endSet = false;
    bool isCompare = false;//means that the lhs of && or || is a compare (i.e. trueFalse can be used.)
    std::string END_LABEL;

    //handle && and || and ?
    while(!next.isEndOfExpression()){
        isCompare = false;
        
        //the following values only used if isCompare == false
        std::list<BasicBlock>::iterator condition = parseDestination;
               
        if(next.isCompareToken()){
            //handle compares
            isCompare = true;
            trueFalse = parseCompareExpression(lhs);
            next = peekNextToken();
            lhs = TYPE_BOOL;

            if(!endSet){
                end = parseDestination;
                END_LABEL = end->getLabel();
                assert(!END_LABEL.empty());
                endSet = true;
            }
        }
        else if(!endSet){
            trueFalse.first = appendBasicBlock("continue_" + std::to_string(uniqueBlockID++));
            std::list<BasicBlock>::iterator gotoBlock = appendBasicBlock("goto_" + std::to_string(uniqueBlockID++));
            trueFalse.second = appendBasicBlock("jump_" + std::to_string(uniqueBlockID++));
            END_LABEL = "end_" + std::to_string(uniqueBlockID++);
            assert(!END_LABEL.empty());
            end = appendBasicBlock(END_LABEL);
            parseDestination = condition;
            gotoBlock->addJumpInstruction(OP_GOTO, END_LABEL);
            endSet = true;
        }
        assert(endSet);
        assert(!END_LABEL.empty());
        if(next.getType() == BOOLEAN_AND || next.getType() == BOOLEAN_OR){
            getNextToken();//consume the && or ||
            
            if(lhs != TYPE_BOOL){
                throw "Boolean AND and boolean OR only work on values of type bool";
            }
            if(!isCompare){
                condition->addJumpInstruction(OP_IFEQ, trueFalse.second->getLabel());
            }

            if(next.getType() == BOOLEAN_AND){
                //here, setup new trueFalse.
                parseDestination = trueFalse.first;//only continue with rhs of && if lhs == true
                condition = parseDestination;
                trueFalse.first = appendBasicBlock("continue_" + std::to_string(uniqueBlockID++));
                parseDestination = condition;

                lhs = parseExpressionLvl1();
                next = peekNextToken();

                if(next.isCompareToken()){
                    trueFalse.second->addInstruction(OP_BIPUSH, 0x0);
                }
            }
            else{//must be BOOLEAN_OR
                trueFalse.first->addInstruction(OP_BIPUSH, 0x01);//add true
                parseDestination = trueFalse.second;
                std::list<BasicBlock>::iterator tmp = parseDestination;
                //setup new true and false blocks
                
                trueFalse.first = appendBasicBlock("continue_" + std::to_string(uniqueBlockID++));
                assert(endSet);
                assert(!END_LABEL.empty());
                appendBasicBlock("goto_" + std::to_string(uniqueBlockID++))->addJumpInstruction(OP_GOTO, END_LABEL);
                trueFalse.second = appendBasicBlock("jump_" + std::to_string(uniqueBlockID++));
                parseDestination = tmp;

                lhs = parseExpressionLvl1();
                next = peekNextToken();
            }
            
            continue;
        }
        //two things: endSet and isCompare. set the end block once. Update trueFalse each iteration based on isCompare

       
        //handle &&, || and ternary


        //e.g. a && b == c && d == e
        //becomeas a && ((b ==c) && (d == e))

        //handle ternary type (2/2) here (for cases such as: true == true ? a : b;)

        else if(next.getType() == TERNARY){
            getNextToken();//consume the ?

            if(lhs != TYPE_BOOL){
                throw "The ternary operator can only be used on values of type bool";
            }
            parseDestination = trueFalse.first;
            lhs = parseExpression();

            if(getNextToken().getType() != LABEL){
                throw "Expected a colon (:) to separate both options in a ternary operator";
            }
            parseDestination = trueFalse.second;
            DataType rhs = parseExpression();

            if(lhs != rhs){
                throw "Both options in a ternary operator must be of the same type";
            }
            parseDestination = end;
            return lhs;

        }
        else if(!next.isCompareToken() && !next.isEndOfExpression()){
            throw "Unexpected expression syntax";
        }
        next = peekNextToken();
    }

    if(endSet){//add 1 for true, 0 for false

        if(isCompare){
            trueFalse.first->addInstruction(OP_BIPUSH, 0x1);
        }
        trueFalse.second->addInstruction(OP_BIPUSH, 0x0);
    }
    parseDestination = end;
    return lhs;
}

DataType Method::parseExpression(){//never returns void, as that would make no sense, does same as parseCondition, but pushes result to stack instead.
    return parseExpressionLvl0();
}

DataType Method::parseTernary(){//parses right after the condition. Assumes TOS is 1 for true, 0 for false.
    const std::string CONTINUE_LABEL = "continue_" + std::to_string(uniqueBlockID++);
    const std::string GOTO_LABEL = "goto_" + std::to_string(uniqueBlockID++);
    const std::string JUMP_LABEL = "jump_" + std::to_string(uniqueBlockID++);
    const std::string END_LABEL = "end_" + std::to_string(uniqueBlockID++);
    
    std::list<BasicBlock>::iterator previousDestination = parseDestination;
    std::list<BasicBlock>::iterator trueBranch = appendBasicBlock(CONTINUE_LABEL);
    std::list<BasicBlock>::iterator gotoBlock = appendBasicBlock(GOTO_LABEL);
    std::list<BasicBlock>::iterator falseBranch = appendBasicBlock(JUMP_LABEL);//like in source code, false after true
    std::list<BasicBlock>::iterator end = appendBasicBlock(END_LABEL);
    gotoBlock->addJumpInstruction(OP_GOTO, END_LABEL);

    previousDestination->addJumpInstruction(OP_IFEQ, JUMP_LABEL);
    parseDestination = trueBranch;

    getNextToken();//consume the TERNARY
    DataType ifTrue = parseExpression();

    if(getNextToken().getType() != LABEL){
        throw "Expected a colon (:) to separate both options in a ternary operator";
    }
    parseDestination = falseBranch;
    DataType ifFalse = parseExpression();

    if(ifTrue != ifFalse){
        throw "Both options in a ternary operator must be of the same type";
    }
    parseDestination = end;
    return ifTrue;
}

DataType Method::parseMethodCall(std::string name){
    getNextToken({CURVE_OPEN});

    //first, parse all arguments
    parseDestination->addInstruction(OP_BIPUSH, 0x0);//for objref
    Token next = peekNextToken();
    std::vector<Variable> arguments;

    while(next.getType() != CURVE_CLOSE){
        DataType type = parseExpression();
        arguments.push_back(Variable("", type));
        
        next = peekNextToken();//consume comma or curve close

        if(next.getType() == COMMA){
            getNextToken();//consume comma
        }
    }
    getNextToken();//consume curve close
    Method tmp(TYPE_I32, name, arguments, 0);//placeholder values (except name and arguments to find the matching method)

    if(tmp.isMain()){
        throw "The main method cannot be called";
    }

    for(const Method& m : methods){

        if(tmp.signatureMatch(m)){
            parseDestination->addInstruction(OP_INVOKEVIRTUAL, m.constantsIndex);
            return m.returnType;
        }
    }
    //no matching method, wrong arguments or wrong name?
    for(const Method& m : methods){
        if(m.name == name){
            throw "Incompatible argument types";
        }
    }
    throw "Unknown method";
}

std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> Method::parseCompareExpression(DataType lhs){//assuming lhs of the compare is pushed on the stack and the next token is a compare token
    TokenType compareOp = getNextToken({COMPARE, NOT_COMPARE, SMALLER, BIGGER, SMALLER_EQUAL, BIGGER_EQUAL}).getType();
    DataType rhs = parseExpressionLvl1();

    if(lhs != rhs){
        throw "Cannot do this operation because the types are different";
    }
    if(lhs != TYPE_BOOL && lhs != TYPE_I32){
        throw "Can only calculate with values of type bool or type i32";
    }
    const std::string CONTINUE_LABEL = "continue_" + std::to_string(uniqueBlockID++);
    const std::string GOTO_LABEL = "goto_" + std::to_string(uniqueBlockID++);
    const std::string JUMP_LABEL = "jump_" + std::to_string(uniqueBlockID++);
    const std::string END_LABEL = "end_" + std::to_string(uniqueBlockID++);
    
    std::list<BasicBlock>::iterator previousDestination = parseDestination;
    std::list<BasicBlock>::iterator falseBranch = appendBasicBlock(CONTINUE_LABEL);
    std::list<BasicBlock>::iterator gotoBranch = appendBasicBlock(GOTO_LABEL);
    std::list<BasicBlock>::iterator trueBranch = appendBasicBlock(JUMP_LABEL);
    std::list<BasicBlock>::iterator end = appendBasicBlock(END_LABEL);

    gotoBranch->addJumpInstruction(OP_GOTO, END_LABEL);

    //condition, falseBranch, goto, trueBranch, end

    parseDestination = previousDestination;

    switch(compareOp){
        case NOT_COMPARE:{//A != B == !(A == B)
            std::swap(trueBranch, falseBranch);
        }
        case COMPARE:{//A == B   //if true, then jump
            parseDestination->addJumpInstruction(OP_ICMPEQ, JUMP_LABEL);
            break;
        }
        case SMALLER_EQUAL:{//A <= B == !(A > B)
            std::swap(trueBranch, falseBranch);
        }
        case BIGGER:{//A > B == B < A
            parseDestination->addInstruction(OP_SWAP); 
        }
        case SMALLER:{//A < B == !A >= B 
            std::swap(trueBranch, falseBranch);
        }
        case BIGGER_EQUAL:{//A >= B     //if true, then jump
            //before: [condition] [false] [goto end] [true] [end] (assuming no truefalse relabel)
            //after: [condition] [same sign] [b negative] [pop] [false] [goto end] [true] [end]    

            const std::string SAME_SIGN_LABEL = "same_sign_" + std::to_string(uniqueBlockID++);
            const std::string B_NEGATIVE_LABEL = "b_negative_" + std::to_string(uniqueBlockID++);
            const std::string POP_LABEL = "pop_" + std::to_string(uniqueBlockID++);

            parseDestination->addInstruction(OP_DUP);//stack: [...][a][b] <- TOS, after: [...][a][b][b]
            parseDestination->addJumpInstruction(OP_IFLT, B_NEGATIVE_LABEL);
            parseDestination->addInstruction(OP_SWAP);
            parseDestination->addInstruction(OP_DUP);
            parseDestination->addJumpInstruction(OP_IFLT, POP_LABEL);//b > 0 but a < 0, clean stack, then fall through to false

            appendBasicBlock(SAME_SIGN_LABEL);//both > 0 or both < 0, stack: [...][a][b]
            parseDestination->addInstruction(OP_SWAP);
            parseDestination->addInstruction(OP_ISUB);//if a and b have different sign, subtraction can overflow, e.g. INT_MIN -1 == 0
            parseDestination->addJumpInstruction(OP_IFLT, CONTINUE_LABEL);//if the difference is > 0, so a < b, goto false
            parseDestination->addJumpInstruction(OP_GOTO, JUMP_LABEL);//goto true

            appendBasicBlock(B_NEGATIVE_LABEL);//b < 0, stack: [...][a][b]
            parseDestination->addInstruction(OP_SWAP);
            parseDestination->addInstruction(OP_DUP); 
            parseDestination->addJumpInstruction(OP_IFLT, SAME_SIGN_LABEL);//jump if a is also < 0
            parseDestination->addInstruction(OP_POP);
            parseDestination->addInstruction(OP_POP);
            parseDestination->addJumpInstruction(OP_GOTO, JUMP_LABEL);//b < 0 but a >= 0, goto true

            appendBasicBlock(POP_LABEL);//false, but with trash on the stack: [...][b][a]
            parseDestination->addInstruction(OP_POP);
            parseDestination->addInstruction(OP_POP);
            //fall through to false block (at CONTINUE_LABEL)

            if(lhs == TYPE_BOOL){
                throw "Cannot use this comparison for boolean types";
            }
            break;
        }
        default:{
            throw "Internal error, unknown type of compare";
        }
    }
    parseDestination = end;
    return {trueBranch, falseBranch};
}

DataType Method::parseConstant(std::string name){
    assert(constants.count(name) != 0);
    std::pair<uint16_t, DataType> locationAndType = constants.at(name);

    parseDestination->addInstruction(OP_LDC_W, locationAndType.first);
    return locationAndType.second;
}

void Method::define(){
    assert(!isDefined());

    if(isMain()){
        arguments.clear();
    }

    code.push_back(BasicBlock("method_start"));
    parseDestination = code.begin();
    bool endsWithReturn = false;

    while(peekNextToken().getType() != CURLY_CLOSE){
        endsWithReturn = peekNextToken().getType() == RETURN;
        parseStatement();
    }
    if(!endsWithReturn){
        if(returnType != TYPE_VOID){
            throw "All methods that are not of type void should end with a return statement";
        }
        else{
            if(isMain()){
                parseDestination->addInstruction(OP_HALT);
            }
            else{
                parseDestination->addInstruction(OP_BIPUSH, 0);
                parseDestination->addInstruction(OP_IRETURN);
            }
        }
    }
    getNextToken({CURLY_CLOSE});
    std::string uniqueName = "method_" + this->name + std::to_string(this->constantsIndex);
    addNewConstant(TYPE_I32, uniqueName, 0);//there can be multiple methods with the same name. They differ by arguments.

    if(!isDefined()){
        throw "Internal error, expected method to be defined";
    }
}

size_t Method::size(){
    size_t result = 0;

    for(BasicBlock block : code){
        result += block.size();
    }
    return result;
}

void Method::parseLabel(std::string labelName){
    std::string name = "user_defined_" + labelName;

    for(BasicBlock& block : code){
        
        if(block.getLabel() == name){
            throw "That label is already defined";
        }
    }
    appendBasicBlock(name);
    getNextToken({LABEL});
}

void Method::parseDeclaration(DataType type){
    std::string name = getNextIdentifier();
    uint16_t variableIndex = addVariable(Variable(name, type));
    //expect: [type] [name] = [expression] ;
    // or  [type] [name] ;

    if(peekNextToken({STATEMENT_END, EQUALS}).getType() == STATEMENT_END){
        return;
    }
    getNextToken();
    DataType expressionType = parseExpression();
    
    
    if(type != expressionType){
        throw "Make sure both values have the same type";
    }
    parseDestination->addInstruction(OP_ISTORE, variableIndex);
}

std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> Method::parseConditionLvl1(){//only parses compare and &&, stops at || and ?
    std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> trueFalse = {parseDestination, parseDestination};
    std::list<BasicBlock>::iterator end = parseDestination;
    std::vector<std::list<BasicBlock>::iterator> falseBlocks;//at the end, add gotos to the final false block

    bool endSet = false;
    Token next = peekNextToken();

    do{
        next = peekNextToken();

        if(next.getType() == CURVE_OPEN){
            getNextToken();
            trueFalse = parseCondition();

            if(getNextToken().getType() != CURVE_CLOSE){
                throw "Expected a closing bracket after this condition";
            }
        }
        else{
            DataType lhs = parseExpressionLvl1();
            next = peekNextToken();
        
            if(next.isCompareToken()){
                trueFalse = parseCompareExpression(lhs);
            }
            else{
                if(lhs != TYPE_BOOL){
                    throw "Expected an expression of type bool";
                }
                //a is bool, e.g. if(true)
                std::list<BasicBlock>::iterator condition = parseDestination;
                
                std::list<BasicBlock>::iterator trueBranch = appendBasicBlock("trueBlock_" + std::to_string(uniqueBlockID++));
                std::list<BasicBlock>::iterator gotoBlock = appendBasicBlock("goto_" + std::to_string(uniqueBlockID++));
                std::list<BasicBlock>::iterator falseBranch = appendBasicBlock("falseBlock_" + std::to_string(uniqueBlockID++));
                std::list<BasicBlock>::iterator endBlock = appendBasicBlock("end_" + std::to_string(uniqueBlockID++));
                condition->addJumpInstruction(OP_IFEQ, falseBranch->getLabel());
                gotoBlock->addJumpInstruction(OP_GOTO, endBlock->getLabel());
                trueFalse = {trueBranch, falseBranch};
                parseDestination = endBlock;
            }

        }
        if(!endSet){
            end = parseDestination;
            endSet = true;
        }

        next = peekNextToken();

        if(next.getType() == BOOLEAN_AND){
            getNextToken();
            falseBlocks.push_back(trueFalse.second);
            parseDestination = trueFalse.first;
        }

        //here can be &&, ||, ? or end of condition, trueFalse is set.
        
    }while(next.getType() == BOOLEAN_AND);

    std::string falseLabel = trueFalse.second->getLabel();
    parseDestination = end;

    for(std::list<BasicBlock>::iterator falseBlock : falseBlocks){
        falseBlock->addJumpInstruction(OP_GOTO, falseLabel);
    }
    return trueFalse;
}

std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> Method::parseConditionLvl0(){//parses everything
    std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> trueFalse = {parseDestination, parseDestination};
    std::list<BasicBlock>::iterator end = parseDestination;
    std::vector<std::list<BasicBlock>::iterator> trueBlocks;//at the end, add gotos to the final true block

    bool endSet = false;
    Token next = peekNextToken();

    do{
        trueFalse = parseConditionLvl1();

        if(!endSet){
            end = parseDestination;
            endSet = true;
        }
        next = peekNextToken();

        if(next.getType() == BOOLEAN_OR){
            getNextToken();
            trueBlocks.push_back(trueFalse.first);
            parseDestination = trueFalse.second;
        }
        //here can be ||, ? or end of condition, trueFalse is set.
    }while(next.getType() == BOOLEAN_OR);

    assert(endSet);

    std::string trueLabel = trueFalse.first->getLabel();

    for(std::list<BasicBlock>::iterator trueBlock : trueBlocks){
        trueBlock->addJumpInstruction(OP_GOTO, trueLabel);
    }
    if(peekNextToken().getType() == TERNARY){
        //nice, now we have e.g. if(a ? false : true)
        getNextToken();

        parseDestination = trueFalse.first;
        DataType ifTrue = parseExpression();
        if(getNextToken().getType() != LABEL){
            throw "Expected a colon (:) to separate both options in a ternary operator";
        }
        DataType ifFalse = parseExpression();

        if(ifTrue != TYPE_BOOL || ifFalse != TYPE_BOOL){
            throw "Both options in this ternary must be of type bool";
        }
        std::list<BasicBlock>::iterator condition = parseDestination;
        std::list<BasicBlock>::iterator trueBranch = appendBasicBlock("trueBlock_" + std::to_string(uniqueBlockID++));
        std::list<BasicBlock>::iterator gotoBlock = appendBasicBlock("goto_" + std::to_string(uniqueBlockID++));
        std::list<BasicBlock>::iterator falseBranch = appendBasicBlock("falseBlock_" + std::to_string(uniqueBlockID++));
        std::list<BasicBlock>::iterator endBlock = appendBasicBlock("end_" + std::to_string(uniqueBlockID++));
        condition->addJumpInstruction(OP_IFEQ, falseBranch->getLabel());
        gotoBlock->addJumpInstruction(OP_GOTO, endBlock->getLabel());

        parseDestination = endBlock;
        return {trueBranch, falseBranch};
    }
    parseDestination = end;
    return trueFalse;
}

std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> Method::parseCondition(){
    return parseConditionLvl0();
}

void Method::parseReturn(){
    if(returnType == TYPE_VOID){
        if(isMain()){
            parseDestination->addInstruction(OP_HALT);
            if(!peekNextToken().isEndOfExpression()){
                throw "Methods of type void should not return anything";
            }
            return;
        }
        else{
            parseDestination->addInstruction(OP_BIPUSH, 0);

            if(!peekNextToken().isEndOfExpression()){
                throw "Methods of type void should not return anything";
            }
        }
    }
    else{
        DataType type = parseExpression();
        if(type != returnType){
            throw "The type must be the same as the method type";
        }
    }
    parseDestination->addInstruction(OP_IRETURN);
}

void Method::parseDo(){
    const std::string HEADER_LABEL = "do_while_header_" + std::to_string(uniqueBlockID++);
    const std::string LOOP_LABEL = "do_while_body_" + std::to_string(uniqueBlockID++);
    const std::string CONDITION_LABEL = "do_while_condition_" + std::to_string(uniqueBlockID++);
    const std::string END_LABEL = "do_while_end_" + std::to_string(uniqueBlockID++);


    appendBasicBlock(HEADER_LABEL);
    std::list<BasicBlock>::iterator loopBody = appendBasicBlock(LOOP_LABEL);
    std::list<BasicBlock>::iterator condition = appendBasicBlock(CONDITION_LABEL);
    std::list<BasicBlock>::iterator end = appendBasicBlock(END_LABEL);

    parseDestination = loopBody;
    parseStatements();
    parseDestination = condition;
    getNextToken({WHILE});
    getNextToken({CURVE_OPEN});
    std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> trueFalse = parseCondition();//creates: previous code, condition][true or false aka continue] [goto end] [true or false aka jump][end]
    getNextToken({CURVE_CLOSE});
    
    if(std::prev(trueFalse.first)->getLabel().find("goto_") == 0){//the trueblock is the jump block, we avoid 1 goto per iteration by making the goto directly to the loop body
        loopBody->relabel(trueFalse.first->getLabel());
        code.erase(trueFalse.first);
    }
    else{//the trueblock is probably fall through, e.g. in [condition] [true] [goto end] [false] [end]
        trueFalse.first->addJumpInstruction(OP_GOTO, LOOP_LABEL);
    }
    parseDestination = end;
}

void Method::parseIf(){
    getNextToken({CURVE_OPEN});
    std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> trueFalse = parseCondition();
    getNextToken({CURVE_CLOSE});
    std::list<BasicBlock>::iterator end = parseDestination;
    parseDestination = trueFalse.first;
    parseStatements();    

    if(peekNextToken().getType() == ELSE){
        parseDestination = trueFalse.second;
        getNextToken();//consume the else
        parseStatements();
    }
    parseDestination = end;
}

void Method::parseWhile(){
    getNextToken({CURVE_OPEN});
    const std::string CONDITION_LABEL = "while_header_" + std::to_string(uniqueBlockID++);
    appendBasicBlock(CONDITION_LABEL);
    std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> trueFalse = parseCondition();
    getNextToken({CURVE_CLOSE});

    //here add while end for break;
    appendBasicBlock("while_end_" + std::to_string(uniqueBlockID++));
    std::list<BasicBlock>::iterator end = parseDestination;
    parseDestination = trueFalse.first;
    parseStatements();
    parseDestination->addJumpInstruction(OP_GOTO, CONDITION_LABEL);

    parseDestination = end;
}

void Method::parseFor(){
    getNextToken({CURVE_OPEN});
    startNewScope();
    parseStatement();

    const std::string CONDITION_LABEL = "for_header_" + std::to_string(uniqueBlockID++);
    const std::string FOOTER_LABEL = "for_footer_" + std::to_string(uniqueBlockID++);
    const std::string FOR_END_LABEL = "for_end_" + std::to_string(uniqueBlockID++);
    
    appendBasicBlock(CONDITION_LABEL);
    std::pair<std::list<BasicBlock>::iterator, std::list<BasicBlock>::iterator> trueFalse = parseCondition();
    getNextToken({STATEMENT_END});//conditions normally do not end with a STATEMENT_END
    std::list<BasicBlock>::iterator forEnd = appendBasicBlock(FOR_END_LABEL);
    

    parseDestination = trueFalse.first;
    appendBasicBlock(FOOTER_LABEL);
    parseStatement(false);//exceptional case where the statement end is skipped.
    getNextToken({CURVE_CLOSE});
    parseDestination->addJumpInstruction(OP_GOTO, CONDITION_LABEL);
    parseDestination = trueFalse.first;

    if(peekNextToken().getType() != CURLY_OPEN){//cannot use parseStatements directly because that creates a new scope
        parseStatement();
    }
    else{
        getNextToken({CURLY_OPEN});

        while(peekNextToken().getType() != CURLY_CLOSE){
            if(peekNextToken().getType() == CURLY_OPEN){
                parseStatements();
            }
            else{
                parseStatement();
            }
        }
        getNextToken({CURLY_CLOSE});
    }
    parseDestination = forEnd;
    endScope();
}

void Method::parseGoto(){
    std::string label = getNextIdentifier();
    parseDestination->addJumpInstruction(OP_GOTO, "user_defined_" + label);
}

void Method::parseBreak(){

    for(std::list<BasicBlock>::iterator loopEnd = parseDestination; loopEnd != code.end(); loopEnd++){
        if(loopEnd->getLabel().find("while_end_") == 0 || loopEnd->getLabel().find("for_end_") == 0 || loopEnd->getLabel().find("do_while_end_") == 0){
            parseDestination->addJumpInstruction(OP_GOTO, loopEnd->getLabel());
            return;
        }
    }
    throw "Only use the break keyword inside the body of a loop";
}

void Method::parseContinue(){

    //continue in while: go to while header, continue in for: go to for footer, continue in do while: go to do while condition
    //[while header] [while body] [while end]
    //[for header] [for body] [for footer] [for end]
    //[do while header] [do while body/ or true block] [do while condition] [do while end]


    //first, find the header, this signals in which loop we are (there can be nested for loops and while loops)

    std::list<BasicBlock>::iterator header = parseDestination;

    do{
        header--;        
        if(header->getLabel().find("while_header_") == 0){
            parseDestination->addJumpInstruction(OP_GOTO, header->getLabel());
            return;
        }
        if(header->getLabel().find("for_header_") == 0){
            for(std::list<BasicBlock>::iterator footer = parseDestination; footer != code.end(); footer++){
                if(footer->getLabel().find("for_footer_") == 0){
                    parseDestination->addJumpInstruction(OP_GOTO, footer->getLabel());
                    return;
                }
            }
            throw "Internal error, for loop has no footer";
        }
        if(header->getLabel().find("do_while_header_") == 0){
            for(std::list<BasicBlock>::iterator footer = parseDestination; footer != code.end(); footer++){
                if(footer->getLabel().find("do_while_condition_") == 0){
                    parseDestination->addJumpInstruction(OP_GOTO, footer->getLabel());
                    return;
                }
            }
            throw "Internal error, do while loop has no condition";
        }
    }while(header != code.begin());

    throw "Only use the continue keyword inside the body of a loop";
}

void Method::parseJumpInstruction(uint8_t opCode){
    Token t = getNextToken({IDENTIFIER});
    int32_t offset;

    try{//try catch because the label can be undefined at this point
        offset = toValue(t);
    }
    catch(const char* error){
        std::string name = "user_defined_" + t.getValue();
        parseDestination->addJumpInstruction(opCode, name);
        return;
    }
    if(offset < INT16_MIN || offset > INT16_MAX){
        throw "That value is too large to fix in signed 16 bits";
    }
    parseDestination->addInstruction(opCode, (int16_t)offset);
}

void Method::parseConstantInstruction(uint8_t opCode){
    Token t = getNextToken({IDENTIFIER});

    if(isLiteral(t)){
        int32_t constantsIndex = toValue(t);

        if(constantsIndex < 0 || constantsIndex > UINT16_MAX){
            throw "That value does not fit in unsigned 16 bits";
        }
        parseDestination->addInstruction(opCode, (uint16_t)constantsIndex);
    }
    else{//not a number but a method name or constant name
        uint16_t constantsIndex = 0;

        if(opCode == OP_LDC_W){
            if(constants.count(t.getValue()) == 0){
                throw "That constant does not exist";
            }
            std::pair<uint16_t, DataType> constant = constants.at(t.getValue());
            constantsIndex = constant.first;
        }
        else{
            std::string methodName = t.getValue();
            size_t methodsFound = 0;
            
            for(const Method& m : methods){
                if(m.hasName(methodName)){
                    methodsFound++;
                    constantsIndex = m.getConstantsIndex();
                }
            }
            if(methodsFound == 0){
                throw "That function does not exist";
            }
            if(methodsFound > 1){
                throw "There are multiple functions with that name";
            }
        }
        parseDestination->addInstruction(opCode, constantsIndex);
    }
}

void Method::parseVariableInstruction(uint8_t opCode){//opCode can be WIDE
    bool isWide = false;
    
    if(opCode == OP_WIDE){
        isWide = true;
        opCode = toOpCode(getNextIdentifier());
        
        if(!canBeWide(opCode)){
            throw "The WIDE prefix can only be used before IINC, ILOAD and ISTORE";
        }
    }
    uint16_t variableIndex;
    int8_t iincOffset;
    Token t = getNextToken({IDENTIFIER});

    if(isLiteral(t)){
        int32_t value = toValue(t);
        if(value < 0){
            throw "That index cannot be negative";
        }
        if(value > ((isWide)? UINT16_MAX : UINT8_MAX)){
            throw "That index is too big, Use the WIDE prefix for values above 255";
        }
        variableIndex = value;
    }
    else{
        bool found = false;
        variableIndex = getVariableOrArgument(t.getValue(), found);

        if(!found){
            throw "That variable or argument does not exist";
        }
        if(variableIndex > ((isWide)? UINT16_MAX : UINT8_MAX)){
            throw "That variable or argument has a 16 bit index, use the WIDE prefix";
        }
    }
    if(opCode == OP_IINC){
        Token t = getNextToken({IDENTIFIER, SINGLE_QUOTE});  
        if(t.getType() == SINGLE_QUOTE){
            iincOffset = toChar(getNextToken({IDENTIFIER}));
            getNextToken({SINGLE_QUOTE});
        }
        else{
            int32_t value = toValue(t);
            if(value < INT8_MIN || value > INT8_MAX){
                throw "That value does not fit in signed 8 bits";
            }
            iincOffset = value;
        }
    }
    parseDestination->addInstruction(opCode, variableIndex, iincOffset);
}

void Method::parseAssembly(){


    Token next = getNextToken({CURLY_OPEN});

    while((next = getNextToken({IDENTIFIER, IN, OUT, GOTO, CURLY_CLOSE})).getType() != CURLY_CLOSE){

        if(next.getType() == IDENTIFIER && (next.getValue() == "#print" || next.getValue() == "#error")){
            parseCompilerDirective(next.getValue());
            continue;
        }

        if(next.getType() == IDENTIFIER && peekNextToken().getType() == LABEL){
            parseLabel(next.getValue());
            continue;
        }
        uint8_t opCode;

        switch(next.getType()){
            case IDENTIFIER:{
                if(peekNextToken().getType() == LABEL){
                    parseLabel(next.getValue());
                    continue;
                }
                opCode = toOpCode(next.getValue());
                break;
            }
            case IN:{
                opCode = OP_IN;
                break;
            }
            case OUT:{
                opCode = OP_OUT;
                break;
            }
            case GOTO:{
                opCode = OP_GOTO;
                break;
            }
            default:{
                throw "Internal error, unexpected instruction";
            }
        }
        //handle 1 and 2 arg instructions:
        bool instructionAdded = false;

        switch(opCode){
            case OP_BIPUSH:{ //bipush [i8]
                Token t = getNextToken({IDENTIFIER, SINGLE_QUOTE});
                int32_t value;

                if(t.getType() == SINGLE_QUOTE){
                    value = toChar(getNextToken({IDENTIFIER}));
                    getNextToken({SINGLE_QUOTE});
                }
                else{
                    value = toValue(t);
                }
                if(value < INT8_MIN || value > INT8_MAX){
                    throw "That value is too large to fit in signed 8 bits";
                }
                parseDestination->addInstruction(OP_BIPUSH, (int8_t)value);
                instructionAdded = true;
                break;
            }
            case OP_GOTO://goto [label or i16]
            case OP_IFEQ://ifeq [label or i16]
            case OP_IFLT://iflt [label or i16]
            case OP_ICMPEQ:{//icmpeq [label or i16]
                parseJumpInstruction(opCode);
                instructionAdded = true;
                break;
            }
            case OP_INVOKEVIRTUAL://invokevirtual [method or u16]
            case OP_LDC_W://ldc_w [constant or u16]
            case OP_TAILCALL:{//tailcall [method or u16]
                parseConstantInstruction(opCode);
                instructionAdded = true;
                break;
            }
            case OP_WIDE://makes the variable/argument index u16 instead of i8
            case OP_IINC://iinc [variable/argument. i8] [i8]  
            case OP_ILOAD://iload [variable/argument, i8]
            case OP_ISTORE:{//istore [variable/argument, i8]
                parseVariableInstruction(opCode);
                instructionAdded = true;
                break;
            }
        }
        if(!instructionAdded){
            parseDestination->addInstruction(opCode);
        }
    }
}

void Method::parseIdentifierStatement(std::string identifier, bool parseStatementEnd){//all statements that start with an identifier. e.g. varname = [expression];     methodname();    label:   varname++; varname -= [expression]

    if(identifier.empty()){
        throw "Internal error, identifier token is empty";
    }
    if(identifier.front() == '#'){//compiler directives such as #print "hello"  do not end with STATEMENT_END
        parseCompilerDirective(identifier);
        return;
    }


    TokenType type = peekNextToken().getType();

    if(type == LABEL){
        parseLabel(identifier);
        return;//labels do not end with STATEMENT_END
    }
    if(type == CURVE_OPEN){
        DataType type = parseMethodCall(identifier);

        if(type != TYPE_VOID){
            parseDestination->addInstruction(OP_POP);
        }
        if(parseStatementEnd){
            getNextToken({STATEMENT_END});
        }
        return;
    }
    getNextToken();//read the equals, increment, decrement plus_equals etc.
    bool found = false;
    uint16_t index = getVariableOrArgument(identifier, found);
    DataType variableType = getType(index);

    if(!found){
        throw "Undefined variable";
    }
    switch(type){
        case EQUALS:{
            DataType expressionType = parseExpression();

            if(variableType != expressionType){
                throw "Two different types are not allowed";
            }
            parseDestination->addInstruction(OP_ISTORE, index);
            break;
        }
        case INCREMENT:{
            if(variableType != TYPE_I32){
                throw "Increment is only allowed on values with type i32";
            }
            parseDestination->addInstruction(OP_IINC, index, 1);
            break;
        }
        case DECREMENT:{
            if(variableType != TYPE_I32){
                throw "Decrement is only allowed on values with type i32";
            }
            parseDestination->addInstruction(OP_IINC, index, -1);
            break;
        }
        case PLUS_EQUAL:{
            if(variableType != TYPE_I32){
                throw "Plus equals is only allowed on values with type i32";
            }
            DataType expressionType = parseExpression();

            if(variableType != expressionType){
                throw "Two different types are not allowed";
            }
            parseDestination->addInstruction(OP_ILOAD, index);
            parseDestination->addInstruction(OP_IADD);
            parseDestination->addInstruction(OP_ISTORE, index);
            break;
        }
        case MINUS_EQUAL:{
            if(variableType != TYPE_I32){
                throw "Minus equals is only allowed on values with type i32";
            }
            parseDestination->addInstruction(OP_ILOAD, index);
            DataType expressionType = parseExpression();

            if(variableType != expressionType){
                throw "Two different types are not allowed";
            }
            parseDestination->addInstruction(OP_ISUB);
            parseDestination->addInstruction(OP_ISTORE, index);
            break;
        }
        default:{
            throw "Unexpected syntax";
        }
    }
    if(parseStatementEnd){
       getNextToken({STATEMENT_END});
    }
}

void Method::parseCompilerDirective(std::string directive){//directives such as #print "[string]", #error "[string]". Note that #include "[filename]" is handled by the lexer 
    if(directive.size() <= 1){
        throw "Unknown compiler directive, use #print \"[string]\" or #error \"[string]\"";
    }
    if(directive.front() != '#'){
        throw "All compiler directives should start with: #";
    }
    if(directive == "#print" || directive == "#error"){
        if(getNextToken().getType() != DOUBLE_QUOTE){
            throw "Expected a double quote. Use for example: #print \"Hello\" or #error \"There is an error.\"";
        }
        std::string str = getNextIdentifier();

        if(getNextToken().getType() != DOUBLE_QUOTE){
            throw "Expected a double quote. Use for example: #print \"Hello\" or #error \"There is an error.\"";
        }
        parsePrintDirective(str);
    }
    if(directive == "#error"){
        parseDestination->addInstruction(OP_ERR);
    }
}

void Method::parsePrintDirective(std::string str){

    for(size_t i = 0; i < str.size(); i++){
        char c = '\0';
        if(str.at(i) != '\\'){
            c = str.at(i);
        }
        else{
            i++;
            if(i >= str.size()){
                throw "Expected a character after the escape character.";
            }
            switch(str.at(i)){
                case 'a':{
                    c = '\a';
                    break;
                }
                case 'b':{
                    c = '\b';
                    break;
                }
                case 'f':{
                    c = '\f';
                    break;
                }
                case 'n':{
                    c = '\n';
                    break;
                }
                case 'r':{
                    c = '\r';
                    break;
                }
                case 't':{
                    c = '\t';
                    break;
                }
                case 'v':{
                    c = '\v';
                    break;
                }
                case '\\':{
                    c = '\\';//a single backslash
                    break;
                }
                case '\'':{
                    c = '\'';
                    break;
                }
                case '0':{
                    c = '\0';
                    break;
                }
                case '\"':{
                    c = '\"';
                    break;
                }
                case 'x':{
                    if(i + 2 >= str.size()){
                        throw "Hex encoded characters should always consist of 4 characters, e.g. \x00";
                    }
                    try{
                        size_t end;
                        int tmp = std::stoi(str.substr(i + 1), &end, 16);
                        if(end != 2){
                            throw "Failed to read the last character in hex encoded character. Use e.g. \x0f";
                        }
                        c = (char)tmp;
                        i += 2;
                        break;
                    }
                    catch(const std::exception& e){
                        throw "Failed to read hex encoded character. Use e.g. \x0f";
                    }
                }
                default:{
                    throw "Unexpected escape character";
                }
            }
        }
        parseDestination->addInstruction(OP_BIPUSH, c);
        parseDestination->addInstruction(OP_OUT);
    }
}

void Method::parseStatement(bool parseStatementEnd){
    Token t = getNextToken();

    switch(t.getType()){
        case IDENTIFIER:{
            parseIdentifierStatement(t.getValue(), parseStatementEnd);
            return;//return because statement_end already parsed
        }
        case I32:
        case BOOL:{
            parseDeclaration(convertTypeToken(t));
            break;
        }
        case OUT:{
            parseExpression();
            parseDestination->addInstruction(OP_OUT);
            break;
        }
        case RETURN:{
            parseReturn();
            break;
        }
        case DO:{
            parseDo();
            break;
        }
        case IF:{
            parseIf();
            return;//if statements do not end with ;
        }
        case ELSE:{
            throw "The else keyword can only be used right after an if";
        }
        case WHILE:{
            parseWhile();
            return;//while statements do not end with ;
        }
        case FOR:{
            parseFor();
            return;//for statements do not end with ;
        }
        case GOTO:{
            parseGoto();
            break;
        }
        case BREAK:{
            parseBreak();
            break;
        }
        case CONTINUE:{
            parseContinue();
            break;
        }
        case ASM:{
            parseAssembly();
            return;//for statements do not end with ;
        }
        case INCREMENT:{
            std::string identifier = getNextIdentifier();
            bool found = false;
            uint16_t index = getVariableOrArgument(identifier, found);
            DataType variableType = getType(index);

            if(!found){
                throw "Undefined variable";
            }
            if(variableType != TYPE_I32){
                throw "Increment is only allowed on values with type i32";
            }
            parseDestination->addInstruction(OP_IINC, index, 1);
            break;
        }
        case DECREMENT:{
            std::string identifier = getNextIdentifier();
            bool found = false;
            uint16_t index = getVariableOrArgument(identifier, found);
            DataType variableType = getType(index);

            if(!found){
                throw "Undefined variable";
            }
            if(variableType != TYPE_I32){
                throw "Decrement is only allowed on values with type i32";
            }
            parseDestination->addInstruction(OP_IINC, index, -1);
            break;
        }
        default:{
            throw "Expected the start of a statement";
        }
    }
    if(parseStatementEnd){
        getNextToken({STATEMENT_END});
    }
}

void Method::parseStatements(){
    Token t = peekNextToken();

    if(t.getType() != CURLY_OPEN){
        startNewScope();
        parseStatement();
        endScope();
        return;
    }
    getNextToken({CURLY_OPEN});
    startNewScope();

    while(peekNextToken().getType() != CURLY_CLOSE){
        if(peekNextToken().getType() == CURLY_OPEN){
            parseStatements();
        }
        else{
            parseStatement();
        }
    }
    endScope();
    getNextToken({CURLY_CLOSE});
}

bool Method::write(std::ofstream& output){
    if(!isDefined()){
        std::cerr << "The function: " << this->name;
        std::cerr << "(";

        for(size_t i = 1; i < arguments.size(); i++){
            std::cerr << toString(arguments.at(i).type);
            if(i != arguments.size() -1){
                std::cerr << ",";
            }
        }
        std::cerr << ") is declared but not defined" << std::endl;
        return false;
    }

    if(!isMain()){
        uint16_t tmp = ntohs(arguments.size());
        output.write((char*)&tmp, sizeof(uint16_t));
        tmp = ntohs(maxVariables);
        output.write((char*)&tmp, sizeof(uint16_t));
    }
    std::unordered_map<std::string, uint32_t> basicBlockOffsets;//offset from the start of the function;
    uint32_t offset = 0;

    for(BasicBlock block : code){
        basicBlockOffsets.insert({block.getLabel(), offset});
        offset += block.size();
    }
    offset = 0;

    for(BasicBlock block : code){
        if(!block.write(basicBlockOffsets, offset, output)){
            return false;
        }
        offset += block.size();
    }
    return true;
}

void parseNewConstant(DataType type, std::string name){
    int32_t value = 0;

    switch(type){
        case TYPE_BOOL:{
            value = (getNextToken({TRUE, FALSE}).getType() == TRUE) ? 1 : 0;
            break;
        }
        case TYPE_I32:{
            Token t = getNextToken();
            switch(t.getType()){
                case MINUS:{
                    value = -toValue(getNextToken());
                    break;
                }
                case PLUS:{
                    value = toValue(getNextToken());
                    break;
                }
                case IDENTIFIER:{
                    value = toValue(t);
                    break;
                }
                case SINGLE_QUOTE:{
                    char c = toChar(getNextToken({IDENTIFIER}));
                    getNextToken({SINGLE_QUOTE});
                    value = c;
                    break;
                }
                default:{
                    throw "Expected a value of type i32";
                }

            }
            break;
        }
    }
    addNewConstant(type, "user_defined_constant_" + name, value);
}

void declareNewMethod(DataType returnType, std::string name, std::vector<Variable> arguments){
    if(constants.size() >= UINT16_MAX){
        throw "Too many constants defined, there is no room for an additional method";
    }
    uint16_t constantsIndex = constantValues.size();
    Method newMethod(returnType, name, arguments, constantsIndex);

    if(newMethod.isMain()){
        if(returnType != TYPE_VOID){
            throw "The main method must be of type void";
        }
        if(!arguments.empty()){
            throw "The main method cannot have any arguments";
        }
    }
    for(Method m : methods){
        if(newMethod.signatureMatch(m)){
            if(!newMethod.returnTypeMatch(m)){
                throw "There already exists another method with the same name and arguments but a different return type";
            }
            return;
        }
    }
    constantValues.push_back(0);//0 is a placeholder value. the actual method location is decided when linking
    constants.insert({"method_" + name, {constantsIndex, TYPE_I32}});
    methods.insert(newMethod);
}

void parseNewMethod(DataType returnType, std::string name, std::vector<Variable> arguments){
    
    size_t constantsIndex = constantValues.size();
    Method tmp(returnType, name, arguments, constantsIndex);//the constantsIndex could be too big here, we check later   

    if(tmp.isMain()){
        if(returnType != TYPE_VOID){
            throw "The main method must be of type void";
        }
        if(!arguments.empty()){
            throw "The main method cannot have any arguments";
        }
    }
    bool declaredEarlier = false;


    for(Method m : methods){
        if(tmp.signatureMatch(m)){

            if(m.isDefined()){
                throw "That method is already defined";
            }
            else{
                constantsIndex = m.getConstantsIndex();
                methods.erase(m);
                declaredEarlier = true;
                break;
            }
        }
    }
    if(constantsIndex > UINT16_MAX){
        throw "Too many constants defined, there is no room for an additional method";
    }

    if(!declaredEarlier){
        constantValues.push_back(0);//0 is a placeholder value. the actual method location is decided when linking
        constants.insert({"method_" + name, {constantsIndex, TYPE_I32}});
    }
    Method placeholder(returnType, name, arguments, constantsIndex);
    methods.insert(placeholder);

    Method newMethod(returnType, name, arguments, constantsIndex);
    newMethod.define();//define can use the placeholder for recursive methods
    methods.erase(placeholder);
    methods.insert(newMethod);
}

DataType parseDataType(){
    Token t = getNextToken();

    if(t.isTypeToken()){
        return DataType(convertTypeToken(t));
    }
    throw "Expceted a type token";
}

std::pair<std::set<Method>,std::vector<int32_t>> parseGlobal(){//returns the methods and constantValues, throws when error        
    while(hasNextToken()){
        //expecting:
        //[type] [name] = [expression];
        //[type] [name] ( ) ;
        //[type] [name] ( expression, expression ....) ;
        //[type] [name] ( expression, expression ....){ ...
        Token t = peekNextToken();

        if(!t.isTypeToken()){
            std::cerr << "Expected a declaration, which should always start with a type" << std::endl;
            return {};
            //a new constant or function declaration.
        }
        DataType type = parseDataType();
        std::string name = getNextIdentifier();
        Token next = getNextToken({EQUALS, CURVE_OPEN});

        switch(next.getType()){
            case EQUALS:{
                
                if(type == TYPE_VOID){
                    throw "Cannot assign a value to a constant of type void";
                }
                parseNewConstant(type, name);
                getNextToken({STATEMENT_END});
                break;
            }
            case CURVE_OPEN:{
                std::vector<Variable> arguments;
                while(peekNextToken().getType() != CURVE_CLOSE){
                    DataType type = parseDataType();
                    std::string name = getNextIdentifier();
                    arguments.push_back(Variable(name, type));
                    
                    Token next = peekNextToken({COMMA, CURVE_CLOSE});

                    if(next.getType() == COMMA){
                        getNextToken();
                    }
                }
                getNextToken();//consume the closing curve       
                Token next = getNextToken({STATEMENT_END, CURLY_OPEN});

                if(next.getType() == CURLY_OPEN){
                    parseNewMethod(type, name, arguments);
                }
                else{
                    declareNewMethod(type, name, arguments);
                }
                break;
            }
            default:{
                throw "Internal error, unexpected token";
            }
        }
    }
    return {methods, constantValues};
}
