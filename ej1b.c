#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main() {
    printf("Proceso padre inicial (PID: %d)\n", getpid());
    
    for (int i = 0; i < 4; i++) {
        pid_t pid = fork();
        
        if (pid == 0) {
            
            printf("Proceso hijo %d (PID: %d, PPID: %d)\n", i+1, getpid(), getppid());
            return 0; 
        } else if (pid > 0) {
            printf("Padre creó hijo %d con PID: %d\n", i+1, pid);
        } else {
            perror("Error en fork()");
            return 1;
        }
    }
    for (int i = 0; i < 4; i++) {
        wait(NULL);
    }
    printf("Proceso padre original (PID: %d) - Todos los hijos han terminado\n", getpid());




    
    return 0;
}