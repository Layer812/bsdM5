/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 *
 * Detach standard streams in the dedicated bsdM5 task group before
 * starting SIMH or worker threads. Never change board USB configuration.
 */
#ifndef BSD_LOCAL_CONSOLE_H
#define BSD_LOCAL_CONSOLE_H

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

static inline int bsd_local_console_detach(void)
{
  int fd = open("/dev/null", O_RDWR);
  if (fd < 0)
    {
      return -errno;
    }

  for (int target = STDIN_FILENO; target <= STDERR_FILENO; target++)
    {
      if (fd != target && dup2(fd, target) < 0)
        {
          int err = errno;
          if (fd > STDERR_FILENO)
            {
              close(fd);
            }

          return -err;
        }
    }

  if (fd > STDERR_FILENO)
    {
      close(fd);
    }

  return 0;
}

#endif
