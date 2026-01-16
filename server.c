#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define BUFFER_SIZE 4096

char *trim(char *s);

static int server_fd = -1;

typedef struct {
  int port;
  char root[256];
  char index[256];
} server_config_t;

const char *get_mime_type(const char *path) {
  const char *ext = strrchr(path, '.');
  if (!ext)
    return "application/octet-stream";

  if (strcmp(ext, ".html") == 0)
    return "text/html";
  if (strcmp(ext, ".css") == 0)
    return "text/css";
  if (strcmp(ext, ".js") == 0)
    return "application/javascript";
  if (strcmp(ext, ".png") == 0)
    return "image/png";
  if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0)
    return "image/jpeg";
  if (strcmp(ext, ".gif") == 0)
    return "image/gif";

  return "application/octet-stream";
}

void handle_sigint(int sig) {
  (void)sig;
  if (server_fd != -1) {
    close(server_fd);
  }
  printf("\nServer stopped.\n");
  exit(0);
}

void send_404(int client_fd) {
  const char *msg = "HTTP/1.1 404 Not Found\r\n"
                    "Content-Length: 0\r\n"
                    "\r\n";

  int msg_len = strlen(msg);
  write(client_fd, msg, msg_len);
  close(client_fd);
}

void load_config(const char *path, server_config_t *config) {
  FILE *file = fopen(path, "r");
  if (!file) {
    perror("fopen");
    exit(EXIT_FAILURE);
  }

  char line[1024];

  while (fgets(line, sizeof(line), file)) {
    char *t = trim(line);

    if (*t == '\0' || *t == '#')
      continue;

    char *key = strtok(t, " \t");
    char *value = strtok(NULL, " \t");

    if (!key || !value)
      continue;

    if (strcmp(key, "port") == 0) {
      config->port = atoi(value);
    } else if (strcmp(key, "root") == 0) {
      strncpy(config->root, value, sizeof(config->root) - 1);
    } else if (strcmp(key, "index") == 0) {
      strncpy(config->index, value, sizeof(config->index) - 1);
    }
  }

  fclose(file);
}

void serve_file_dynamic(int client_fd, server_config_t *config,
                        const char *request) {
  char method[16], path[256];

  sscanf(request, "%15s %255s", method, path);

  if (strcmp(method, "GET") != 0) {
    send_404(client_fd);
    return;
  }

  if (strcmp(path, "/") == 0) {
    strncpy(path, config->index, sizeof(path) - 1);
    path[sizeof(path) - 1] = '\0';
  }

  char fullpath[512];
  snprintf(fullpath, sizeof(fullpath), "%s/%s", config->root, path);

  int fd = open(fullpath, O_RDONLY);
  if (fd < 0) {
    send_404(client_fd);
    return;
  }

  struct stat st;
  fstat(fd, &st);

  const char *mime = get_mime_type(fullpath);

  char header[512];
  int header_len = snprintf(header, sizeof(header),
                            "HTTP/1.1 200 OK\r\n"
                            "Content-Length: %zu\r\n"
                            "Content-Type: %s\r\n"
                            "\r\n",
                            st.st_size, mime);
  write(client_fd, header, header_len);

  char buffer[BUFFER_SIZE];
  ssize_t n = 0;
  while ((n = read(fd, buffer, sizeof(buffer))) > 0) {
    ssize_t total = 0;
    while (total < n) {
      ssize_t written = write(client_fd, buffer + total, n - total);
      if (written <= 0)
        break;
      total += written;
    }
  }

  close(fd);
  close(client_fd);
}

int main(int argc, char **argv) {
  int opt = 1;
  struct sockaddr_in addr;
  server_config_t config = {
      .port = 8080, .root = "./www", .index = "index.html"};

  signal(SIGINT, handle_sigint);

  if (argc > 1) {
    load_config(argv[1], &config);
  }

  server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) {
    perror("socket");
    return 1;
  }

  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(config.port);

  if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    perror("bind");
    return 1;
  }

  if (listen(server_fd, 10) < 0) {
    perror("listen");
    return 1;
  }

  while (1) {
    int client_fd = accept(server_fd, NULL, NULL);
    if (client_fd < 0) {
      perror("accept");
      continue;
    }

    char buffer[BUFFER_SIZE];
    ssize_t bytes = read(client_fd, buffer, sizeof(buffer) - 1);
    if (bytes <= 0) {
      close(client_fd);
      continue;
    }

    buffer[bytes] = '\0';
    printf("Request:\n%s\n", buffer);

    serve_file_dynamic(client_fd, &config, buffer);
  }

  return 0;
}

char *trim(char *s) {
  while (*s == ' ' || *s == '\t')
    s++;
  char *end = s + strlen(s) - 1;
  while (end > s && (*end == ' ' || *end == '\n' || *end == '\t'))
    *end-- = '\0';
  return s;
}
