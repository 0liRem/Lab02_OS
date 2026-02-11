#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main() {
    printf("Proceso padre inicial (PID: %d)\n", getpid());
   
    pid_t pid1 = fork();
    
    if (pid1 == 0) {
        
        printf("Proceso hijo 1 (PID: %d, PPID: %d)\n", getpid(), getppid());
    } else {
    
        wait(NULL); // Esperar que termine el hijo sino explota
    }
    
    // Segundo fork
    pid_t pid2 = fork();
    
    if (pid2 == 0) {
        printf("Proceso hijo 2 (PID: %d, PPID: %d)\n", getpid(), getppid());
    } else {
        if (pid1 != 0) {
            wait(NULL);
        }
    }
    
    // Tercer fork
    pid_t pid3 = fork();
    
    if (pid3 == 0) {
        
        printf("Proceso hijo 3 (PID: %d, PPID: %d)\n", getpid(), getppid());
    } else {
        
        if (pid1 != 0 && pid2 != 0) { 
            wait(NULL);
        }
    }
    // Cuarto fork
    pid_t pid4 = fork();
    
    if (pid4 == 0) {
        
        printf("Proceso hijo 4 (PID: %d, PPID: %d)\n", getpid(), getppid());
    } else {
        
        if (pid1 != 0 && pid2 != 0 && pid3 != 0) { 
            wait(NULL);
        }
    }
    



    // resultados si terminan los programas
    if (pid1 != 0 && pid2 != 0 && pid3 != 0 && pid4 != 0) {
        printf("Proceso padre original (PID: %d) - Todos los hijos han terminado\n", getpid());
    }
    
    return 0;
}