#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s <port> <bufsize>\n", argv[0]);
    exit(1);
  }

  int port = atoi(argv[1]);
  int bufsize = atoi(argv[2]);
  if (port <= 0 || port > 65535 || bufsize <= 0) {
    fprintf(stderr, "Invalid port or bufsize\n");
    exit(1);
  }

  char *buf = malloc((size_t)bufsize);
  if (buf == NULL) {
    perror("malloc");
    exit(1);
  }

  const size_t kSize = sizeof(struct sockaddr_in);
  int lfd, cfd;
  ssize_t nread;
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;

  if ((lfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket");
    free(buf);
    exit(1);
  }

  memset(&servaddr, 0, kSize);
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons((uint16_t)port);

  if (bind(lfd, (struct sockaddr *)&servaddr, kSize) < 0) {
    perror("bind");
    free(buf);
    close(lfd);
    exit(1);
  }

  if (listen(lfd, 5) < 0) {
    perror("listen");
    free(buf);
    close(lfd);
    exit(1);
  }

  while (1) {
    socklen_t clilen = (socklen_t)kSize;

    if ((cfd = accept(lfd, (struct sockaddr *)&cliaddr, &clilen)) < 0) {
      perror("accept");
      free(buf);
      close(lfd);
      exit(1);
    }
    printf("connection established\n");

    while ((nread = read(cfd, buf, (size_t)bufsize)) > 0) {
      write(1, buf, (size_t)nread);
    }

    if (nread == -1) {
      perror("read");
      free(buf);
      close(cfd);
      close(lfd);
      exit(1);
    }
    close(cfd);
  }

  free(buf);
  close(lfd);
  return 0;
}