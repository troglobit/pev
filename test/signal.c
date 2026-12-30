/* This is free and unencumbered software released into the public domain. */

/* Signals are delivered as callbacks from the event loop, in order */

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include "../pev.h"

static int cookie = 4711;
static int usr1;

static void usr1_cb(int signo, void *arg)
{
	assert(signo == SIGUSR1);
	assert(arg == &cookie);
	usr1++;

	assert(kill(getpid(), SIGUSR2) == 0);
}

static void usr2_cb(int signo, void *arg)
{
	assert(signo == SIGUSR2);
	assert(arg == NULL);
	assert(usr1 == 1);

	pev_exit(42);
}

static void kill_cb(int id, void *arg)
{
	assert(kill(getpid(), SIGUSR1) == 0);
}

int main(void)
{
	assert(pev_init() >= 0);

	assert(pev_sig_add(SIGUSR1, usr1_cb, &cookie) >= 0);
	assert(pev_sig_add(SIGUSR2, usr2_cb, NULL) >= 0);

	/* Only one callback per signal */
	errno = 0;
	assert(pev_sig_add(SIGUSR1, usr2_cb, NULL) == -1 && errno == EEXIST);
	errno = 0;
	assert(pev_sig_add(SIGHUP, NULL, NULL) == -1 && errno == EINVAL);

	assert(pev_timer_add(1000, 0, kill_cb, NULL) >= 0);

	/* pev_run() returns what the callback gave pev_exit() */
	assert(pev_run() == 42);

	return 0;
}
