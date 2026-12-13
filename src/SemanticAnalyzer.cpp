#include "SemanticAnalyzer.h"
#include <iostream>
#include <sstream>
#include <algorithm>

using namespace std;

// =====================================================================
// [Fase 3 - Semantico] Implementacion del analizador semantico.
// ---------------------------------------------------------------------
// Estructura del AST (relevante aqui):
//   N_PROGRAMA       hijos: N_FUNCION_DECL*, N_PRINCIPAL
//   N_FUNCION_DECL   value=nombre; hijos: TIPO_RETORNO, [PARAMETROS], BLOQUE
//   N_PARAMETROS     hijos: N_PARAMETRO*
//   N_PARAMETRO      value=nombre; hijos: N_TIPO
//   N_PRINCIPAL      hijos: BLOQUE
//   N_BLOQUE         hijos: [N_LISTA_VARS], COMANDOS*
//   N_LISTA_VARS     hijos: N_VAR_DECL*
//   N_VAR_DECL       hijos: N_TIPO, N_ID_REF*  (uno por id declarado)
//   N_TIPO           value=base; hijos: N_INDICE* (dimension cada uno con value=N)
//   N_ASIGNACION     hijos: N_ID_REF (lhs), EXPR o N_FUNCION_CALL (rhs)
//   N_IF             hijos: EXPR, BLOQUE, [BLOQUE]
//   N_WHILE          hijos: EXPR, BLOQUE
//   N_SCANF          hijos: N_ID_REF*
//   N_PRINTLN        hijos: TERMINO*
//   N_RETURN         hijos: EXPR
//   N_FUNCION_CALL   value=nombre; hijos: [N_ARGUMENTOS]
//   N_ARGUMENTOS     hijos: EXPR*
//   N_BINOP          label=op; hijos: EXPR, EXPR
//   N_UNARY          label=op; hijos: EXPR
//   N_ID_REF         value=nombre; hijos: N_INDICE* (indices de acceso)
//   N_INDICE         hijos: EXPR (el indice de acceso) o value=N (dim fija)
// =====================================================================

SemanticAnalyzer::SemanticAnalyzer(SymbolTable& t)
    : table(t), currentOffset(0), currentContext(""), currentReturnType("void") {}

// ---------- utilidades de tipos ----------

int SemanticAnalyzer::widthOfBase(const string& base) const {
    if (base == "int")     return 4;
    if (base == "float")   return 8;
    if (base == "char")    return 1;
    if (base == "boolean") return 1;
    if (base == "void")    return 0;
    return 0;
}

bool SemanticAnalyzer::isNumeric(const string& t) const {
    return t == "int" || t == "float";
}

bool SemanticAnalyzer::isBoolean(const string& t) const {
    return t == "boolean";
}

bool SemanticAnalyzer::isInteger(const string& t) const {
    return t == "int";
}

bool SemanticAnalyzer::isArray(const string& t) const {
    return t.rfind("array(", 0) == 0;
}

// int -> float es implicita; mismo tipo siempre OK.
bool SemanticAnalyzer::isAssignable(const string& to, const string& from) const {
    if (to == "<error>" || from == "<error>") return true;  // evita cascada
    if (to == from) return true;
    if (to == "float" && from == "int") return true;        // conversion implicita
    return false;
}

string SemanticAnalyzer::arithResult(const string& a, const string& b) const {
    if (a == "<error>" || b == "<error>") return "<error>";
    if (a == "float" || b == "float") return "float";
    if (a == "int" && b == "int") return "int";
    return "<error>";
}

// ---------- helpers ----------

void SemanticAnalyzer::reportError(int line, const string& msg) {
    ostringstream os;
    if (line > 0) os << "Error semantico en linea " << line << ": " << msg;
    else          os << "Error semantico: " << msg;
    errors.push_back(os.str());
}

// Reconstruye el tipo de una produccion N_TIPO (base + dimensiones anidadas).
string SemanticAnalyzer::typeOfTipoNode(const Node* tipoN) const {
    if (!tipoN) return "<error>";
    string base = tipoN->value;
    // Las dimensiones estan como hijos N_INDICE con value=N (dim fija).
    // El tipo resultante se construye desde afuera hacia adentro:
    //   int[10] -> array(10,int)
    //   int[10][5] -> array(10,array(5,int))
    string acc = base;
    for (auto it = tipoN->children.rbegin(); it != tipoN->children.rend(); ++it) {
        const Node* dim = *it;
        acc = "array(" + dim->value + "," + acc + ")";
    }
    return acc;
}

int SemanticAnalyzer::widthOfTipoNode(const Node* tipoN) const {
    if (!tipoN) return 0;
    int w = widthOfBase(tipoN->value);
    for (const Node* dim : tipoN->children) {
        int n = 0;
        try { n = stoi(dim->value); } catch (...) { n = 0; }
        w *= n;
    }
    return w;
}

// ---------- entrada principal ----------

bool SemanticAnalyzer::analyze(const Node* program) {
    errors.clear();
    if (!program) return true;
    preregisterFunctions(program);
    visitPrograma(program);

    cout << "\n===== ANALISIS SEMANTICO =====" << endl;
    if (errors.empty()) {
        cout << "Resultado: PROGRAMA SEMANTICAMENTE VALIDO" << endl;
        return true;
    }
    for (const string& e : errors) cout << e << endl;
    cout << "\nResultado: PROGRAMA SEMANTICAMENTE INVALIDO ("
         << errors.size() << " error(es))" << endl;
    return false;
}

// Primera pasada: registra todas las funciones del programa para que
// una llamada no dependa del orden de declaracion.
void SemanticAnalyzer::preregisterFunctions(const Node* program) {
    for (const Node* child : program->children) {
        if (child->kind != N_FUNCION_DECL) continue;
        string name = child->value;
        // child[0] = TIPO_RETORNO
        string retType = "void";
        if (!child->children.empty()) {
            const Node* tr = child->children[0];
            retType = typeOfTipoNode(tr);
            if (tr->value == "void") retType = "void";
        }
        // PARAMETROS (opcional)
        vector<string> paramTypes;
        for (size_t i = 1; i < child->children.size(); ++i) {
            const Node* c = child->children[i];
            if (c->kind == N_PARAMETROS) {
                for (const Node* p : c->children) {
                    if (p->kind == N_PARAMETRO && !p->children.empty()) {
                        paramTypes.push_back(typeOfTipoNode(p->children[0]));
                    }
                }
            }
        }
        if (!table.addFunction(name, retType, paramTypes, child->line)) {
            reportError(child->line, "funcion '" + name + "' redeclarada.");
        }
    }
}

// ---------- recorridos ----------

void SemanticAnalyzer::visitPrograma(const Node* n) {
    for (const Node* c : n->children) {
        if (c->kind == N_FUNCION_DECL) visitFuncionDecl(c);
        else if (c->kind == N_PRINCIPAL) visitPrincipal(c);
    }
}

void SemanticAnalyzer::visitFuncionDecl(const Node* fn) {
    currentContext = fn->value;
    currentOffset  = 0;
    currentReturnType = "void";

    // TIPO_RETORNO es el primer hijo
    if (!fn->children.empty()) {
        const Node* tr = fn->children[0];
        currentReturnType = (tr->value == "void") ? "void" : typeOfTipoNode(tr);
    }

    // Parametros (si hay)
    const Node* bloque = nullptr;
    for (size_t i = 1; i < fn->children.size(); ++i) {
        const Node* c = fn->children[i];
        if (c->kind == N_PARAMETROS) {
            for (const Node* p : c->children) {
                if (p->kind != N_PARAMETRO) continue;
                string ptype = typeOfTipoNode(p->children.empty() ? nullptr : p->children[0]);
                int pw = widthOfTipoNode(p->children.empty() ? nullptr : p->children[0]);
                if (!table.addTS(p->value, ptype, pw, currentOffset,
                                 currentContext, CAT_PARAMETRO, p->line)) {
                    reportError(p->line,
                        "parametro '" + p->value + "' duplicado en funcion '" +
                        currentContext + "'.");
                }
                currentOffset += pw;
            }
        } else if (c->kind == N_BLOQUE) {
            bloque = c;
        }
    }
    if (bloque) visitBloque(bloque);
}

void SemanticAnalyzer::visitPrincipal(const Node* n) {
    currentContext = "main";
    currentOffset  = 0;
    currentReturnType = "void";
    if (!n->children.empty() && n->children[0]->kind == N_BLOQUE) {
        visitBloque(n->children[0]);
    }
}

void SemanticAnalyzer::visitBloque(const Node* b) {
    for (const Node* c : b->children) {
        switch (c->kind) {
            case N_LISTA_VARS:
                for (const Node* d : c->children) visitDeclaracion(d);
                break;
            case N_ASIGNACION:   visitAsignacion(c); break;
            case N_IF:           visitIf(c);         break;
            case N_WHILE:        visitWhile(c);      break;
            case N_SCANF:        visitScanf(c);      break;
            case N_PRINTLN:      visitPrintln(c);    break;
            case N_RETURN:       visitReturn(c);     break;
            case N_FUNCION_CALL: visitFuncionCall(c); break;
            default: break;
        }
    }
}

// Registra una declaracion local. Un decl puede llevar varios ids.
void SemanticAnalyzer::visitDeclaracion(const Node* decl) {
    if (decl->children.empty()) return;
    const Node* tipoN = decl->children[0];
    string type = typeOfTipoNode(tipoN);
    int    w    = widthOfTipoNode(tipoN);

    for (size_t i = 1; i < decl->children.size(); ++i) {
        const Node* idN = decl->children[i];
        if (!table.addTS(idN->value, type, w, currentOffset,
                         currentContext, CAT_VARIABLE, idN->line > 0 ? idN->line : decl->line)) {
            reportError(idN->line > 0 ? idN->line : decl->line,
                "declaracion duplicada: '" + idN->value +
                "' ya existe en el ambito '" + currentContext + "'.");
        }
        currentOffset += w;
    }
}

// id = rhs ;
void SemanticAnalyzer::visitAsignacion(const Node* a) {
    if (a->children.size() < 2) return;
    const Node* lhs = a->children[0];
    const Node* rhs = a->children[1];

    const SymbolEntry* sym = table.lookupInScope(lhs->value, currentContext);
    if (!sym) sym = table.lookupGlobal(lhs->value);
    if (!sym || sym->category == CAT_FUNCION) {
        reportError(lhs->line > 0 ? lhs->line : a->line,
            "la variable '" + lhs->value + "' no ha sido declarada.");
        // Aun asi analizamos rhs para detectar errores anidados
        visitExpr(rhs);
        return;
    }

    // Tipo del lhs considerando indices (acceso a arreglos).
    string lhsType = sym->type;
    for (const Node* idx : lhs->children) {
        if (idx->kind != N_INDICE) continue;
        // S8: cada indice debe ser entero.
        if (!idx->children.empty()) {
            string it = visitExpr(idx->children[0]);
            if (it != "<error>" && !isInteger(it)) {
                reportError(lhs->line,
                    "el indice del arreglo '" + lhs->value +
                    "' debe ser de tipo int (es '" + it + "').");
            }
        }
        if (isArray(lhsType)) {
            // Desenvuelve: array(N, T) -> T
            size_t comma = lhsType.find(',');
            if (comma != string::npos && lhsType.back() == ')') {
                lhsType = lhsType.substr(comma + 1, lhsType.size() - comma - 2);
            }
        }
    }

    // S3: compatibilidad de tipos en asignacion.
    string rhsType;
    if (rhs->kind == N_FUNCION_CALL) rhsType = visitFuncionCall(rhs);
    else                             rhsType = visitExpr(rhs);

    if (!isAssignable(lhsType, rhsType)) {
        reportError(a->line,
            "tipos incompatibles en asignacion: '" + lhs->value +
            "' es '" + lhsType + "' pero se asigna '" + rhsType + "'.");
    }
}

void SemanticAnalyzer::visitIf(const Node* n) {
    if (n->children.empty()) return;
    string cond = visitExpr(n->children[0]);
    if (cond != "<error>" && !isBoolean(cond)) {
        reportError(n->line,
            "la condicion del 'if' debe ser boolean (es '" + cond + "').");
    }
    for (size_t i = 1; i < n->children.size(); ++i) {
        const Node* c = n->children[i];
        if (c->kind == N_BLOQUE) visitBloque(c);
    }
}

void SemanticAnalyzer::visitWhile(const Node* n) {
    if (n->children.empty()) return;
    string cond = visitExpr(n->children[0]);
    if (cond != "<error>" && !isBoolean(cond)) {
        reportError(n->line,
            "la condicion del 'while' debe ser boolean (es '" + cond + "').");
    }
    for (size_t i = 1; i < n->children.size(); ++i) {
        const Node* c = n->children[i];
        if (c->kind == N_BLOQUE) visitBloque(c);
    }
}

void SemanticAnalyzer::visitReturn(const Node* n) {
    if (n->children.empty()) return;
    string t = visitExpr(n->children[0]);
    if (currentReturnType == "void") {
        reportError(n->line,
            "la funcion '" + currentContext +
            "' es void y no debe retornar valor.");
        return;
    }
    if (!isAssignable(currentReturnType, t)) {
        reportError(n->line,
            "tipo de retorno incompatible: se espera '" + currentReturnType +
            "' pero se retorna '" + t + "'.");
    }
}

void SemanticAnalyzer::visitScanf(const Node* n) {
    for (const Node* term : n->children) {
        if (term->kind != N_ID_REF) continue;
        const SymbolEntry* s = table.lookupInScope(term->value, currentContext);
        if (!s) s = table.lookupGlobal(term->value);
        if (!s || s->category == CAT_FUNCION) {
            reportError(term->line,
                "la variable '" + term->value + "' en scanf no ha sido declarada.");
            continue;
        }
        // Verifica indices si los hay
        for (const Node* idx : term->children) {
            if (idx->kind == N_INDICE && !idx->children.empty()) {
                string it = visitExpr(idx->children[0]);
                if (it != "<error>" && !isInteger(it)) {
                    reportError(term->line,
                        "el indice del arreglo '" + term->value +
                        "' debe ser int (es '" + it + "').");
                }
            }
        }
    }
}

void SemanticAnalyzer::visitPrintln(const Node* n) {
    for (const Node* term : n->children) {
        if (term->kind == N_TEXTO) continue;             // literal, siempre OK
        visitExpr(term);                                 // valida sub-expresiones
    }
}

string SemanticAnalyzer::visitFuncionCall(const Node* call) {
    const SymbolEntry* fn = table.lookupFunction(call->value);
    if (!fn) {
        reportError(call->line,
            "la funcion '" + call->value + "' no ha sido declarada.");
        return "<error>";
    }
    vector<string> argTypes;
    if (!call->children.empty() && call->children[0]->kind == N_ARGUMENTOS) {
        for (const Node* arg : call->children[0]->children) {
            argTypes.push_back(visitExpr(arg));
        }
    }
    // S9: cantidad de argumentos
    if (argTypes.size() != fn->paramTypes.size()) {
        reportError(call->line,
            "la llamada a '" + call->value + "' recibe " +
            to_string(argTypes.size()) + " argumento(s) pero se declararon " +
            to_string(fn->paramTypes.size()) + ".");
    } else {
        // S9: tipos de argumentos (permitiendo int->float)
        for (size_t i = 0; i < argTypes.size(); ++i) {
            if (!isAssignable(fn->paramTypes[i], argTypes[i])) {
                reportError(call->line,
                    "argumento " + to_string(i + 1) + " de '" + call->value +
                    "': se esperaba '" + fn->paramTypes[i] +
                    "' pero se recibio '" + argTypes[i] + "'.");
            }
        }
    }
    return fn->returnType;
}

// ---------- expresiones ----------

string SemanticAnalyzer::visitIdRef(const Node* n) {
    const SymbolEntry* s = table.lookupInScope(n->value, currentContext);
    if (!s) s = table.lookupGlobal(n->value);
    if (!s || s->category == CAT_FUNCION) {
        reportError(n->line,
            "la variable '" + n->value + "' no ha sido declarada.");
        return "<error>";
    }
    string t = s->type;
    for (const Node* idx : n->children) {
        if (idx->kind != N_INDICE) continue;
        if (!idx->children.empty()) {
            string it = visitExpr(idx->children[0]);
            if (it != "<error>" && !isInteger(it)) {
                reportError(n->line,
                    "el indice del arreglo '" + n->value +
                    "' debe ser int (es '" + it + "').");
            }
        }
        if (isArray(t)) {
            size_t comma = t.find(',');
            if (comma != string::npos && t.back() == ')') {
                t = t.substr(comma + 1, t.size() - comma - 2);
            }
        }
    }
    return t;
}

string SemanticAnalyzer::visitExpr(const Node* n) {
    if (!n) return "<error>";
    switch (n->kind) {
        case N_NUM_INT:      return "int";
        case N_NUM_DEC:      return "float";
        case N_TEXTO:        return "texto";
        case N_ID_REF:       return visitIdRef(n);
        case N_FUNCION_CALL: return visitFuncionCall(n);

        case N_UNARY: {
            if (n->children.empty()) return "<error>";
            string t = visitExpr(n->children[0]);
            if (n->label == "!") {
                if (t != "<error>" && !isBoolean(t)) {
                    reportError(n->line,
                        "el operador '!' requiere un operando boolean (es '" + t + "').");
                    return "<error>";
                }
                return "boolean";
            }
            // '+' o '-' unario
            if (t != "<error>" && !isNumeric(t)) {
                reportError(n->line,
                    "el operador unario '" + n->label +
                    "' requiere un operando numerico (es '" + t + "').");
                return "<error>";
            }
            return t;
        }

        case N_BINOP: {
            if (n->children.size() < 2) return "<error>";
            string a = visitExpr(n->children[0]);
            string b = visitExpr(n->children[1]);
            const string& op = n->label;

            // Logicos
            if (op == "&&" || op == "||") {
                if ((a != "<error>" && !isBoolean(a)) ||
                    (b != "<error>" && !isBoolean(b))) {
                    reportError(n->line,
                        "el operador '" + op + "' requiere operandos boolean.");
                    return "<error>";
                }
                return "boolean";
            }
            // Relacionales
            if (op == "==" || op == "!=" || op == "<" || op == "<=" ||
                op == ">"  || op == ">=") {
                if (a != "<error>" && b != "<error>") {
                    bool bothNum  = isNumeric(a) && isNumeric(b);
                    bool bothBool = isBoolean(a) && isBoolean(b);
                    bool sameChar = (a == "char" && b == "char");
                    if (!(bothNum || bothBool || sameChar)) {
                        reportError(n->line,
                            "comparacion '" + op +
                            "' entre tipos incompatibles '" + a + "' y '" + b + "'.");
                        return "<error>";
                    }
                }
                return "boolean";
            }
            // Modulo: exige int
            if (op == "%") {
                if ((a != "<error>" && !isInteger(a)) ||
                    (b != "<error>" && !isInteger(b))) {
                    reportError(n->line,
                        "el operador '%' requiere operandos int.");
                    return "<error>";
                }
                return "int";
            }
            // Aritmeticos + - * /
            if (op == "+" || op == "-" || op == "*" || op == "/") {
                if ((a != "<error>" && !isNumeric(a)) ||
                    (b != "<error>" && !isNumeric(b))) {
                    reportError(n->line,
                        "el operador '" + op +
                        "' requiere operandos numericos (recibio '" +
                        a + "' y '" + b + "').");
                    return "<error>";
                }
                return arithResult(a, b);
            }
            return "<error>";
        }

        default:
            return "<error>";
    }
}
