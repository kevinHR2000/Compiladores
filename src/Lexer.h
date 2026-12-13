#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include "Token.h"
#include "SymbolTable.h"

class Lexer {
private:
    std::string source;
    size_t cursor;
    int currentLine;
    int currentColumn;
    SymbolTable symbols;
    std::unordered_map<std::string, TokenType> keywords;

    void initKeywords();
    char peek() const;
    char advance();

public:
    Lexer();
    bool loadFile(const std::string& filepath);
    void setSource(const std::string& input);
    // getNextToken es la interfaz que consume el Parser: cada llamada
    // devuelve el siguiente token de la entrada (incluido TOKEN_EOF al final).
    // El Parser no debe tocar 'source' ni 'cursor': solo pide tokens de a uno.
    Token getNextToken();
    const SymbolTable& getSymbolTable() const;
    // [Fase 3 - Semantico] acceso mutable para que el analizador semantico
    // amplie las entradas registradas por el lexer con tipo/ancho/offset.
    SymbolTable& getSymbolTableMut();
};

#endif
