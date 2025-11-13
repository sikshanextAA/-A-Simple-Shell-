#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>     // For fork(), execvp(), chdir()
#include <sys/wait.h>   // For waitpid()

#define MAX_ARGS 64
#define MAX_CMD_LEN 1024

void parse_input(char *input, char **args) {
    int i = 0;
    char *token = strtok(input, " \t\n\r");
    while (token != NULL && i < MAX_ARGS - 1) {
        args[i++] = token;
        token = strtok(NULL, " \t\n\r");
    }
    args[i] = NULL; // Null-terminate the argument list
}

int main() {
    char input[MAX_CMD_LEN];
    char *args[MAX_ARGS];
    pid_t pid;

    while (1) {
        // 1. Print the prompt
        printf("simple_shell> ");
        fflush(stdout); // Ensure the prompt is displayed

        // 2. Read user input
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break; // Exit on EOF (Ctrl+D)
        }

        // 3. Parse the input into arguments
        parse_input(input, args);

        // If no command was entered, just show the prompt again
        if (args[0] == NULL) {
            continue;
        }

        // 4. Handle built-in commands
        if (strcmp(args[0], "exit") == 0) {
            printf("Goodbye!\n");
            break;
        }
        if (strcmp(args[0], "cd") == 0) {
            if (args[1] == NULL) {
                fprintf(stderr, "cd: expected argument to \"cd\"\n");
            } else {
                // The chdir() system call must be run by the parent process
                if (chdir(args[1]) != 0) {
                    perror("chdir error");
                }
            }
            continue; // Skip the fork-exec part
        }

        // 5. Fork a child process to execute the command
        pid = fork();

        if (pid < 0) {
            perror("Fork failed");
            exit(1);
        } else if (pid == 0) {
            // --- This is the CHILD process ---
            // Execute the command
            if (execvp(args[0], args) == -1) {
                perror("execvp failed");
                exit(1); // Exit child process if exec fails
            }
        } else {
            // --- This is the PARENT process ---
            // Wait for the child process to complete
            int status;
            waitpid(pid, &status, 0);
        }
    }

    return 0;
}