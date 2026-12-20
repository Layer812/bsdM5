/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * POSIX host regression, not an ESP32 USB driver test.
 */
#include "../src/bsd_local_console.h"
#include <assert.h>
#include <stdio.h>
#include <signal.h>
#include <sys/wait.h>
#include <string.h>

static void verify_detached(void)
{
  char c;
  assert(bsd_local_console_detach() == 0);
  assert(!isatty(0) && !isatty(1) && !isatty(2));
  assert(read(0, &c, 1) == 0);
  char data[4096];
  memset(data, 'x', sizeof(data));
  for (int i = 0; i < 256; i++)
    {
      assert(write(1, data, sizeof(data)) == sizeof(data));
      assert(write(2, data, sizeof(data)) == sizeof(data));
    }
  assert(printf("diagnostic\n") >= 0);
  assert(fflush(stdout) == 0);
  assert(fprintf(stderr, "diagnostic\n") >= 0);
  assert(fflush(stderr) == 0);
}

int main(void)
{
  int p[2], status;
  assert(pipe(p) == 0);
  pid_t child = fork();
  assert(child >= 0);
  if (!child)
    {
      alarm(3);
      assert(dup2(p[1], 1) == 1);
      assert(dup2(p[1], 2) == 2);
      close(p[1]);
      close(p[0]);
      verify_detached();
      _exit(0);
    }
  close(p[1]);
  assert(waitpid(child, &status, 0) == child);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  char c;
  assert(read(p[0], &c, 1) == 0);
  close(p[0]);

  child = fork();
  assert(child >= 0);
  if (!child)
    {
      alarm(3);
      close(0); close(1); close(2);
      verify_detached();
      _exit(0);
    }
  assert(waitpid(child, &status, 0) == child);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  puts("PASS local console: unread serial-like pipe and missing descriptors");
  return 0;
}
