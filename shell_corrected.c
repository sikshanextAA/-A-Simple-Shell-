#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>     // For fork(), execvp(), chdir()
#include <sys/wait.h>   // For waitpid()

#define MAX_ARGS 64
#define MAX_CMD_LEN 1024

// Parses the input line into an array of arguments
void parse_input(char *input, char **args) {
    int i = 0;
    // strtok splits the string by delimiters. It modifies the original string.
    char *token = strtok(input, " \t"); // Split by space or tab
    while (token != NULL && i < MAX_ARGS - 1) {
        args[i++] = token;
        token = strtok(NULL, " \t");
    }
    args[i] = NULL; // The argument list must be null-terminated for execvp
}

int main() {
    char input[MAX_CMD_LEN];
    char *args[MAX_ARGS];
    pid_t pid;

    while (1) {
        // 1. Print the prompt
        printf("my-shell> ");
        fflush(stdout); // Make sure the prompt is visible immediately

        // 2. Read user input
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\n");
            break; // Exit on EOF (Ctrl+D)
        }

        // **CORRECTION:** Manually remove the trailing newline character from fgets
        // strcspn finds the first occurrence of any character in the second string.
        input[strcspn(input, "\n")] = 0;

        // 3. Parse the input string into command and arguments
        parse_input(input, args);

        // If no command was entered, restart the loop
        if (args[0] == NULL) {
            continue;
        }

        // 4. Handle built-in commands that must run in the parent process
        if (strcmp(args[0], "exit") == 0) {
            printf("Exiting shell.\n");
            break;
        }
        if (strcmp(args[0], "cd") == 0) {
            if (args[1] == NULL) {
                fprintf(stderr, "cd: missing argument\n");
            } else {
                // The chdir() command must be executed by the shell process itself
                if (chdir(args[1]) != 0) {
                    perror("cd failed");
                }
            }
            continue; // Skip the fork/exec process for built-ins
        }

        // 5. Fork a new process to run the command
        pid = fork();

        if (pid < 0) {
            perror("Fork failed");
            exit(1);
        } else if (pid == 0) {
            // --- This is the CHILD process ---
            // The child process will execute the command
            if (execvp(args[0], args) == -1) {
                // If execvp returns, an error occurred
                perror("Command execution failed");
                exit(1); // Important: exit the child process
            }
        } else {
            // --- This is the PARENT process ---
            // The parent waits for the child process to finish
            int status;
            waitpid(pid, &status, 0);
        }
    }

    return 0;
}