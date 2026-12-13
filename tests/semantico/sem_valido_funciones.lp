// [Fase 3 - Semantico] Programa valido: funciones con parametros, llamada,
// conversion implicita int->float y arreglos con indice entero.
int suma(int a, int b) {
    int r;
    r = a + b;
    return r;
}

float promediar(int x, int y) {
    float p;
    p = x + y;
    p = p / 2;
    return p;
}

void main() {
    int[10] datos;
    int i, total;
    float media;

    i = 0;
    total = 0;
    datos[0] = 5;
    datos[1] = 7;

    while (i < 2) {
        total = total + datos[i];
        i = i + 1;
    }

    total = func suma(total, 100);
    media = func promediar(total, i);

    println("Total:", total, "Media:", media);
}
