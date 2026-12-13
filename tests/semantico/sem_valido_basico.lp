// [Fase 3 - Semantico] Programa valido: declaracion + asignaciones + if/while.
void main() {
    int edad;
    float promedio;
    boolean activo;

    edad = 20;
    promedio = 15.5;
    activo = edad > 0 && promedio > 10.0;

    if (activo) {
        println("edad valida", edad);
    } else {
        println("no activo");
    }

    while (edad > 0) {
        edad = edad - 1;
    }
}
