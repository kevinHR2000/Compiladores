#include "Lexer.h"
#include "Parser.h"  
#include "AST.h"
#include "SemanticAnalyzer.h"           // [Fase 3 - Semantico]
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// =====================================================================
// Main: punto de entrada del compilador LP (Fase 3 - Analizador Semantico).
// Flujo:
//   archivo.lp -> Lexer -> Parser -> AST -> SemanticAnalyzer -> Diagnostico
//
// Uso:
//   Main.exe                                   -> MENU interactivo
//   Main.exe archivo.lp                        -> lexer + parser + semantico
//   Main.exe archivo.lp --tokens               -> + lista de tokens
//   Main.exe archivo.lp --no-ast               -> omite impresion del AST
//   Main.exe archivo.lp --no-dot               -> omite generacion del .dot
//   Main.exe archivo.lp --no-sem               -> omite analisis semantico
//   Main.exe archivo.lp --dot salida.dot       -> fuerza nombre del .dot
// =====================================================================

// Lista de archivos .lp que ofrece el menu interactivo.
// [Fase 3 - Semantico] Se agrega la carpeta tests/semantico/*.lp.
static const vector<string>& menuFiles() {
    static const vector<string> files = {
        // Fase 3 - semantico (validos)
        "tests/semantico/sem_valido_basico.lp",
        "tests/semantico/sem_valido_funciones.lp",
        // Fase 3 - semantico (invalidos: uno por regla)
        "tests/semantico/sem_invalido_no_declarada.lp",
        "tests/semantico/sem_invalido_duplicada.lp",
        "tests/semantico/sem_invalido_tipo_asignacion.lp",
        "tests/semantico/sem_invalido_aritmetica_bool.lp",
        "tests/semantico/sem_invalido_cond_if.lp",
        "tests/semantico/sem_invalido_indice.lp",
        "tests/semantico/sem_invalido_llamada.lp",
        "tests/semantico/sem_invalido_return.lp",
        // Validos arrastrados del parser para evidencia extremo-a-extremo
        "src/valido_e2_completo.lp",
        "tests/valido_e2_funciones.lp",
        "tests/valido_e2_expresiones.lp",
    };
    return files;
}

static bool hasFlag(int argc, char* argv[], const string& flag) {
    for (int i = 2; i < argc; ++i) {
        if (string(argv[i]) == flag) return true;
    }
    return false;
}

// Devuelve el argumento que sigue a --dot, o cadena vacia si no hay.
static string dotOutputPath(int argc, char* argv[]) {
    for (int i = 2; i < argc; ++i) {
        if (string(argv[i]) == "--dot" && i + 1 < argc) {
            string next = argv[i + 1];
            if (next.size() >= 2 && next.substr(0, 2) == "--") return "";
            return next;
        }
    }
    return "";
}

// "tests/foo.lp" -> "tests/foo.dot"
static string defaultDotPath(const string& source) {
    size_t dot = source.find_last_of('.');
    if (dot == string::npos) return source + ".dot";
    return source.substr(0, dot) + ".dot";
}

// Nucleo del flujo: lexer -> parser -> AST -> semantico -> salidas opcionales.
static int runAnalysis(const string& sourcePath,
                       bool showTokens, bool showAst, bool genDot, bool runSem,
                       const string& customDotPath) {
    // ---------- Fase opcional: imprimir lista de tokens ----------
    if (showTokens) {
        Lexer lexerLex;
        if (!lexerLex.loadFile(sourcePath)) return 1;

        cout << "===== LISTA DE TOKENS =====" << endl;
        cout << "TIPO\t\tLEXEMA\t\tLINEA\tCOL\tTOKEN" << endl;
        cout << "---------------------------------------------------------" << endl;

        Token token = lexerLex.getNextToken();
        while (token.type != TOKEN_EOF) {
            cout << token.getTypeString() << "\t\t"
                 << token.lexeme << "\t\t"
                 << token.line << "\t"
                 << token.column << "\t";
            if (token.type == TOKEN_ID) {
                cout << "<ID," << token.attribute << ">";
            } else {
                cout << "<" << token.getTypeString() << ">";
            }
            cout << endl;
            token = lexerLex.getNextToken();
        }
        cout << "EOF\t\t\t\t" << token.line << "\t" << token.column << endl;
    }

    // ---------- Fase principal: analisis sintactico ----------
    Lexer lexer;
    if (!lexer.loadFile(sourcePath)) return 1;

    cout << "\n===== ANALISIS SINTACTICO =====" << endl;
    Parser parser(lexer);
    bool okParse = parser.parse();

    if (showAst) {
        cout << "\n===== ARBOL SINTACTICO (AST) =====" << endl;
        printAST(parser.getAST(), cout);
    }

    if (genDot) {
        string outPath = customDotPath.empty() ? defaultDotPath(sourcePath)
                                               : customDotPath;
        writeDot(parser.getAST(), outPath);
        cout << "\n[AST] Grafo Graphviz generado en: " << outPath << endl;
    }

    // ---------- [Fase 3 - Semantico] Analisis semantico ----------
    // La tabla de simbolos del lexer se reutiliza y se amplia con los
    // campos (tipo, ancho, offset, contexto, categoria).
    bool okSem = true;
    if (runSem) {
        if (!okParse) {
            cout << "\n[Semantico] Omitido: el programa no es sintacticamente valido." << endl;
        } else {
            SemanticAnalyzer sem(lexer.getSymbolTableMut());
            okSem = sem.analyze(parser.getAST());
        }
    }

    // Tabla de simbolos: evidencia final (ahora con campos semanticos).
    lexer.getSymbolTable().print();

    return (okParse && okSem) ? 0 : 1;
}

// Modo interactivo.
static int runMenu() {
    const vector<string>& files = menuFiles();

    cout << "===== Compilador LP - Modo interactivo =====" << endl;
    cout << "Selecciona un archivo .lp para analizar:" << endl;
    for (size_t i = 0; i < files.size(); ++i) {
        cout << "  " << (i + 1) << ") " << files[i] << endl;
    }
    cout << "  0) Salir" << endl;
    cout << "Opcion: " << flush;

    int choice = -1;
    if (!(cin >> choice)) {
        cerr << "Entrada invalida." << endl;
        return 1;
    }
    if (choice == 0) {
        cout << "Hasta luego." << endl;
        return 0;
    }
    if (choice < 1 || static_cast<size_t>(choice) > files.size()) {
        cerr << "Opcion fuera de rango." << endl;
        return 1;
    }

    const string& sourcePath = files[choice - 1];
    cout << "\n>>> Analizando: " << sourcePath << " <<<" << endl;

    return runAnalysis(sourcePath,
                       /*showTokens*/ false,
                       /*showAst*/    true,
                       /*genDot*/     true,
                       /*runSem*/     true,
                       /*customDot*/  "");
}

int main(int argc, char* argv[]) {
    if (argc < 2) return runMenu();

    string sourcePath = argv[1];
    bool showTokens = hasFlag(argc, argv, "--tokens");
    bool showAst    = !hasFlag(argc, argv, "--no-ast");
    bool genDot     = !hasFlag(argc, argv, "--no-dot");
    bool runSem     = !hasFlag(argc, argv, "--no-sem");   // [Fase 3 - Semantico]
    string customDot = dotOutputPath(argc, argv);

    return runAnalysis(sourcePath, showTokens, showAst, genDot, runSem, customDot);
}
