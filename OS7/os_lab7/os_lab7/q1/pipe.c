#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>

int main() {
    int p1[2]; // pipe from parent to child
    int p2[2]; // pipe from child to parent
    pid_t pid;

    char msg[] = "Hello OS lab Students";
    char buffer[100];

   
    pipe(p1);
    pipe(p2);

    pid = fork();

    if (pid > 0) {
        // ---------------- Parent ----------------
        close(p1[0]);  // Parent does not need to read from p1
        close(p2[1]);  // Parent does not need to write to p2

     
        write(p1[1], msg, strlen(msg) + 1);
        close(p1[1]); 

      
        read(p2[0], buffer, sizeof(buffer));
        close(p2[0]);

        printf("Parent received: %s\n", buffer);
    } 
    else {
        // ---------------- Child ----------------
        close(p1[1]);  // Child does not need to write to p1
        close(p2[0]);  // Child does not need to read from p2

       
        read(p1[0], buffer, sizeof(buffer));
        printf("Child received: %s\n", buffer);
        close(p1[0]);

      
        for (int i = 0; buffer[i]; i++) {
            if (islower(buffer[i]))
                buffer[i] = toupper(buffer[i]);
            else if (isupper(buffer[i]))
                buffer[i] = tolower(buffer[i]);
        }

       
        write(p2[1], buffer, strlen(buffer) + 1);
        close(p2[1]);
    }

    return 0;
}

