// [Fase 3 - Semantico] S10: tipo de retorno incompatible (float -> int).
int cuenta() {
    float f;
    f = 2.5;
    return f;      // se espera int, se retorna float (requiere conversion explicita)
}

void main() {
    int x;
    x = func cuenta();
}
