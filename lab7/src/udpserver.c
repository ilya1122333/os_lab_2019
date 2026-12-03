#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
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

  char *mesg = malloc((size_t)bufsize + 1);
  if (mesg == NULL) {
    perror("malloc");
    exit(1);
  }

  int sockfd;
  ssize_t n;
  char ipadr[16];
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;
  const socklen_t slen = sizeof(struct sockaddr_in);

  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    free(mesg);
    exit(1);
  }

  memset(&servaddr, 0, slen);
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons((uint16_t)port);

  if (bind(sockfd, (struct sockaddr *)&servaddr, slen) < 0) {
    perror("bind problem");
    free(mesg);
    close(sockfd);
    exit(1);
  }
  printf("SERVER starts...\n");

  while (1) {
    socklen_t len = slen;

    if ((n = recvfrom(sockfd, mesg, (size_t)bufsize, 0, (struct sockaddr *)&cliaddr, &len)) < 0) {
      perror("recvfrom");
      free(mesg);
      close(sockfd);
      exit(1);
    }
    mesg[n] = '\0';

    printf("REQUEST %s      FROM %s : %d\n", mesg,
           inet_ntop(AF_INET, (void *)&cliaddr.sin_addr.s_addr, ipadr, sizeof(ipadr)),
           ntohs(cliaddr.sin_port));

    if (sendto(sockfd, mesg, (size_t)n, 0, (struct sockaddr *)&cliaddr, len) < 0) {
      perror("sendto");
      free(mesg);
      close(sockfd);
      exit(1);
    }
  }

  free(mesg);
  close(sockfd);
  return 0;
}