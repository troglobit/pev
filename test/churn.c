/* This is free and unencumbered software released into the public domain. */

/*
 * Delete more timers in one callback than the internal pipe has room
 * for.  Each delete used to write a byte to that pipe, with nobody
 * reading until the callback returned, so the program blocked for good.
 */

#include <assert.h>
#include <signal.h>
#include <unistd.h>
#include "../pev.h"

#define NUM 300000		/* default pipe size on Linux is 65536 */

static int deleted;

static void unexpected_cb(int id, void *arg)
{
	assert(0);
}

static void del_cb(void *arg)
{
	deleted++;
}

static void term_cb(int signo, void *arg)
{
	assert(signo == SIGTERM);
	pev_exit(7);
}

static void churn_cb(int id, void *arg)
{
	int i;

	for (i = 0; i < NUM; i++) {
		int tid = pev_timer_add(1000000, 0, unexpected_cb, NULL);

		assert(tid >= 0);
		assert(pev_timer_set_cb_del(tid, del_cb) == 0);
		assert(pev_timer_del(tid) == 0);
	}
	assert(deleted == NUM);

	/* Signals must still get through */
	assert(kill(getpid(), SIGTERM) == 0);
}

int main(void)
{
	assert(pev_init() >= 0);
	assert(pev_sig_add(SIGTERM, term_cb, NULL) >= 0);
	assert(pev_timer_add(1000, 0, churn_cb, NULL) >= 0);
	assert(pev_run() == 7);

	return 0;
}
