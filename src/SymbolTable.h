#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H

#include <string>
#include <vector>

// =====================================================================
// [Fase 3 - Semantico] Tabla de simbolos ampliada.
// ---------------------------------------------------------------------
// Antes (Fase lexica) solo almacenaba una lista de lexemas. Para el
// analizador semantico necesitamos los campos que exige la
// especificacion: Nombre, Tipo, Ancho, Offset, Contexto y Categoria.
// Mantiene ademas el indice retornado por insert() para no romper al
// lexer, que todavia registra identificadores crudos.
// =====================================================================

enum SymbolCategory {
    CAT_VARIABLE,
    CAT_PARAMETRO,
    CAT_FUNCION,
    CAT_LEXICO       // insercion heredada del lexer (sin informacion semantica)
};

struct SymbolEntry {
    std::string    name;      // lexema
    std::string    type;      // "int", "float", "char", "boolean", "void", "array(10,int)"
    int            width;     // ancho en bytes (int=4, float=8, char=1, boolean=1)
    int            offset;    // desplazamiento dentro del contexto
    std::string    context;   // "main", nombre de funcion, o "" si aun no asignado
    SymbolCategory category;
    int            line;      // linea donde se declaro (para reportes)
    std::string    returnType;        // solo para funciones
    std::vector<std::string> paramTypes; // solo para funciones (orden importa)
};

class SymbolTable {
private:
    std::vector<SymbolEntry> entries;

public:
    // Insercion heredada del lexer: solo guarda el lexema. Devuelve indice.
    // [Fase 3 - Semantico] Si ya existe cualquier entrada con ese nombre,
    // reutiliza el indice (comportamiento previo).
    int insert(const std::string& lexeme);

    // [Fase 3 - Semantico] Alta semantica completa. Devuelve false si ya
    // existe una entrada con el mismo nombre y contexto (duplicado).
    bool addTS(const std::string& name,
               const std::string& type,
               int width,
               int offset,
               const std::string& context,
               SymbolCategory category,
               int line);

    // [Fase 3 - Semantico] Alta especifica para funciones (mantiene firma).
    bool addFunction(const std::string& name,
                     const std::string& returnType,
                     const std::vector<std::string>& paramTypes,
                     int line);

    // [Fase 3 - Semantico] Busqueda en un contexto concreto (ambito).
    const SymbolEntry* lookupInScope(const std::string& name,
                                     const std::string& context) const;
    // [Fase 3 - Semantico] Busqueda global (funciones o fallback a 'main').
    const SymbolEntry* lookupGlobal(const std::string& name) const;
    // [Fase 3 - Semantico] Busqueda de funcion (category == CAT_FUNCION).
    const SymbolEntry* lookupFunction(const std::string& name) const;

    void print() const;
    int size() const;
};

#endif
