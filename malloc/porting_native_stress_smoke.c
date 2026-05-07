/* Manual stress smoke for ModuledMalloc native allocator lanes.

   Build outside the glibc test harness, then run through a build directory's
   testrun.sh with GLIBC_PORTING_ENABLE=1 and a native provider selected.
   This is not wired into the upstream malloc test list because several
   upstream malloc tests intentionally assert glibc allocator internals.  */

#include <malloc.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void
die (const char *msg)
{
  perror (msg);
  _exit (1);
}

static void
exercise_allocations (unsigned int seed)
{
  void *slots[64] = { 0 };

  for (int round = 0; round < 2000; ++round)
    {
      int idx = (round + seed) % 64;
      size_t size = (((round * 37u) + seed) % 4096u) + 1u;

      if (slots[idx] == 0)
        {
          slots[idx] = malloc (size);
          if (slots[idx] == 0)
            abort ();
          memset (slots[idx], (int) (size & 0xff), size);
        }
      else if ((round % 3) == 0)
        {
          void *p = realloc (slots[idx], size + 128u);
          if (p == 0)
            abort ();
          slots[idx] = p;
        }
      else
        {
          free (slots[idx]);
          slots[idx] = 0;
        }

      if ((round % 97) == 0)
        {
          void *c = calloc (17, 31);
          if (c == 0)
            abort ();
          free (c);
        }

      if ((round % 131) == 0)
        {
          void *m = memalign (64, 1024);
          if (m == 0 || (((uintptr_t) m) % 64) != 0)
            abort ();
          free (m);
        }
    }

  for (int i = 0; i < 64; ++i)
    free (slots[i]);
}

static void *
thread_main (void *arg)
{
  exercise_allocations ((unsigned int) (uintptr_t) arg);
  return 0;
}

__attribute__ ((constructor)) static void
early_constructor_allocations (void)
{
  exercise_allocations (7);
}

static int
run_threads (void)
{
  pthread_t threads[8];

  for (int i = 0; i < 8; ++i)
    if (pthread_create (&threads[i], 0, thread_main,
                        (void *) (uintptr_t) (i + 11)) != 0)
      return 1;

  for (int i = 0; i < 8; ++i)
    if (pthread_join (threads[i], 0) != 0)
      return 1;

  return 0;
}

int
main (int argc, char **argv)
{
  if (argc > 1 && strcmp (argv[1], "child") == 0)
    {
      exercise_allocations (101);
      return run_threads ();
    }

  exercise_allocations (23);
  if (run_threads () != 0)
    return 1;

  pid_t pid = fork ();
  if (pid < 0)
    die ("fork");
  if (pid == 0)
    {
      exercise_allocations (53);
      _exit (run_threads ());
    }

  int status = 0;
  if (waitpid (pid, &status, 0) != pid)
    die ("waitpid");
  if (!WIFEXITED (status) || WEXITSTATUS (status) != 0)
    return 1;

  return 0;
}
