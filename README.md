# Compiladores
Evidencias Grupo 6 — Proyecto LP

## Objetivo
Implementar en C++ un compilador para el lenguaje LP, compuesto por:
1. **Analizador léxico (Lexer)** — fases 1 a 3.
2. **Analizador sintáctico (Parser)** — dos entregables (30% + 70%), AST serializable a Graphviz.
3. **Analizador semántico (SemanticAnalyzer)** — Fase 3: tabla de símbolos ampliada y validación de las reglas S1–S10.

## Estructura del proyecto
```
src/      Codigo fuente (Main, Lexer, SymbolTable, Token, Parser, AST, SemanticAnalyzer)
tests/              Archivos de prueba del parser (E2)
tests/semantico/    Archivos de prueba de la Fase 3 (validos e invalidos)
docs/               Material del curso (gramatica, especificaciones, reglas semanticas)
```

Documentos de referencia en `docs/`:
- `Gramatica_LP_LL1.pdf` — gramática LL(1) de LP.
- `Especificaciones_Analizador_Semantico_LP.pdf` — Fase 3 (nuevo).
- `Reglas_Semanticas_LP.pdf` — reglas S1–S10 (nuevo).

## Compilar
```
g++ -std=c++17 src/Main.cpp src/Lexer.cpp src/SymbolTable.cpp src/Parser.cpp src/AST.cpp src/SemanticAnalyzer.cpp -o src/Main.exe
```
En VS Code: `Ctrl+Shift+B` ejecuta la tarea "Compilar LexLP".

## Ejecutar

### Modo interactivo (menú)
```
./src/Main.exe
```
Muestra la lista de `.lp` incluidos (válidos e inválidos, de todas las fases) y permite elegir uno. Por defecto imprime AST, genera `.dot` y corre el analizador semántico.

### Modo CLI
```
./src/Main.exe <archivo.lp> [banderas]
```

| Bandera | Efecto |
|---|---|
| `--tokens` | Imprime la lista de tokens antes del análisis (evidencia del lexer). |
| `--no-ast` | Omite impresión del AST con sangría. |
| `--no-dot` | Omite generación del `.dot` (Graphviz). |
| `--no-sem` | Omite el análisis semántico (solo lexer + parser + AST). |
| `--dot [salida.dot]` | Fuerza el nombre del `.dot`. Si se omite, usa `<archivo>.dot`. |

### Ejemplos
```
./src/Main.exe tests/semantico/sem_valido_funciones.lp
./src/Main.exe tests/semantico/sem_invalido_no_declarada.lp --no-dot
./src/Main.exe src/valido_e2_completo.lp --tokens --no-sem
dot -Tpng tests/valido_e2_funciones.dot -o tests/valido_e2_funciones.png
```

### Código de salida
- `0` → programa aceptado por todas las fases activadas.
- `1` → errores (sintácticos y/o semánticos) o problema al abrir el archivo.

## Formato de salida del Analizador Semántico
```
===== ANALISIS SEMANTICO =====
Error semantico en linea N: <descripcion>
...
Resultado: PROGRAMA SEMANTICAMENTE [VALIDO | INVALIDO]
```
El analizador no se detiene ante el primer error: continúa recorriendo el AST para reportar varios en la misma corrida.

Al final se imprime la **Tabla de Símbolos** ampliada con columnas Nombre / Tipo / Ancho / Offset / Contexto / Categoría / Línea.

## Programas de prueba de la Fase 3

Carpeta `tests/semantico/`.

| Archivo | Caso obligatorio | Resultado esperado |
|---|---|---|
| `sem_valido_basico.lp` | Declaración + asignación compatible + if/while | Válido |
| `sem_valido_funciones.lp` | Funciones, parámetros, llamadas, arreglos, conversión int→float | Válido |
| `sem_invalido_no_declarada.lp` | Uso de variable no declarada (S1) | Inválido |
| `sem_invalido_duplicada.lp` | Declaración duplicada en mismo ámbito (S2) | Inválido |
| `sem_invalido_tipo_asignacion.lp` | Asignación de texto a int (S3) | Inválido |
| `sem_invalido_aritmetica_bool.lp` | Operación aritmética con operando boolean (S4) | Inválido |
| `sem_invalido_cond_if.lp` | Condición numérica en `if` (S7) | Inválido |
| `sem_invalido_indice.lp` | Índice de arreglo no entero (S8) | Inválido |
| `sem_invalido_llamada.lp` | Llamada con cantidad / tipos incorrectos / función no declarada (S9) | Inválido |
| `sem_invalido_return.lp` | Retorno incompatible con el tipo declarado (S10) | Inválido |

## Reglas semánticas implementadas (según PDF del curso)

| Código | Regla | Implementación |
|---|---|---|
| S1 | Toda variable usada debe estar declarada | `SemanticAnalyzer::visitIdRef` / `visitAsignacion` |
| S2 | No se permite redeclarar en el mismo ámbito | `SymbolTable::addTS` devuelve `false` → reporte |
| S3 | Asignación con tipos compatibles (incluye int→float) | `visitAsignacion` + `isAssignable` |
| S4 | Aritmética (+ - * / %) con operandos numéricos (% exige int) | `visitExpr::N_BINOP` |
| S5 | Operaciones lógicas (&& ‖ !) con operandos boolean | `visitExpr::N_BINOP` + `N_UNARY` |
| S6 | Comparaciones entre tipos compatibles → boolean | `visitExpr::N_BINOP` (rama relacional) |
| S7 | Condición de `if`/`while` debe ser boolean | `visitIf` / `visitWhile` |
| S8 | Índice de arreglo debe ser int | `visitIdRef`, `visitAsignacion`, `visitScanf` |
| S9 | Llamada: cantidad y tipos de argumentos coinciden | `visitFuncionCall` |
| S10 | Return compatible con tipo declarado | `visitReturn` |

Conversión implícita `int → float` permitida; `float → int` requiere conversión explícita (rechazada).

## Tabla de símbolos — campos ampliados en Fase 3

| Campo | Descripción |
|---|---|
| Nombre | Lexema del identificador |
| Tipo | `int`, `float`, `char`, `boolean`, `void` o `array(N, T)` |
| Ancho | Tamaño en bytes (int=4, float=8, char=1, boolean=1; arreglos = N × ancho_elem) |
| Offset | Desplazamiento dentro del contexto |
| Contexto | `main` o nombre de función (vacío para funciones globales) |
| Categoría | `variable`, `parametro`, `funcion`, `(lexico)` para entradas heredadas del lexer sin promover |
| Línea | Línea del archivo fuente donde se declaró |

## Archivos de prueba de fases anteriores

### Entregable 1 (`src/`)
- `valido1.lp` — ejemplo mínimo + nota: incluye `a = 2+3*4;` sin declarar `a` → sintácticamente OK, semánticamente INVÁLIDO (buena evidencia de la Fase 3).
- `valido2.lp` — múltiples IDs por declaración, arreglos (`float[10] notas`), varios tipos base.
- `invalido1.lp` — falta `;` al final de una declaración.
- `invalido2.lp` — llave `{` sin cerrar.
- `invalido3.lp` — paréntesis `(` sin cerrar en `main`.

### Entregable 2
- `src/valido_e2_completo.lp` — ejemplo integral (if/else, while, println, return).
- `tests/valido_e2_expresiones.lp` — jerarquía completa de precedencia.
- `tests/valido_e2_funciones.lp` — funciones con parámetros, llamadas (`func`), `scanf`, arreglos.
- `tests/invalido_e2_if.lp` — falta `)` en la condición del `if`.
- `tests/invalido_e2_return.lp` — `return;` sin expresión.

## Notas sobre la gramática y la implementación
- **`void` opcional antes de `main`**: el parser acepta ambos.
- **Dimensión de arreglos va con el TIPO**: en LP se escribe `float[10] notas;`, NO `float notas[10];`.
- **`func` palabra reservada**: para la producción `FUNCION → func id ( ARGUMENTOS )`.
- **Lookahead de 2 tokens** en `parsePrograma` para distinguir `void main` de `void foo`.
- **Lhs de asignación con índice**: la Fase 3 amplió `parseAsignacion` para aceptar `datos[i] = ...` (necesario para validar la regla S8).
- **Pre-registro de funciones**: `SemanticAnalyzer::preregisterFunctions` registra todas las firmas antes del análisis, permitiendo llamadas a funciones declaradas más adelante.

## Entregas
### Léxico (cerradas)
- 15/09: lectura + NUM_INT + NUM_DEC
- 22/09: ID + TEXTO + palabras reservadas + tabla de símbolos
- 29/09: operadores + integración + lista de tokens + errores

### Sintáctico (cerradas)
- **13/11 — Entregable 1 (30%)**
- **24/11 — Entregable 2 (70%)**

### Semántico (Fase 3)
- **10/12 — N1 (informe + repositorio)** por Google Classroom.
- **N2** — presentación y demostración en laboratorio.
- **N3** — ejercicios en clase.
