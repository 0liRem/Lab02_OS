#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main() {
    printf("=== Programa iniciado (PID: %d) ===\n", getpid());
    
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("Error en fork()");
        return 1;
    }
    
    if (pid == 0) {
        printf("HIJO (PID: %d): Iniciando conteo hasta 4,000,000\n", getpid());
        
        for (int i = 1; i <= 4000000; i++) {
            printf("HIJO: %d\n", i);
        }
        
        printf("HIJO: Conteo completado. Terminando...\n");
        return 0;
    } else {
        printf("PADRE (PID: %d): Hijo creado con PID %d\n", getpid(), pid);
        printf("PADRE: Entrando en ciclo while infinito...\n");
        printf("PADRE: Presione Ctrl+C para terminar\n\n");
        
        int segundos = 0;
        while (1) {
            sleep(1);
            segundos++;
            if (segundos % 5 == 0) {
                printf("PADRE: Llevo %d segundos ejecutando\n", segundos);
            }
        }
        
        return 0;
    }
}