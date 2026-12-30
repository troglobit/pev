/* This is free and unencumbered software released into the public domain. */

/* Signals are delivered as callbacks from the event loop, in order */

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include "../pev.h"

static int cookie = 4711;
static int usr1, deleted;

static void unexpected_cb(int signo, void *arg)
{
	assert(0);
}

static void del_cb(void *arg)
{
	assert(arg == &cookie);
	deleted++;
}

static int is_default(int signo)
{
	struct sigaction sa;

	assert(sigaction(signo, NULL, &sa) == 0);

	return sa.sa_handler == SIG_DFL;
}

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
	int id;

	assert(pev_init() >= 0);

	assert(pev_sig_add(SIGUSR1, usr1_cb, &cookie) >= 0);
	assert(pev_sig_add(SIGUSR2, usr2_cb, NULL) >= 0);

	/* Only one callback per signal */
	errno = 0;
	assert(pev_sig_add(SIGUSR1, usr2_cb, NULL) == -1 && errno == EEXIST);
	errno = 0;
	assert(pev_sig_add(SIGHUP, NULL, NULL) == -1 && errno == EINVAL);

	/* Deleting gives the signal back, and it can be taken again */
	id = pev_sig_add(SIGHUP, unexpected_cb, &cookie);
	assert(id >= 0 && id != SIGHUP);
	assert(!is_default(SIGHUP));
	assert(pev_sig_set_cb_del(id, del_cb) == 0);
	assert(pev_sig_del(id) == 0);
	assert(deleted == 1);
	assert(is_default(SIGHUP));

	errno = 0;
	assert(pev_sig_del(id) == -1 && errno == ENOENT);
	errno = 0;
	assert(pev_sig_set_cb_del(12345, del_cb) == -1 && errno == ENOENT);

	id = pev_sig_add(SIGHUP, unexpected_cb, NULL);
	assert(id >= 0);
	assert(pev_sig_del(id) == 0);

	assert(pev_timer_add(1000, 0, kill_cb, NULL) >= 0);

	/* pev_run() returns what the callback gave pev_exit() */
	assert(pev_run() == 42);

	return 0;
}
