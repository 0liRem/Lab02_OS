#include <stdio.h>
#include <time.h>

int main() {
    clock_t inicio, fin;
    double tiempo_total;
    
    inicio = clock();
    
    for (int i = 0; i < 1000000; i++) {
        if (i % 100000 == 0) {
            printf("Iteración: %d\n", i);
        }
    }
    
    for (int j = 0; j < 1000000; j++) {
        if (j % 100000 == 0) {
            printf("Iteración: %d\n", j);
        }
    }
    
    for (int k = 0; k < 1000000; k++) {
        if (k % 100000 == 0) {
            printf("Iteración: %d\n", k);
        }
    }
    
    fin = clock();
    tiempo_total = (double)(fin - inicio) / CLOCKS_PER_SEC;
    printf("Tiempo total: %f segundos\n", tiempo_total);
    
    return 0;
}