/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Tests of libpari_trap against the libpari it is built with. Exit status 0
 * when every check passes; each failure is printed. */
#include <stdint.h>
#include <stdio.h>
#include <pthread.h>
#include "libpari_trap.h"
#include <pari/pari.h>

static int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
      failures++;                                                         \
    }                                                                     \
  } while (0)

/* Evaluate the GP expression `expr` through the trap. */
static GEN
eval_trapped(const char *expr, intptr_t *status)
{
  return (GEN) libpari_trap((void *) gp_read_str, LIBPARI_TRAP_NARGS_1, status,
                            (intptr_t) expr, 0, 0, 0, 0, 0, 0, 0);
}

static void
test_abi_version(void)
{
  CHECK(libpari_trap_abi_version() == LIBPARI_TRAP_ABI_VERSION);
}

static void
test_successful_call(void)
{
  pari_sp av = avma;
  intptr_t status = 12345;
  GEN r = eval_trapped("2^10 + 1", &status);
  CHECK(status == LIBPARI_TRAP_OK);
  CHECK(r != NULL && typ(r) == t_INT && itos(r) == 1025);
  set_avma(av);
}

static void
test_error_is_caught(void)
{
  pari_sp av = avma;
  intptr_t status = LIBPARI_TRAP_OK;
  GEN r = eval_trapped("1/0", &status);
  CHECK(status == e_INV);
  CHECK(r == NULL);
  /* The library is still usable after the error. */
  r = eval_trapped("6*7", &status);
  CHECK(status == LIBPARI_TRAP_OK && itos(r) == 42);
  set_avma(av);
}

static void
test_arities(void)
{
  pari_sp av = avma;
  intptr_t status;
  /* 0 arguments: a fresh random integer is a t_INT. */
  GEN r = (GEN) libpari_trap((void *) pari_rand, LIBPARI_TRAP_NARGS_0,
                             &status, 0, 0, 0, 0, 0, 0, 0, 0);
  CHECK(status == LIBPARI_TRAP_OK);
  (void) r;
  /* 2 arguments: gadd(3, 4). */
  r = (GEN) libpari_trap((void *) gadd, LIBPARI_TRAP_NARGS_2, &status,
                         (intptr_t) stoi(3), (intptr_t) stoi(4),
                         0, 0, 0, 0, 0, 0);
  CHECK(status == LIBPARI_TRAP_OK && itos(r) == 7);
  /* An error from a 2-argument call: gdiv(1, 0). */
  r = (GEN) libpari_trap((void *) gdiv, LIBPARI_TRAP_NARGS_2, &status,
                         (intptr_t) gen_1, (intptr_t) gen_0,
                         0, 0, 0, 0, 0, 0);
  CHECK(status == e_INV && r == NULL);
  set_avma(av);
}

static void
test_bad_nargs(void)
{
  intptr_t status = LIBPARI_TRAP_OK;
  intptr_t r = libpari_trap((void *) gp_read_str, LIBPARI_TRAP_MAX_ARGS + 1,
                            &status, 0, 0, 0, 0, 0, 0, 0, 0);
  CHECK(status == LIBPARI_TRAP_BAD_NARGS && r == 0);
  r = libpari_trap((void *) gp_read_str, -1, &status, 0, 0, 0, 0, 0, 0, 0, 0);
  CHECK(status == LIBPARI_TRAP_BAD_NARGS && r == 0);
}

/* Threads started with pari_thread_start() count as workers of PARI's
 * parallel engine: a PARI error raised there with no trap armed reaches
 * mt_err_recover(), which crashes (PARI 2.17, 2.19). Through libpari_trap
 * every error must come back as its number instead. */
#define NTHREADS 4
#define ERRORS_PER_THREAD 200

struct worker {
  struct pari_thread pth;
  int caught;
};

static void *
worker_run(void *arg)
{
  struct worker *w = (struct worker *) arg;
  int i;
  (void) pari_thread_start(&w->pth);
  for (i = 0; i < ERRORS_PER_THREAD; i++)
  {
    pari_sp av = avma;
    intptr_t status = LIBPARI_TRAP_OK;
    (void) eval_trapped(i % 2 ? "1/0" : "[1, 2][3]", &status);
    if (status == e_INV || status == e_COMPONENT) w->caught++;
    set_avma(av);
  }
  pari_thread_close();
  return NULL;
}

static void
test_errors_on_pari_threads(void)
{
  struct worker workers[NTHREADS];
  pthread_t threads[NTHREADS];
  int t, caught = 0;
  for (t = 0; t < NTHREADS; t++)
  {
    workers[t].caught = 0;
    pari_thread_alloc(&workers[t].pth, 8000000, NULL);
  }
  for (t = 0; t < NTHREADS; t++)
    pthread_create(&threads[t], NULL, worker_run, &workers[t]);
  for (t = 0; t < NTHREADS; t++)
  {
    pthread_join(threads[t], NULL);
    pari_thread_free(&workers[t].pth);
    caught += workers[t].caught;
  }
  CHECK(caught == NTHREADS * ERRORS_PER_THREAD);
}

int
main(void)
{
  pari_init(8000000, 500000);
  test_abi_version();
  test_successful_call();
  test_error_is_caught();
  test_arities();
  test_bad_nargs();
  test_errors_on_pari_threads();
  pari_close();
  if (failures)
  {
    fprintf(stderr, "%d check(s) failed\n", failures);
    return 1;
  }
  printf("all libpari_trap checks passed\n");
  return 0;
}
