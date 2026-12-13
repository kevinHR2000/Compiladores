#include "SymbolTable.h"
#include <iostream>
#include <iomanip>

using namespace std;

// [Fase 3 - Semantico] La tabla de simbolos ahora conserva nombre+contexto.
// insert() sigue existiendo para no romper el flujo del lexer.

int SymbolTable::insert(const string& lexeme) {
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].name == lexeme) return static_cast<int>(i);
    }
    SymbolEntry e;
    e.name     = lexeme;
    e.type     = "";
    e.width    = 0;
    e.offset   = 0;
    e.context  = "";
    e.category = CAT_LEXICO;
    e.line     = 0;
    entries.push_back(e);
    return static_cast<int>(entries.size() - 1);
}

// [Fase 3 - Semantico] addTS: registra con informacion semantica completa.
// Si encuentra la misma (name, context) devuelve false (duplicado). Si
// existe solo una entrada CAT_LEXICO del lexer, la promueve a semantica.
bool SymbolTable::addTS(const string& name,
                        const string& type,
                        int width,
                        int offset,
                        const string& context,
                        SymbolCategory category,
                        int line) {
    for (auto& e : entries) {
        if (e.name == name && e.context == context && e.category != CAT_LEXICO) {
            return false;   // duplicado en mismo ambito
        }
    }
    for (auto& e : entries) {
        if (e.name == name && e.category == CAT_LEXICO) {
            e.type     = type;
            e.width    = width;
            e.offset   = offset;
            e.context  = context;
            e.category = category;
            e.line     = line;
            return true;
        }
    }
    SymbolEntry e;
    e.name     = name;
    e.type     = type;
    e.width    = width;
    e.offset   = offset;
    e.context  = context;
    e.category = category;
    e.line     = line;
    entries.push_back(e);
    return true;
}

// [Fase 3 - Semantico] Las funciones viven en "contexto global" (context = "").
bool SymbolTable::addFunction(const string& name,
                              const string& returnType,
                              const vector<string>& paramTypes,
                              int line) {
    for (const auto& e : entries) {
        if (e.name == name && e.category == CAT_FUNCION) return false;
    }
    // [Fase 3 - Semantico] Promueve la entrada que el lexer dejo (CAT_LEXICO)
    // para no duplicar la fila en la tabla final.
    for (auto& e : entries) {
        if (e.name == name && e.category == CAT_LEXICO) {
            e.type       = returnType;
            e.width      = 0;
            e.offset     = 0;
            e.context    = "";
            e.category   = CAT_FUNCION;
            e.line       = line;
            e.returnType = returnType;
            e.paramTypes = paramTypes;
            return true;
        }
    }
    SymbolEntry e;
    e.name       = name;
    e.type       = returnType;
    e.width      = 0;
    e.offset     = 0;
    e.context    = "";
    e.category   = CAT_FUNCION;
    e.line       = line;
    e.returnType = returnType;
    e.paramTypes = paramTypes;
    entries.push_back(e);
    return true;
}

const SymbolEntry* SymbolTable::lookupInScope(const string& name,
                                              const string& context) const {
    for (const auto& e : entries) {
        if (e.name == name && e.context == context && e.category != CAT_LEXICO) {
            return &e;
        }
    }
    return nullptr;
}

const SymbolEntry* SymbolTable::lookupGlobal(const string& name) const {
    for (const auto& e : entries) {
        if (e.name == name && e.category == CAT_FUNCION) return &e;
    }
    for (const auto& e : entries) {
        if (e.name == name && e.category != CAT_LEXICO) return &e;
    }
    return nullptr;
}

const SymbolEntry* SymbolTable::lookupFunction(const string& name) const {
    for (const auto& e : entries) {
        if (e.name == name && e.category == CAT_FUNCION) return &e;
    }
    return nullptr;
}

// [Fase 3 - Semantico] Impresion con todas las columnas que exige el PDF.
void SymbolTable::print() const {
    cout << "\n===== TABLA DE SIMBOLOS =====" << endl;
    cout << left
         << setw(14) << "Nombre"
         << setw(16) << "Tipo"
         << setw(7)  << "Ancho"
         << setw(8)  << "Offset"
         << setw(12) << "Contexto"
         << setw(12) << "Categoria"
         << "Linea" << endl;
    cout << string(80, '-') << endl;
    for (const auto& e : entries) {
        string cat;
        switch (e.category) {
            case CAT_VARIABLE:  cat = "variable";  break;
            case CAT_PARAMETRO: cat = "parametro"; break;
            case CAT_FUNCION:   cat = "funcion";   break;
            case CAT_LEXICO:    cat = "(lexico)";  break;
        }
        cout << left
             << setw(14) << e.name
             << setw(16) << (e.type.empty() ? "-" : e.type)
             << setw(7)  << e.width
             << setw(8)  << e.offset
             << setw(12) << (e.context.empty() ? "-" : e.context)
             << setw(12) << cat
             << (e.line > 0 ? to_string(e.line) : "-")
             << endl;
    }
}

int SymbolTable::size() const {
    return static_cast<int>(entries.size());
}
