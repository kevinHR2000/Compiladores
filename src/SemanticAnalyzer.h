#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "AST.h"
#include "SymbolTable.h"
#include <string>
#include <vector>

// =====================================================================
// [Fase 3 - Semantico] Analizador semantico para el lenguaje LP.
// ---------------------------------------------------------------------
// Recorre el AST producido por el parser aplicando el esquema de
// traduccion del PDF (contextos, offsets, tipos y ancho) y las reglas
// complementarias S1..S10 (declaracion previa, no duplicados,
// compatibilidad de tipos, aritmetica/logica/comparacion, condiciones
// boolean, indices enteros, llamadas y return).
//
// Convencion de tipos (string):
//   "int", "float", "char", "boolean", "void"
//   "array(N,T)"  para arreglos (T puede ser otro array anidado)
//   "texto"       para literales de texto (no tipo declarable, solo
//                 compatible con parametro texto en println)
//   "<error>"     sentinela para propagar errores sin cascadas.
// =====================================================================

class SemanticAnalyzer {
private:
    SymbolTable& table;
    std::vector<std::string> errors;        // mensajes "linea N: ..."
    int currentOffset;                      // offset en el contexto actual
    std::string currentContext;             // "main" o nombre de funcion
    std::string currentReturnType;          // tipo de retorno esperado

    // ----- Utilidades de tipos -----
    int  widthOfBase(const std::string& base) const;
    bool isNumeric(const std::string& t) const;
    bool isBoolean(const std::string& t) const;
    bool isInteger(const std::string& t) const;
    bool isArray(const std::string& t) const;
    // Devuelve true si "from" puede asignarse a "to" (incluye int->float).
    bool isAssignable(const std::string& to, const std::string& from) const;
    // Tipo resultante al combinar dos operandos aritmeticos (int,int->int;
    // float u int->float).
    std::string arithResult(const std::string& a, const std::string& b) const;

    // ----- Helpers de errores -----
    void reportError(int line, const std::string& msg);

    // ----- Recorridos -----
    void visitPrograma(const Node* n);
    void visitFuncionDecl(const Node* n);
    void visitPrincipal(const Node* n);
    void visitBloque(const Node* n);                    // declaraciones + comandos
    void visitDeclaracion(const Node* n);
    void visitComando(const Node* n);
    void visitAsignacion(const Node* n);
    void visitIf(const Node* n);
    void visitWhile(const Node* n);
    void visitReturn(const Node* n);
    void visitScanf(const Node* n);
    void visitPrintln(const Node* n);
    std::string visitFuncionCall(const Node* n);        // devuelve tipo de retorno

    // Expresiones: devuelve el tipo calculado.
    std::string visitExpr(const Node* n);
    std::string visitIdRef(const Node* n);
    std::string typeOfTipoNode(const Node* tipoN) const;
    int         widthOfTipoNode(const Node* tipoN) const;

    // Pre-registro: recorre el programa completo para registrar las
    // firmas de todas las funciones ANTES del analisis (permite llamadas
    // a funciones declaradas mas abajo o entre ellas).
    void preregisterFunctions(const Node* program);

public:
    explicit SemanticAnalyzer(SymbolTable& t);
    // Analiza el programa raiz. Devuelve true si no se encontraron
    // errores semanticos.
    bool analyze(const Node* program);
    const std::vector<std::string>& getErrors() const { return errors; }
};

#endif
