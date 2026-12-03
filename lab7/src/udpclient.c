#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char **argv) {
  if (argc != 4) {
    fprintf(stderr, "Usage: %s <IPaddress of server> <port> <bufsize>\n", argv[0]);
    exit(1);
  }

  int port = atoi(argv[2]);
  int bufsize = atoi(argv[3]);
  if (port <= 0 || port > 65535 || bufsize <= 0) {
    fprintf(stderr, "Invalid port or bufsize\n");
    exit(1);
  }

  char *sendline = malloc((size_t)bufsize);
  char *recvline = malloc((size_t)bufsize + 1);
  if (sendline == NULL || recvline == NULL) {
    perror("malloc");
    free(sendline);
    free(recvline);
    exit(1);
  }

  int sockfd;
  ssize_t n, r;
  struct sockaddr_in servaddr;
  const socklen_t slen = sizeof(struct sockaddr_in);

  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons((uint16_t)port);

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) {
    perror("inet_pton problem");
    free(sendline);
    free(recvline);
    exit(1);
  }

  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    free(sendline);
    free(recvline);
    exit(1);
  }

  write(1, "Enter string\n", 13);

  while ((n = read(0, sendline, (size_t)bufsize)) > 0) {
    if (sendto(sockfd, sendline, (size_t)n, 0, (struct sockaddr *)&servaddr, slen) == -1) {
      perror("sendto problem");
      free(sendline);
      free(recvline);
      close(sockfd);
      exit(1);
    }

    if ((r = recvfrom(sockfd, recvline, (size_t)bufsize, 0, NULL, NULL)) == -1) {
      perror("recvfrom problem");
      free(sendline);
      free(recvline);
      close(sockfd);
      exit(1);
    }
    recvline[r] = '\0';

    printf("REPLY FROM SERVER= %s\n", recvline);
  }

  free(sendline);
  free(recvline);
  close(sockfd);
  return 0;
}