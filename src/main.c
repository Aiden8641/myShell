#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void allocation_error() {
  fprintf(stderr, "shell: allocation error\n");
  exit(EXIT_FAILURE);
}

// TODO: simplify this function with getline() and handle any errors
char *read_line() {
  int buf_size = 1024;
  int position = 0;

  char *buffer = malloc(sizeof(char) * buf_size);
  int c;

  if (!buffer) {
    allocation_error();
  }

  while (true) {
    c = getchar();

    if (c == EOF || c == '\n') {
      buffer[position] = '\n';
      return buffer;
    } else {
      buffer[position] = c;
    }
    ++position;

    // if we have exceeded the buffer realloc
    if (position >= buf_size) {
      buf_size += buf_size;
      buffer = realloc(buffer, sizeof(char) * buf_size);

      if (!buffer) {
        allocation_error();
      }
    }
  }
};

char **read_args(char *line) {
  int buf_size = 64;
  char *tok_delim = " \t\r\n\a";
  int position = 0;

  char **tokens = malloc(sizeof(char *) * buf_size);
  char *token;

  if (!tokens) {
    allocation_error();
  }

  token = strtok(line, tok_delim);

  while (token) {
    tokens[position] = token;
    ++position;

    if (position >= buf_size) {
      buf_size += buf_size;
      tokens = realloc(tokens, sizeof(char *) * buf_size);

      if (!tokens) {
        allocation_error();
      }
    }

    token = strtok(NULL, tok_delim);
  }

  tokens[position] = NULL;
  return tokens;
};

int shell_launch(char **args) {
  pid_t pid, wpid;
  int status;

  pid = fork();

  if (pid == 0) {
    // child process
    if (execvp(args[0], args) == -1) {
      perror("shell");
    }
    exit(EXIT_FAILURE);
  } else if (pid < 0) {
    perror("shell");
  } else {
    do {
      wpid = waitpid(pid, &status, WUNTRACED);
    } while (!WIFEXITED(status) && !WIFSIGNALED(status));
  }

  return 1;
};

int shell_cd(char **args);
int shell_help(char **args);
int shell_exit(char **args);

// builtins functions
char *builtins_str[] = {
    "cd",
    "help",
    "exit",
};

int num_builtins() { return sizeof(builtins_str) / sizeof(char *); }

int (*builtins_func[])(char **) = {&shell_cd, &shell_help, &shell_exit};

int shell_cd(char **args) {
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"cd\"\n");
  } else {
    if (chdir(args[1]) != 0) {
      perror("shell");
    }
  }
  return 1;
}

int shell_help(char **args) {
  printf("The following are built in:\n");

  for (int i = 0; i < num_builtins(); ++i) {
    printf(" %s\n", builtins_str[i]);
  }

  return 1;
}
int shell_exit(char **args) { return 0; }

int shell_execute(char **args) {
  int i;

  if (args[0] == NULL) {
    return 1;
  }

  for (int i = 0; i < num_builtins(); ++i) {
    if (strcmp(args[0], builtins_str[i]) == 0) {
      return (*builtins_func[i])(args);
    }
  }

  return shell_launch(args);
}

void shell_loop() {
  // read
  char *line;
  char **args;
  int status;

  do {
    printf("> ");
    line = read_line();
    args = read_args(line);
    status = shell_execute(args);

    free(line);
    free(args);
  } while (status);
}

int main(int argc, char *argv[]) {
  // loop
  shell_loop();

  // perform shutdown/cleanup process

  return 0;
}
