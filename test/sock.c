/* This is free and unencumbered software released into the public domain. */

/* Socket callbacks, descriptor flags, deleting and error handling */

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include "../pev.h"

#define MSEC 1000

static int sv[2], sock_id;
static int called, deleted;
static int cookie = 4711;

static void unexpected_cb(int sd, void *arg)
{
	assert(0);
}

/* pev promises both flags on every descriptor it is given */
static void check_flags(int sd)
{
	assert(fcntl(sd, F_GETFD) & FD_CLOEXEC);
	assert(fcntl(sd, F_GETFL) & O_NONBLOCK);
}

static void del_cb(void *arg)
{
	assert(arg == &cookie);
	deleted++;
}

static void sock_cb(int sd, void *arg)
{
	char buf[8];

	assert(sd == sv[0]);
	assert(arg == &cookie);
	assert(read(sd, buf, sizeof(buf)) == 5);
	assert(!memcmp(buf, "hello", 5));

	/* Drained, a blocking descriptor would hang here */
	errno = 0;
	assert(read(sd, buf, sizeof(buf)) == -1);
	assert(errno == EAGAIN || errno == EWOULDBLOCK);

	assert(++called == 1);
	assert(pev_sock_del(sock_id) == 0);
	assert(deleted == 1);
}

/* The callback is gone, so this must not reach sock_cb() again */
static void again_cb(int id, void *arg)
{
	assert(write(sv[1], "again", 5) == 5);
}

static void finish_cb(int id, void *arg)
{
	assert(called == 1);
	pev_exit(0);
}

int main(void)
{
	int sd;

	assert(pev_init() >= 0);

	errno = 0;
	assert(pev_sock_add(-1, unexpected_cb, NULL) == -1 && errno == EINVAL);
	errno = 0;
	assert(pev_sock_open(AF_INET, SOCK_DGRAM, 0, NULL, NULL) == -1 && errno == EINVAL);
	errno = 0;
	assert(pev_sock_del(12345) == -1 && errno == ENOENT);

	sd = pev_sock_open(AF_INET, SOCK_DGRAM, 0, unexpected_cb, NULL);
	assert(sd >= 0);
	check_flags(sd);
	assert(pev_sock_close(sd) == 0);

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	sock_id = pev_sock_add(sv[0], sock_cb, &cookie);
	assert(sock_id >= 0);
	check_flags(sv[0]);
	assert(pev_sock_set_cb_del(sock_id, del_cb) == 0);

	assert(write(sv[1], "hello", 5) == 5);
	assert(pev_timer_add(20 * MSEC, 0, again_cb, NULL) >= 0);
	assert(pev_timer_add(100 * MSEC, 0, finish_cb, NULL) >= 0);
	assert(pev_run() == 0);

	return 0;
}
