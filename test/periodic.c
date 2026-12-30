/* This is free and unencumbered software released into the public domain. */

/* One-shot and periodic timers, rearming, deleting and error handling */

#include <assert.h>
#include <errno.h>
#include "../pev.h"

#define MSEC 1000

static int periodic, oneshot, rearmed, deleted;
static int cookie = 4711;

static void unexpected_cb(int id, void *arg)
{
	assert(0);
}

static void periodic_cb(int id, void *arg)
{
	assert(arg == &cookie);
	assert(pev_timer_get(id) == 10 * MSEC);
	periodic++;
}

static void oneshot_cb(int id, void *arg)
{
	assert(pev_timer_get(id) == 5 * MSEC);
	oneshot++;
}

/* A one-shot timer goes inert unless its callback rearms it */
static void rearm_cb(int id, void *arg)
{
	if (++rearmed < 3)
		assert(pev_timer_set(id, 5 * MSEC) == 0);
}

static void del_cb(void *arg)
{
	assert(arg == &cookie);
	deleted++;
}

static void finish_cb(int id, void *arg)
{
	assert(periodic >= 5);
	assert(oneshot == 1);
	assert(rearmed == 3);
	assert(deleted == 1);
	pev_exit(0);
}

int main(void)
{
	int id;

	assert(pev_init() >= 0);

	errno = 0;
	assert(pev_timer_add(0, 0, unexpected_cb, NULL) == -1 && errno == EINVAL);
	errno = 0;
	assert(pev_timer_add(MSEC, 0, NULL, NULL) == -1 && errno == EINVAL);
	errno = 0;
	assert(pev_timer_set(12345, MSEC) == -1 && errno == ENOENT);
	errno = 0;
	assert(pev_timer_del(12345) == -1 && errno == ENOENT);

	assert(pev_timer_add(0, 10 * MSEC, periodic_cb, &cookie) >= 0);
	assert(pev_timer_add(5 * MSEC, 0, oneshot_cb, NULL) >= 0);
	assert(pev_timer_add(5 * MSEC, 0, rearm_cb, NULL) >= 0);

	/* A deleted timer never fires, and its destructor runs at once */
	id = pev_timer_add(20 * MSEC, 0, unexpected_cb, &cookie);
	assert(id >= 0);
	assert(pev_timer_set_cb_del(id, del_cb) == 0);
	assert(pev_timer_del(id) == 0);
	assert(deleted == 1);
	errno = 0;
	assert(pev_timer_del(id) == -1 && errno == ENOENT);
	assert(deleted == 1);

	assert(pev_timer_add(200 * MSEC, 0, finish_cb, NULL) >= 0);
	assert(pev_run() == 0);

	return 0;
}
