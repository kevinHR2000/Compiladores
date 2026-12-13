// [Fase 3 - Semantico] S9: llamada con cantidad/tipos incorrectos.
int suma(int a, int b) {
    int r;
    r = a + b;
    return r;
}

void main() {
    int r;
    r = func suma(1);              // falta un argumento
    r = func suma(1, "dos");       // tipo incorrecto
    r = func inexistente(1, 2);    // funcion no declarada
}
