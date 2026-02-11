#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>
#include <sys/wait.h>
#define SHM_NAME "/ipc_shared_memory"
#define SHM_SIZE 4096
#define SOCKET_PATH "/tmp/ipc_socket"

int send_fd(int socket, int fd_to_send) {
    struct msghdr msg = {0};
    struct cmsghdr *cmsg;
    char buf[CMSG_SPACE(sizeof(int))];
    char dummy = 'X';
    struct iovec io = { .iov_base = &dummy, .iov_len = 1 };

    memset(buf, 0, sizeof(buf));
    
    msg.msg_iov = &io;
    msg.msg_iovlen = 1;
    msg.msg_control = buf;
    msg.msg_controllen = sizeof(buf);

    cmsg = CMSG_FIRSTHDR(&msg);
    cmsg->cmsg_level = SOL_SOCKET;
    cmsg->cmsg_type = SCM_RIGHTS;
    cmsg->cmsg_len = CMSG_LEN(sizeof(int));

    memcpy(CMSG_DATA(cmsg), &fd_to_send, sizeof(int));

    if (sendmsg(socket, &msg, 0) < 0) {
        perror("sendmsg");
        return -1;
    }

    return 0;
}


int recv_fd(int socket) {
    struct msghdr msg = {0};
    struct cmsghdr *cmsg;
    char buf[CMSG_SPACE(sizeof(int))];
    char dummy;
    struct iovec io = { .iov_base = &dummy, .iov_len = 1 };
    int received_fd;

    memset(buf, 0, sizeof(buf));

    msg.msg_iov = &io;
    msg.msg_iovlen = 1;
    msg.msg_control = buf;
    msg.msg_controllen = sizeof(buf);

    if (recvmsg(socket, &msg, 0) < 0) {
        perror("recvmsg");
        return -1;
    }

    cmsg = CMSG_FIRSTHDR(&msg);
    if (cmsg == NULL || cmsg->cmsg_type != SCM_RIGHTS) {
        fprintf(stderr, "Error: No se recibió un file descriptor válido\n");
        return -1;
    }

    memcpy(&received_fd, CMSG_DATA(cmsg), sizeof(int));
    return received_fd;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <n> <x>\n", argv[0]);
        fprintf(stderr, "  n: número divisor\n");
        fprintf(stderr, "  x: carácter a escribir\n");
        return 1;
    }

    int n = atoi(argv[1]);
    char x = argv[2][0];

    if (n <= 0) {
        fprintf(stderr, "Error: n debe ser un número positivo\n");
        return 1;
    }

    int shm_fd;
    int is_creator = 0;
    int sock = -1;
    int received_fd = -1;

    // ESPACIO MEMORIA COMPARTIDA
    shm_fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0666);
    
    if (shm_fd >= 0) {
        //printf(SE CREA))
        is_creator = 1;
        if (ftruncate(shm_fd, SHM_SIZE) == -1) {
            perror("ftruncate");
            close(shm_fd);
            shm_unlink(SHM_NAME);
            return 1;
        }

        //socket
        sock = socket(AF_UNIX, SOCK_STREAM, 0);
        if (sock < 0) {
            perror("socket");
            close(shm_fd);
            shm_unlink(SHM_NAME);
            return 1;
        }

        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

        unlink(SOCKET_PATH);

        if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            perror("bind");
            close(sock);
            close(shm_fd);
            shm_unlink(SHM_NAME);
            return 1;
        }

        if (listen(sock, 1) < 0) {
            perror("listen");
            close(sock);
            close(shm_fd);
            shm_unlink(SHM_NAME);
            unlink(SOCKET_PATH);
            return 1;
        }

        printf("Proceso creador: Esperando conexión para enviar fd...\n");
        
        int client_sock = accept(sock, NULL, NULL);
        if (client_sock < 0) {
            perror("accept");
            close(sock);
            close(shm_fd);
            shm_unlink(SHM_NAME);
            unlink(SOCKET_PATH);
            return 1;
        }

        printf("Proceso creador: Enviando fd=%d al otro proceso\n", shm_fd);
        if (send_fd(client_sock, shm_fd) < 0) {
            close(client_sock);
            close(sock);
            close(shm_fd);
            shm_unlink(SHM_NAME);
            unlink(SOCKET_PATH);
            return 1;
        }

        close(client_sock);
        
    } else if (errno == EEXIST) {
        //printf(memoriaexistente);
        is_creator = 0;
        //sleep para que el socket cargue
        usleep(100000);
                sock = socket(AF_UNIX, SOCK_STREAM, 0);
        if (sock < 0) {
            perror("socket");
            return 1;
        }

        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

        int retry_count = 0;
        while (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0 && retry_count < 10) {
            usleep(100000);
            retry_count++;
        }

        if (retry_count >= 10) {
            perror("connect");
            close(sock);
            return 1;
        }

        printf("Proceso adherente: Recibiendo fd del proceso creador...\n");
        received_fd = recv_fd(sock);
        if (received_fd < 0) {
            close(sock);
            return 1;
        }

        printf("Proceso adherente: File descriptor recibido = %d\n", received_fd);

        close(received_fd);
        shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
        if (shm_fd < 0) {
            perror("shm_open");
            close(sock);
            return 1;
        }
    } else {
        perror("shm_open");
        return 1;
    }

    // Mappear la memoria
    char *shared_mem = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shared_mem == MAP_FAILED) {
        perror("mmap");
        close(shm_fd);
        if (is_creator) {
            shm_unlink(SHM_NAME);
            unlink(SOCKET_PATH);
        }
        if (sock >= 0) close(sock);
        return 1;
    }

    memset(shared_mem, 0, SHM_SIZE);
    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        munmap(shared_mem, SHM_SIZE);
        close(shm_fd);
        if (is_creator) {
            shm_unlink(SHM_NAME);
            unlink(SOCKET_PATH);
        }
        if (sock >= 0) close(sock);
        return 1;
    }

    // Fork
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        munmap(shared_mem, SHM_SIZE);
        close(shm_fd);
        if (is_creator) {
            shm_unlink(SHM_NAME);
            unlink(SOCKET_PATH);
        }
        if (sock >= 0) close(sock);
        return 1;
    }

    if (pid == 0) {
        // Proceso HIJO
        close(pipefd[1]); 
        
        int write_index = 0;
        char received_char;
        
        while (read(pipefd[0], &received_char, 1) > 0) {
            if (write_index < SHM_SIZE - 1) {
                shared_mem[write_index++] = received_char;
            }
        }
        
        close(pipefd[0]);
        munmap(shared_mem, SHM_SIZE);
        close(shm_fd);
        if (sock >= 0) close(sock);
        exit(0);
        
    } else {
        // Proceso PADRE
        close(pipefd[0]); 
        
        printf("Proceso %s (PID=%d): Iniciando ciclo con n=%d, x='%c'\n", 
               is_creator ? "creador" : "adherente", getpid(), n, x);
        
        for (int i = 0; i < SHM_SIZE; i++) {
            if (i % n == 0) {
                if (write(pipefd[1], &x, 1) == -1) {
                    perror("write to pipe");
                    break;
                }
            }
        }
        
        close(pipefd[1]); // Cerrar pipe para señalar EOF al hijo
        
        int status;
        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
        }
   
        usleep(200000);
        
        // Mostrar datos
        printf("\nContenido de la memoria compartida \n");
        for (int i = 0; i < 100 && i < SHM_SIZE; i++) {
            if (shared_mem[i] != 0) {
                putchar(shared_mem[i]);
            } else {
                putchar('_');
            }
        }
        printf("\n\n");
        //Limpiar todo
        munmap(shared_mem, SHM_SIZE);
        close(shm_fd);
        
        if (is_creator) {
            
            usleep(500000);
            shm_unlink(SHM_NAME);
            unlink(SOCKET_PATH);
            printf("Proceso creador: Recursos limpiados\n");
        }
        
        if (sock >= 0) close(sock);
    }

    return 0;
}