#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "bibl.h"

struct Server {
  char ip[255];
  int port;
};

struct ClientThreadArgs {
  struct Server server_info;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
  bool success;
};

static pthread_mutex_t dns_mutex = PTHREAD_MUTEX_INITIALIZER;

bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  errno = 0;
  unsigned long long i = strtoull(str, &end, 10);
  if (errno == ERANGE) {
    fprintf(stderr, "Out of uint64_t range: %s\n", str);
    return false;
  }

  if (errno != 0 || end == str || *end != '\0')
    return false;

  *val = i;
  return true;
}

void *ProcessServer(void *arg) {
  struct ClientThreadArgs *targs = (struct ClientThreadArgs *)arg;
  targs->success = false;
  targs->result = 1;

  struct sockaddr_in server;
  memset(&server, 0, sizeof(server));
  server.sin_family = AF_INET;
  server.sin_port = htons((uint16_t)targs->server_info.port);

  pthread_mutex_lock(&dns_mutex);
  struct hostent *hostname = gethostbyname(targs->server_info.ip);
  if (hostname != NULL) {
    memcpy(&server.sin_addr.s_addr, hostname->h_addr, hostname->h_length);
  }
  pthread_mutex_unlock(&dns_mutex);

  if (hostname == NULL) {
    fprintf(stderr, "gethostbyname failed with %s\n", targs->server_info.ip);
    return NULL;
  }

  int sck = socket(AF_INET, SOCK_STREAM, 0);
  if (sck < 0) {
    fprintf(stderr, "Socket creation failed!\n");
    return NULL;
  }

  if (connect(sck, (struct sockaddr *)&server, sizeof(server)) < 0) {
    fprintf(stderr, "Connection failed to %s:%d\n", targs->server_info.ip,
            targs->server_info.port);
    close(sck);
    return NULL;
  }

  char task[sizeof(uint64_t) * 3];
  memcpy(task, &targs->begin, sizeof(uint64_t));
  memcpy(task + sizeof(uint64_t), &targs->end, sizeof(uint64_t));
  memcpy(task + 2 * sizeof(uint64_t), &targs->mod, sizeof(uint64_t));

  if (send(sck, task, sizeof(task), 0) < 0) {
    fprintf(stderr, "Send failed to %s:%d\n", targs->server_info.ip,
            targs->server_info.port);
    close(sck);
    return NULL;
  }

  char response[sizeof(uint64_t)];
  int read_bytes = recv(sck, response, sizeof(response), MSG_WAITALL);
  if (read_bytes != (int)sizeof(response)) {
    fprintf(stderr, "Receive failed from %s:%d\n", targs->server_info.ip,
            targs->server_info.port);
    close(sck);
    return NULL;
  }

  memcpy(&targs->result, response, sizeof(uint64_t));
  targs->success = true;

  close(sck);
  return NULL;
}

int main(int argc, char **argv) {
  uint64_t k = 0;
  uint64_t mod = 0;
  bool k_set = false;
  bool mod_set = false;
  /* 255 — стандартный максимальный размер имени файла (NAME_MAX) в POSIX/Linux,
   * а также максимальная длина доменного имени в DNS. */
  char servers[255] = {'\0'};

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        if (!ConvertStringToUI64(optarg, &k)) {
          fprintf(stderr, "Invalid k: %s\n", optarg);
          return 1;
        }
        k_set = true;
        break;
      case 1:
        if (!ConvertStringToUI64(optarg, &mod) || mod == 0) {
          fprintf(stderr, "Invalid mod: %s\n", optarg);
          return 1;
        }
        mod_set = true;
        break;
      case 2:
        if (strlen(optarg) >= sizeof(servers)) {
          fprintf(stderr, "Servers file path is too long\n");
          return 1;
        }
        strncpy(servers, optarg, sizeof(servers) - 1);
        servers[sizeof(servers) - 1] = '\0';
        break;
      default:
        printf("Index %d is out of options\n", option_index);
      }
    } break;

    case '?':
      printf("Arguments error\n");
      break;
    default:
      fprintf(stderr, "getopt returned character code 0%o?\n", c);
    }
  }

  if (!k_set || !mod_set || !strlen(servers)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n",
            argv[0]);
    return 1;
  }

  FILE *fp = fopen(servers, "r");
  if (fp == NULL) {
    perror("Failed to open servers file");
    return 1;
  }

  unsigned int servers_num = 0;
  unsigned int servers_cap = 4;
  struct Server *to = malloc(sizeof(struct Server) * servers_cap);
  if (to == NULL) {
    fprintf(stderr, "Memory allocation failed\n");
    fclose(fp);
    return 1;
  }

  char line[512];
  while (fgets(line, sizeof(line), fp) != NULL) {
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
      line[--len] = '\0';
    }
    if (len == 0)
      continue;

    char *colon = strchr(line, ':');
    if (colon == NULL) {
      fprintf(stderr, "Invalid server format (expected ip:port): %s\n", line);
      free(to);
      fclose(fp);
      return 1;
    }

    *colon = '\0';
    char *ip_str = line;
    char *port_str = colon + 1;

    if (strlen(ip_str) == 0 || strlen(ip_str) >= sizeof(to[0].ip)) {
      fprintf(stderr, "Invalid IP/hostname: %s\n", ip_str);
      free(to);
      fclose(fp);
      return 1;
    }

    int port = atoi(port_str);
    if (port <= 0 || port > 65535) {
      fprintf(stderr, "Invalid port: %s\n", port_str);
      free(to);
      fclose(fp);
      return 1;
    }

    if (servers_num == servers_cap) {
      servers_cap *= 2;
      struct Server *tmp = realloc(to, sizeof(struct Server) * servers_cap);
      if (tmp == NULL) {
        fprintf(stderr, "Memory reallocation failed\n");
        free(to);
        fclose(fp);
        return 1;
      }
      to = tmp;
    }

    strncpy(to[servers_num].ip, ip_str, sizeof(to[servers_num].ip) - 1);
    to[servers_num].ip[sizeof(to[servers_num].ip) - 1] = '\0';
    to[servers_num].port = port;
    servers_num++;
  }
  fclose(fp);

  if (servers_num == 0) {
    fprintf(stderr, "No servers found in %s\n", servers);
    free(to);
    return 1;
  }

  if (k == 0) {
    printf("answer: %" PRIu64 "\n", (uint64_t)(1 % mod));
    free(to);
    return 0;
  }

  unsigned int active_servers =
      (k < servers_num) ? (unsigned int)k : servers_num;

  pthread_t *threads = malloc(sizeof(pthread_t) * active_servers);
  struct ClientThreadArgs *targs =
      malloc(sizeof(struct ClientThreadArgs) * active_servers);
  if (threads == NULL || targs == NULL) {
    fprintf(stderr, "Memory allocation failed\n");
    free(threads);
    free(targs);
    free(to);
    return 1;
  }

  uint64_t chunk = k / active_servers;
  uint64_t rem = k % active_servers;
  uint64_t cur = 1;

  for (unsigned int i = 0; i < active_servers; i++) {
    uint64_t size = chunk + (i < rem ? 1 : 0);
    targs[i].server_info = to[i];
    targs[i].begin = cur;
    targs[i].end = cur + size - 1;
    targs[i].mod = mod;
    targs[i].result = 1;
    targs[i].success = false;
    cur += size;

    if (pthread_create(&threads[i], NULL, ProcessServer, &targs[i]) != 0) {
      fprintf(stderr, "pthread_create failed\n");
      free(threads);
      free(targs);
      free(to);
      return 1;
    }
  }

  uint64_t total_answer = 1 % mod;
  bool all_ok = true;
  for (unsigned int i = 0; i < active_servers; i++) {
    pthread_join(threads[i], NULL);
    if (!targs[i].success) {
      all_ok = false;
    } else {
      total_answer = MultModulo(total_answer, targs[i].result, mod);
    }
  }

  free(threads);
  free(targs);
  free(to);

  if (!all_ok) {
    fprintf(stderr, "One or more servers failed\n");
    return 1;
  }

  printf("answer: %" PRIu64 "\n", total_answer);
  return 0;
}