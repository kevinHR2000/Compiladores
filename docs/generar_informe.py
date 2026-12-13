# -*- coding: utf-8 -*-
"""
Genera el Informe Tecnico (Fase 3 - Analizador Semantico LP) en .docx.
Grupo 6 - Compiladores 2026-II.
Longitud objetivo: <= 8 paginas.
"""
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_ALIGN_VERTICAL
from docx.oxml.ns import qn
from docx.oxml import OxmlElement


OUTPUT = r"D:\01_Universidad\2026_II\Compiladores\docs\Informe_Tecnico_LP_Fase3.docx"


def set_cell_shade(cell, hex_color):
    tc_pr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), hex_color)
    tc_pr.append(shd)


def add_heading(doc, text, level=1):
    h = doc.add_heading(text, level=level)
    for run in h.runs:
        run.font.color.rgb = RGBColor(0x40, 0x40, 0x40)
    return h


def add_paragraph(doc, text, bold=False, size=10):
    p = doc.add_paragraph()
    run = p.add_run(text)
    run.font.name = "Calibri"
    run.font.size = Pt(size)
    run.bold = bold
    return p


def add_code(doc, text, size=9):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(0.5)
    p.paragraph_format.space_before = Pt(2)
    p.paragraph_format.space_after = Pt(2)
    run = p.add_run(text)
    run.font.name = "Consolas"
    run.font.size = Pt(size)
    return p


def add_table(doc, headers, rows, col_widths_cm=None):
    tbl = doc.add_table(rows=1 + len(rows), cols=len(headers))
    tbl.style = "Light Grid"
    hdr = tbl.rows[0].cells
    for i, h in enumerate(headers):
        hdr[i].text = ""
        p = hdr[i].paragraphs[0]
        r = p.add_run(h)
        r.bold = True
        r.font.size = Pt(9)
        r.font.color.rgb = RGBColor(0xFF, 0xFF, 0xFF)
        set_cell_shade(hdr[i], "595959")
    for ri, row in enumerate(rows):
        for ci, val in enumerate(row):
            cell = tbl.rows[ri + 1].cells[ci]
            cell.text = ""
            p = cell.paragraphs[0]
            r = p.add_run(str(val))
            r.font.size = Pt(9)
    if col_widths_cm:
        for ri in range(len(tbl.rows)):
            for ci, w in enumerate(col_widths_cm):
                tbl.rows[ri].cells[ci].width = Cm(w)
    return tbl


def main():
    doc = Document()

    # Configuracion general: margenes y estilo base
    for section in doc.sections:
        section.top_margin = Cm(2)
        section.bottom_margin = Cm(2)
        section.left_margin = Cm(2)
        section.right_margin = Cm(2)
    style = doc.styles["Normal"]
    style.font.name = "Calibri"
    style.font.size = Pt(10)

    # ----------- Portada -----------
    title = doc.add_paragraph()
    title.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = title.add_run("INFORME TECNICO\nCompilador del Lenguaje LP")
    r.bold = True
    r.font.size = Pt(18)
    r.font.color.rgb = RGBColor(0x40, 0x40, 0x40)

    sub = doc.add_paragraph()
    sub.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = sub.add_run("Fase 3 - Analizador Semantico")
    r.font.size = Pt(14)

    meta = doc.add_paragraph()
    meta.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = meta.add_run("Curso de Compiladores - 2026-II\nGrupo 6")
    r.font.size = Pt(11)

    doc.add_paragraph()

    # ----------- 1. Introduccion -----------
    add_heading(doc, "1. Introduccion", 1)
    add_paragraph(doc,
        "Este informe describe la implementacion completa del compilador del lenguaje LP "
        "a lo largo de las tres fases del proyecto: analizador lexico, analizador sintactico "
        "y analizador semantico. La ultima fase, objeto principal de este documento, aplica "
        "el esquema de traduccion C-Simplificado sobre la gramatica LL(1) de LP y las reglas "
        "complementarias S1-S10 definidas por el curso. El compilador esta escrito en C++17 "
        "y sigue un flujo canonico: codigo fuente -> lexer -> parser -> AST -> analizador "
        "semantico -> diagnostico.")

    # ----------- 2. Arquitectura general -----------
    add_heading(doc, "2. Arquitectura general", 1)
    add_paragraph(doc,
        "El compilador esta organizado en modulos independientes que se integran mediante "
        "un Main unico. Cada modulo tiene una responsabilidad clara y publica una interfaz "
        "minima:")

    add_table(doc,
        ["Modulo", "Archivos", "Responsabilidad"],
        [
            ["Lexer", "Lexer.h/.cpp", "Lectura del archivo y produccion de tokens."],
            ["Token", "Token.h", "Enum TokenType y struct Token con lexema, linea y columna."],
            ["Parser", "Parser.h/.cpp", "Descenso recursivo con 2 lookahead; construye el AST."],
            ["AST", "AST.h/.cpp", "Nodo generico (kind, label, value, line, children) y salida DOT."],
            ["SymbolTable", "SymbolTable.h/.cpp", "Entradas con nombre/tipo/ancho/offset/contexto/categoria/linea."],
            ["SemanticAnalyzer", "SemanticAnalyzer.h/.cpp", "Aplica reglas S1-S10 recorriendo el AST."],
            ["Main", "Main.cpp", "Orquestacion de fases, banderas CLI y menu interactivo."],
        ],
        col_widths_cm=[3.2, 4.5, 9.0])

    add_paragraph(doc, "El flujo de ejecucion es el siguiente:", bold=True)
    add_code(doc,
        "archivo.lp\n"
        "   |\n"
        "   v\n"
        " Lexer  ->  tokens  ->  Parser  ->  AST  ->  SemanticAnalyzer  ->  Diagnostico\n"
        "                                     |\n"
        "                                     +->  writeDot()  ->  .dot (Graphviz)\n"
        "\n"
        "Salida: (1) estado sintactico, (2) estado semantico con lista de errores,\n"
        "(3) tabla de simbolos ampliada.")

    # ----------- 3. Fase Lexica -----------
    add_heading(doc, "3. Fase Lexica (evidencia)", 1)
    add_paragraph(doc,
        "El Lexer reconoce numeros (NUM_INT, NUM_DEC), identificadores (ID), textos entre "
        "comillas (TEXTO), palabras reservadas (int, float, char, boolean, void, if, else, "
        "while, scanf, println, main, return, func), operadores (+, -, *, /, %, =, <, <=, "
        ">, >=, ==, !=, &&, ||, !) y simbolos (parentesis, corchetes, llaves, coma, punto y "
        "coma). Cada token conserva su linea y columna, informacion imprescindible para que "
        "las fases posteriores reporten errores con ubicacion exacta. La bandera --tokens del "
        "ejecutable imprime la lista completa como evidencia de esta fase.")

    # ----------- 4. Fase Sintactica -----------
    add_heading(doc, "4. Fase Sintactica (evidencia)", 1)
    add_paragraph(doc,
        "El Parser implementa descenso recursivo sobre la gramatica LL(1) de LP con dos "
        "tokens de lookahead (necesarios para distinguir 'void main' de 'void id'). Cada "
        "metodo parseXxx() reconoce un no terminal y retorna el subarbol del AST. El AST se "
        "serializa a texto con sangria (--ast) y a Graphviz (--dot). Para la Fase 3 se amplio "
        "parseAsignacion de modo que el lado izquierdo acepte acceso a arreglos "
        "(datos[i] = 3;), necesario para validar la regla S8.")

    add_paragraph(doc,
        "Se mantienen las estrategias de recuperacion de errores (panic-mode a ';' o '}') "
        "para reportar multiples errores en una misma corrida y no detenerse en el primer "
        "token inesperado.")

    # ----------- 5. Fase Semantica (el centro del informe) -----------
    add_heading(doc, "5. Fase Semantica", 1)

    add_heading(doc, "5.1 Tabla de Simbolos ampliada", 2)
    add_paragraph(doc,
        "La tabla original del lexer solo guardaba una lista plana de lexemas. Para el "
        "analisis semantico fue reescrita de modo que cada entrada almacene toda la "
        "informacion exigida por la especificacion del PDF del curso:")
    add_table(doc,
        ["Campo", "Tipo / Valor", "Descripcion"],
        [
            ["name", "string", "Lexema del identificador."],
            ["type", "string", "'int', 'float', 'char', 'boolean', 'void' o 'array(N,T)'."],
            ["width", "int", "Tamano en bytes. int=4, float=8, char=1, boolean=1."],
            ["offset", "int", "Desplazamiento dentro del contexto; se incrementa con el width."],
            ["context", "string", "'main', nombre de funcion, o '' si es una funcion global."],
            ["category", "enum", "variable, parametro, funcion, (lexico) heredado."],
            ["line", "int", "Linea del fuente donde se declaro."],
            ["returnType, paramTypes", "string/list", "Firma completa para funciones."],
        ],
        col_widths_cm=[4.0, 3.5, 9.5])

    add_paragraph(doc,
        "La clase SymbolTable publica tres operaciones principales: addTS (inserta variable "
        "o parametro), addFunction (registra firma de funcion y promueve entradas lexicas "
        "para no duplicar filas) y las busquedas lookupInScope / lookupGlobal / lookupFunction. "
        "La impresion final muestra una tabla formateada con todas las columnas, lo cual "
        "constituye la evidencia visible de la Fase 3.")

    add_heading(doc, "5.2 Atributos del esquema de traduccion", 2)
    add_paragraph(doc,
        "El analizador implementa los atributos descritos en el PDF del curso:")
    add_table(doc,
        ["Atributo", "Significado", "Donde se calcula / propaga"],
        [
            ["type", "Tipo de dato resultante de una produccion.", "typeOfTipoNode, visitExpr."],
            ["width", "Ancho en bytes del tipo.", "widthOfBase, widthOfTipoNode."],
            ["context", "Ambito (funcion actual o 'main').", "currentContext en visitFuncionDecl/visitPrincipal."],
            ["offset", "Desplazamiento acumulado.", "currentOffset, se incrementa al declarar."],
            ["lexval", "Lexema del token (id o literal numerico).", "Node::value (propagado desde Token::lexeme)."],
        ],
        col_widths_cm=[2.8, 5.5, 8.7])

    add_heading(doc, "5.3 Reglas semanticas implementadas", 2)
    add_paragraph(doc,
        "Se implementaron las diez reglas complementarias S1-S10 del PDF, mas la conversion "
        "implicita int->float (rechazando float->int sin conversion explicita):")
    add_table(doc,
        ["Codigo", "Regla", "Metodo que la aplica"],
        [
            ["S1", "Variable declarada antes de uso.", "visitIdRef, visitAsignacion"],
            ["S2", "No redeclarar en el mismo ambito.", "SymbolTable::addTS (retorna false)"],
            ["S3", "Asignacion con tipos compatibles.", "visitAsignacion + isAssignable"],
            ["S4", "Aritmetica con operandos numericos (% exige int).", "visitExpr: N_BINOP rama +-*/%"],
            ["S5", "Logicas con operandos boolean.", "visitExpr: &&, ||, !"],
            ["S6", "Comparaciones entre tipos compatibles -> boolean.", "visitExpr: rama relacional"],
            ["S7", "Condicion de if/while boolean.", "visitIf, visitWhile"],
            ["S8", "Indice de arreglo int.", "visitIdRef, visitAsignacion, visitScanf"],
            ["S9", "Llamada: cantidad y tipos de argumentos.", "visitFuncionCall"],
            ["S10", "Return compatible con tipo declarado.", "visitReturn"],
        ],
        col_widths_cm=[1.5, 8.5, 7.0])

    add_heading(doc, "5.4 Estrategia de recorrido", 2)
    add_paragraph(doc,
        "El analizador realiza dos pasadas sobre el AST. La primera, preregisterFunctions, "
        "registra las firmas de todas las funciones del programa antes del analisis para "
        "permitir llamadas a funciones declaradas mas adelante. La segunda, visitPrograma, "
        "recorre nodo por nodo aplicando la regla correspondiente segun el NodeKind. Las "
        "expresiones se evaluan en visitExpr, que retorna un string con el tipo calculado "
        "('int', 'float', 'boolean', 'char', 'texto', 'array(N,T)' o '<error>' para evitar "
        "cascadas de reportes).")

    add_heading(doc, "5.5 Formato de salida", 2)
    add_paragraph(doc, "El diagnostico sigue el formato propuesto en el PDF:")
    add_code(doc,
        "===== ANALISIS SEMANTICO =====\n"
        "Error semantico en linea 5: la variable 'altura' no ha sido declarada.\n"
        "Error semantico en linea 7: tipos incompatibles en asignacion: ...\n"
        "\n"
        "Resultado: PROGRAMA SEMANTICAMENTE INVALIDO (2 error(es))")
    add_paragraph(doc,
        "El analisis no se detiene ante el primer error: continua recorriendo el AST y "
        "acumula los mensajes en una lista para reportar varios en la misma corrida, "
        "cumpliendo el requisito del PDF.")

    # ----------- 6. Casos de prueba -----------
    add_heading(doc, "6. Casos de prueba y evidencias", 1)
    add_paragraph(doc,
        "La carpeta tests/semantico/ contiene un programa .lp por cada uno de los casos "
        "obligatorios listados en la especificacion:")
    add_table(doc,
        ["Archivo", "Caso cubierto", "Esperado"],
        [
            ["sem_valido_basico.lp", "Declaracion + asignacion + if/while.", "VALIDO"],
            ["sem_valido_funciones.lp", "Funciones, parametros, llamadas, arreglos.", "VALIDO"],
            ["sem_invalido_no_declarada.lp", "Variable no declarada (S1).", "INVALIDO"],
            ["sem_invalido_duplicada.lp", "Duplicada en mismo ambito (S2).", "INVALIDO"],
            ["sem_invalido_tipo_asignacion.lp", "Texto -> int (S3).", "INVALIDO"],
            ["sem_invalido_aritmetica_bool.lp", "Aritmetica con boolean (S4).", "INVALIDO"],
            ["sem_invalido_cond_if.lp", "Condicion no boolean en if (S7).", "INVALIDO"],
            ["sem_invalido_indice.lp", "Indice float en arreglo (S8).", "INVALIDO"],
            ["sem_invalido_llamada.lp", "Llamada mal: #args, tipo, no declarada (S9).", "INVALIDO"],
            ["sem_invalido_return.lp", "Return float en funcion int (S10).", "INVALIDO"],
        ],
        col_widths_cm=[5.5, 8.5, 2.5])

    add_paragraph(doc,
        "La verificacion extremo a extremo (lexer -> parser -> semantico) se realiza con:")
    add_code(doc,
        "./src/Main.exe tests/semantico/sem_valido_funciones.lp\n"
        "./src/Main.exe tests/semantico/sem_invalido_no_declarada.lp --no-dot\n"
        "./src/Main.exe src/valido_e2_completo.lp --tokens --no-sem   (evidencia lexer+parser)")

    # ----------- 7. Compilacion y ejecucion -----------
    add_heading(doc, "7. Compilacion y ejecucion", 1)
    add_code(doc,
        "g++ -std=c++17 src/Main.cpp src/Lexer.cpp src/SymbolTable.cpp \\\n"
        "    src/Parser.cpp src/AST.cpp src/SemanticAnalyzer.cpp \\\n"
        "    -o src/Main.exe")
    add_paragraph(doc,
        "Banderas disponibles del ejecutable:")
    add_table(doc,
        ["Bandera", "Efecto"],
        [
            ["(sin bandera)", "Menu interactivo con la lista de .lp disponibles."],
            ["--tokens", "Imprime la lista de tokens (evidencia del lexer)."],
            ["--no-ast", "Omite impresion del AST con sangria."],
            ["--no-dot", "Omite la generacion del .dot."],
            ["--no-sem", "Omite el analisis semantico."],
            ["--dot <path>", "Fuerza el nombre del archivo .dot de salida."],
        ],
        col_widths_cm=[4.0, 12.5])

    # ----------- 8. Conclusiones -----------
    add_heading(doc, "8. Conclusiones", 1)
    add_paragraph(doc,
        "El compilador queda integrado de principio a fin: el lexer provee tokens con linea "
        "y columna, el parser produce un AST con etiquetas y lexemas, y el analizador "
        "semantico amplia la tabla de simbolos con los campos del PDF y aplica las reglas "
        "S1-S10. El diagnostico final es claro y reproducible, el analizador reporta varios "
        "errores en una sola corrida y la tabla de simbolos muestra evidencia visible del "
        "trabajo realizado en esta fase. Los 10 programas de prueba (2 validos y 8 invalidos) "
        "cubren todos los casos obligatorios del enunciado.")

    add_paragraph(doc,
        "Se mantuvieron sin cambio los componentes previos (lexer y gramatica del parser) "
        "para preservar las evidencias de las fases anteriores; los puntos donde si fue "
        "necesario modificar codigo heredado estan marcados internamente con el comentario "
        "// [Fase 3 - Semantico], lo que permite auditar de un vistazo el aporte de esta "
        "ultima entrega.")

    doc.save(OUTPUT)
    print("Informe generado:", OUTPUT)


if __name__ == "__main__":
    main()
