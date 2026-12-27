#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"


static void
usage(void)
{
  printf("usage: pingpong [rounds]\n");
  exit(1);
}

int
main(int argc, char *argv[])
{
  int rounds = 1;
  if (argc > 2)
    usage();
  if (argc == 2) {
    rounds = 0;
    for (char *p = argv[1]; *p; p++) {
      if (*p < '0' || *p > '9')
        usage();
      int digit = *p - '0';
      if (rounds > (2147483647 - digit) / 10)
        usage();
      rounds = rounds * 10 + digit;
    }
    if (rounds == 0)
      usage();
  }

  int p2c[2], c2p[2];
  if (pipe(p2c) < 0 || pipe(c2p) < 0) {
    fprintf(2, "pingpong: pipe failed\n");
    exit(1);
  }
  int pid = fork();
  if (pid < 0) {
    fprintf(2, "pingpong: fork failed\n");
    exit(1);
  }

  char byte = 'x';
  if (pid == 0) {
    close(p2c[1]);
    close(c2p[0]);
    for (int i = 0; i < rounds; i++) {
      if (read(p2c[0], &byte, 1) != 1)
        exit(1);
      if (i == 0)
        printf("%d: received ping\n", getpid());
      if (write(c2p[1], &byte, 1) != 1)
        exit(1);
    }
    close(p2c[0]);
    close(c2p[1]);
    exit(0);
  }

  close(p2c[0]);
  close(c2p[1]);
  uint start = uptime();
  int failed = 0;
  for (int i = 0; i < rounds; i++) {
    if (write(p2c[1], &byte, 1) != 1 || read(c2p[0], &byte, 1) != 1) {
      failed = 1;
      break;
    }
    if (i == 0)
      printf("%d: received pong\n", getpid());
  }
  uint elapsed = uptime() - start;
  close(p2c[1]);
  close(c2p[0]);
  int status;
  if (wait(&status) != pid || status != 0 || failed)
    exit(1);
  printf("All %d rounds completed in %d ticks\n", rounds, (int)elapsed);
  exit(0);
}
