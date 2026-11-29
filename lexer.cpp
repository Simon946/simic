/* 
Copyright (C) 2026 Simon Bezemer 
This file is part of simic.

simic is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Foobar is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with simic. If not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <set>
#include <stack>
#include <unordered_map>

enum TokenType{
    IDENTIFIER, //e.g. a varname, function name or constant or label like decimal integer (1234), hex (0xabcd), binary (0b01010), ascii ('a')
    SINGLE_QUOTE, // ' for characters
    DOUBLE_QUOTE, // " for strings
    I32, //32 bit signed integer
    BOOL, //actually like i1, 1 bit integer. 1 is true. 0 = false
    TRUE,
    FALSE,
    VOID,
    STATEMENT_END,// ;
    COMMA, // ,
    EQUALS, // =
    COMPARE, // ==
    NOT_COMPARE, // !=
    SMALLER, // <
    BIGGER, // >
    SMALLER_EQUAL, // <=
    BIGGER_EQUAL, // >=
    TERNARY, // ?
    CURLY_OPEN,// {
    CURLY_CLOSE,// }
    SQUARE_OPEN, // [
    SQUARE_CLOSE, // ]
    CURVE_OPEN,// (
    CURVE_CLOSE,// )
    PLUS,// +
    MINUS,// -
    OR,// |
    BOOLEAN_OR,// ||
    AND,//&
    BOOLEAN_AND, // &&
    IN, // in //push input from stdin
    OUT, // out //write top of stack to stdout
    PLUS_EQUAL,// +=
    MINUS_EQUAL,// -=
    INCREMENT,// ++
    DECREMENT,// --
    RETURN,// return
    LABEL,//e.g. start:  and goto start, also used for ternary: condition ? trueExpression : falseExpression ;
    DO,// do
    IF,// if
    ELSE, // else
    WHILE,// while
    FOR,// for
    GOTO, //goto
    BREAK, //break
    CONTINUE, //continue
    ASM, //asm for inline assembly
};

std::unordered_map<std::string, TokenType> keywords = {
    {"do", DO},
    {"if", IF},
    {"else", ELSE},
    {"while", WHILE},
    {"for", FOR},
    {"goto", GOTO},
    {"break", BREAK},
    {"continue", CONTINUE},
    {"asm", ASM},
    {"return", RETURN},
    {"true", TRUE},
    {"false", FALSE},
    
    {"in", IN},
    {"out", OUT},
    {"i32", I32},
    {"bool", BOOL},
    {"void", VOID},
    
    {";", STATEMENT_END},
    {",", COMMA},
    {"=", EQUALS},
    {"==", COMPARE},
    {"!=", NOT_COMPARE},
    {"<", SMALLER},
    {">", BIGGER},
    {"<=", SMALLER_EQUAL},
    {">=", BIGGER_EQUAL},
    {"?", TERNARY},
    {":", LABEL},
    {"{", CURLY_OPEN},
    {"}", CURLY_CLOSE},
    {"[", SQUARE_OPEN},
    {"]", SQUARE_CLOSE},
    {"(", CURVE_OPEN},
    {")", CURVE_CLOSE},
    {"'", SINGLE_QUOTE},
    {"\"", DOUBLE_QUOTE},

    {"+", PLUS},
    {"-", MINUS},
    {"|", OR},
    {"||", BOOLEAN_OR},
    {"&", AND},
    {"&&", BOOLEAN_AND},
    {"+=", PLUS_EQUAL},
    {"-=", MINUS_EQUAL},
    {"++", INCREMENT},
    {"--", DECREMENT}
};

std::string tokenName(TokenType type){
    for(std::pair<std::string, TokenType> pair : keywords){
        if(pair.second == type){
            return pair.first;
        }
    }
    return "identifier";
}

class Token{
    public:
        Token(std::string str){
            if(str.empty()){
                throw "Internal error, empty token";
            }
            if(keywords.count(str) != 0){
                type = keywords.at(str);
            }
            else{
                type = IDENTIFIER;
                value = str;
            }
        }
        void print(){
            if(type == IDENTIFIER){
                std::cout << value;
            }
            else{
                std::cout << tokenName(type);
            }
        }
        bool isTypeToken();
        bool isCompareToken();
        bool isOperationToken();
        bool isEndOfExpression();
        TokenType getType(){return type;};
        std::string getValue(){return value;};
        Token(TokenType t, std::string v = ""){type = t; value = v;};
        ~Token(){};
    private:
        enum TokenType type;
        std::string value;//used for identifier tokens
};

bool Token::isTypeToken(){
    return type == VOID || type == BOOL || type == I32;
}

bool Token::isCompareToken(){
    return type == COMPARE || type == NOT_COMPARE || type == SMALLER || type == BIGGER || type == SMALLER_EQUAL || type == BIGGER_EQUAL;
}

bool Token::isOperationToken(){
    return type == PLUS || type == MINUS || type == OR || type == BOOLEAN_OR || type == AND || type == BOOLEAN_AND || type == INCREMENT || type == DECREMENT;
}

bool Token::isEndOfExpression(){
    return type == STATEMENT_END || type == CURVE_CLOSE || type == LABEL || type == COMMA;
}

bool nextValid = false;
Token next = Token("Internal error, uninitialized lexer");

std::set<std::string> tokenizedFiles;
std::vector<std::string> fileNamesToTokenize;//back is current file, it can be eof, works like a stack, but vector because of iteration
std::stack<std::ifstream*> filesToTokenize;//top is current file
std::stack<size_t>lineNumber;//top is current file

bool isWhiteSpace(char c){
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v';
}

void skipComment(std::ifstream& in){
    char c;
    do{
        c = in.peek();
        if(c == EOF || !in.good()){
            return;
        }
        if(c == '\n'){
            lineNumber.top()++;
            in.get();
            return;
        }
    }while(in.get());
}

void skipMultiLineComment(std::ifstream& in){
    char front = '\0';
    char back = '\0';

    do{
        if(back == '*' && front == '/'){
            break;
        }
        if(back == '/' && front == '*'){
            throw "Cannot have multi line comment inside multi line comment";
        }
        back = front;

        if(front == '\n'){
            lineNumber.top()++;
        }   
    }while(in.get(front));
}

std::string readString(std::ifstream& in, char terminator){//read until, do not read the terminator itself
    std::string result;
    char c;

    do{
        c = in.peek();
        
        if(c != terminator){
            result.push_back(c);
            in.get();
            if(c == '\n'){
                lineNumber.top()++;
            }
        }
    }while(c != terminator);

    return result;
}


bool hasNextToken();
Token peekNextToken(std::vector<TokenType> expectedTypes = {});
Token getNextToken(std::vector<TokenType> expectedTypes = {});
std::string getNextIdentifier();

std::string printLocation(){
    std::string fileName = fileNamesToTokenize.empty() ? "unknown file" : fileNamesToTokenize.back();
    std::string lineNumberString = lineNumber.empty() ? "?" : std::to_string(lineNumber.top());
    return fileName + ":" + lineNumberString;
}

void handleInclude(){
    getNextToken();//consume the #include token
    getNextToken();//consume the "
    std::string fileName = getNextToken({IDENTIFIER}).getValue();

    //if already processed previously: skip
    if(tokenizedFiles.count(fileName) != 0){
        getNextToken({DOUBLE_QUOTE});//make sure to read the token after next from the correct file
        return;
    }
    //if currently processing: error circular includes detected
    for(const std::string& currentFile : fileNamesToTokenize){
        if(fileName == currentFile){
            throw "Circular include detected";
        }
    }
    //else: open and push to start reading this file first 

    std::ifstream* file = new std::ifstream(fileName, std::ios_base::in);
    fileNamesToTokenize.push_back(fileName);
    filesToTokenize.push(file);
    lineNumber.push(1);//start at line 1

    if(!file->good()){
        throw "Unable to open included file";    
    }
    nextValid = true;
    getNextToken();
}

void assertIsExpected(TokenType type, std::vector<TokenType> expectedTypes = {}){
    if(expectedTypes.empty()){
        return;
    }
    for(TokenType t : expectedTypes){
        if(type == t){
            return;
        }
    }
    std::string error = "Expected one of: ";

    for(size_t i = 0; i < expectedTypes.size(); i++){
        error.append(tokenName(expectedTypes.at(i)));

        if(i != expectedTypes.size() -1){
            error.append(", ");
        }
    }
    error.append(" before: \'");
    error.append(tokenName(type));
    error.push_back('\'');
    char* leak = new char[error.size() + 1];
    
    for(size_t i = 0; i < error.size(); i++){
        leak[i] = error.at(i);
    }
    leak[error.size()] = '\0';

    throw leak;
}

enum TokenReadState {
    READ_ALL,
    READ_UNTIL_SINGLE_QUOTE,
    READ_UNTIL_DOUBLE_QUOTE
};

TokenReadState state = READ_ALL;

Token readNextToken(std::ifstream& in){//throws on error, reads one token
    if(!in.good()){
        throw "Failed to read";
    }
    if(state == READ_UNTIL_SINGLE_QUOTE){
        std::string str = readString(in, '\'');

        if(!str.empty()){
            return Token(str);
        }
    }
    if(state == READ_UNTIL_DOUBLE_QUOTE){
        std::string str = readString(in, '"');
        
        if(!str.empty()){
            return Token(str);
        }
    }
    char c = 0;
    std::string tmp;//c is like a lookahead character. first, characters are collected in tmp.
    //tmp is only added to result when clear that the lookahead character cannot be appended

    while(in.good() && (c = in.peek()) && c != EOF){

        if(!isWhiteSpace(c) && (c < 32 || c > 176)){//skip unprintable characters
            in.get();
            continue;
        }
        if(c == '=' && !tmp.empty()){
            if(keywords.count(tmp + c) != 0){
                in.get();
                return Token(tmp + c);
            }
        }
        if(c == '+' && tmp == "+"){
            in.get();
            return Token(tmp + c);
        }
        if(c == '-' && tmp == "-"){
            in.get();
            return Token(tmp + c);
        }
        if(c == '|' && tmp == "|"){
            in.get();
            return Token(tmp + c);
        }
        if(c == '&' && tmp == "&"){
            in.get();
            return Token(tmp + c);
        }
        if(c == '/' && tmp == "/"){
            in.get();
            skipComment(in);
            tmp.clear();
            continue;
        }
        if(c == '*' && tmp == "/"){
            in.get();
            skipMultiLineComment(in);
            tmp.clear();
            continue;
        }
        if(isWhiteSpace(c)){
            in.get();

            if(c == '\n'){
                lineNumber.top()++;
            }
            if(!tmp.empty()){
                return Token(tmp);
            }
            continue;
        }
        if(tmp.empty()){
            switch(c){
                case '\'':{
                    state = (state == READ_UNTIL_SINGLE_QUOTE) ? READ_ALL : READ_UNTIL_SINGLE_QUOTE;
                    in.get();
                    return Token(std::string(1, c));
                }
                case '"':{
                    state = (state == READ_UNTIL_DOUBLE_QUOTE) ? READ_ALL : READ_UNTIL_DOUBLE_QUOTE;
                    in.get();
                    return Token(std::string(1, c));
                }
                case ';':
                case ':':
                case '?':
                case '{':
                case '}':
                case '[':
                case ']':
                case '(':
                case ')':{
                    in.get();
                    return Token(std::string(1, c));
                }
            }
            tmp.push_back(c);
            in.get();
            continue;
        }
        //here, tmp is not empty. find out if we parse e.g. for(...   -> [for] [(] [...] or forever... [forever] [...]
        //or if we parse e.g. -10   -> [-] [10]


        if(keywords.count(std::string(1, c)) != 0){
            return Token(tmp);//here do not consume c, we read it in the next call again.   
        }
        if(keywords.count(tmp) != 0){
            return Token(tmp);
        }
        tmp.push_back(c);
        in.get();
    }
    if(in.fail()){//failbit or badbit are set (logic error or io error)
        throw "Error reading file";
    }
    if(!tmp.empty()){
        return Token(tmp);
    }
    throw std::out_of_range("Reached end of file");
}

bool hasNextToken(){
    return nextValid;
}

Token peekNextToken(std::vector<TokenType> expectedTypes){
    if(!hasNextToken()){
        throw "Unexpected end of file";
    }
    if(nextValid){
        assertIsExpected(next.getType(), expectedTypes);
        return next;
    }
    next = getNextToken(expectedTypes);
    return next;
}

Token getNextToken(std::vector<TokenType> expectedTypes){//switches files when necessary
    if(!hasNextToken()){

        if(expectedTypes.empty()){
            throw "Unexpected end of file";
        }
        std::string error = "Expected one of: ";

        for(size_t i = 0; i < expectedTypes.size(); i++){
            error.append(tokenName(expectedTypes.at(i)));

            if(i != expectedTypes.size() -1){
                error.append(", ");
            }
        }
        error.append(" before the end of the file");
        throw error.c_str();
    }
    Token result = next;

    //here, see and try to update next. Allowed to fail, simply set nextValid accordingly

    if(filesToTokenize.empty()){
        throw "Internal error, lexer not initialized or unhandled error";
    }
    while(true){
        while(filesToTokenize.top()->peek() == EOF){
            filesToTokenize.top()->close();

            if(filesToTokenize.size() == 1){
                nextValid = false;
                assertIsExpected(result.getType(), expectedTypes);
                return result;
            }
            delete filesToTokenize.top();
            filesToTokenize.pop();
            tokenizedFiles.insert(fileNamesToTokenize.back());
            fileNamesToTokenize.pop_back();
            lineNumber.pop();
        }
        try{
            next = readNextToken(*filesToTokenize.top());

            if(next.getType() == IDENTIFIER && next.getValue() == "#include"){
                handleInclude();
            }
            assertIsExpected(result.getType(), expectedTypes);
            return result;
        }
        catch(const std::out_of_range& exception){
            continue;//no problem, the file is EOF, e.g. when the file ends with a comment, there are no tokens.
        } 
        //all other exceptions are a file error and not caught
    }
}

std::string getNextIdentifier(){
    Token t = getNextToken({IDENTIFIER});
    return t.getValue();
}

bool startLexer(std::string fileName){
    std::ifstream* file = new std::ifstream(fileName, std::ios_base::in);
    fileNamesToTokenize.push_back(fileName);
    filesToTokenize.push(file);
    lineNumber.push(1);//start at line 1

    if(!file->good()){
        return false;
    }
    nextValid = true;
    getNextToken();//this sets next, which is the first token
    return nextValid;
}
