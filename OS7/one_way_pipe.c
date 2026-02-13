#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>

int main() {
    int fd[2]; // fd[0] = read, fd[1] = write
    char buffer[100];
    pid_t p;

    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }

    p = fork();

    if (p < 0) {
        perror("fork");
        return 1;
    }

    if (p > 0) { // --- Parent Process (Writer) ---
        printf("Parent (PID %d) sending message...\n", getpid());
        close(fd[0]); // Close unused read end
        
        char *msg = "hello child!\n";
        write(fd[1], msg, strlen(msg));
        
        close(fd[1]); // Close write end (sends EOF)
        wait(NULL); // Wait for child to finish

    } else { // --- Child Process (Reader) ---
        printf("Child (PID %d) waiting for message...\n", getpid());
        close(fd[1]); // Close unused write end

        int n = read(fd[0], buffer, 100);
        buffer[n] = '\0'; // Null-terminate the string

        printf("Child (PID %d) received: %s", getpid(), buffer);
        close(fd[0]); // Close read end
    }
    
    return 0;
}

