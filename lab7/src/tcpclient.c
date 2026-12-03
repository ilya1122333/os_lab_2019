#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  if (argc != 4) {
    fprintf(stderr, "Usage: %s <IP> <port> <bufsize>\n", argv[0]);
    exit(1);
  }

  int port = atoi(argv[2]);
  int bufsize = atoi(argv[3]);
  if (port <= 0 || port > 65535 || bufsize <= 0) {
    fprintf(stderr, "Invalid port or bufsize\n");
    exit(1);
  }

  char *buf = malloc((size_t)bufsize);
  if (buf == NULL) {
    perror("malloc");
    exit(1);
  }

  int fd;
  ssize_t nread;
  struct sockaddr_in servaddr;
  const size_t size = sizeof(struct sockaddr_in);

  if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket creating");
    free(buf);
    exit(1);
  }

  memset(&servaddr, 0, size);
  servaddr.sin_family = AF_INET;

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) {
    perror("bad address");
    free(buf);
    close(fd);
    exit(1);
  }

  servaddr.sin_port = htons((uint16_t)port);

  if (connect(fd, (struct sockaddr *)&servaddr, size) < 0) {
    perror("connect");
    free(buf);
    close(fd);
    exit(1);
  }

  write(1, "Input message to send\n", 22);
  while ((nread = read(0, buf, (size_t)bufsize)) > 0) {
    if (write(fd, buf, (size_t)nread) < 0) {
      perror("write");
      free(buf);
      close(fd);
      exit(1);
    }
  }

  free(buf);
  close(fd);
  exit(0);
}