Portable Event Library (PEV)
============================
[![License Badge][]][License] [![GitHub Status][]][GitHub] [![Coverity Status][]][Coverity Scan]

This is a small event library in C based around `select()` available
free for use in the [*public domain*](UNLICENSE).


Upgrade Warnings
----------------

Heads-up, breaking changes in these versions!

  * v1.3 changes timer resolution from 1 second to 1 microsecond
  * v1.5 changes timer API to add support for one-shot timers
  * v2.0 timer callbacks now get `id` as first argument, not timeout
  * v2.1 timer timeout and period are `int64_t`, so is the return value
    of `pev_timer_get()`.  Rebuild everything that uses the library and
    print the value with `PRId64`, not `%d`
  * v2.1 `pev_sock_add()` sets the descriptor non-blocking, as the API
    always said it did.  A callback that reads until there is no more
    data must expect `EAGAIN`

See [ChangeLog](ChangeLog.md) for details.


The Code
--------

The event loop consists of two files: `pev.c` and `pev.h`.  You can use
it as a library or just include the components into your own project.

See the header file for the API description.  If you find bugs or have
fixes to share, please report them using [GitHub issues][] or, preferably,
[pull requests][].


Example
-------

```C
#include <inttypes.h>
#include <stdio.h>
#include <signal.h>
#include "pev.h"

#define TIMEOUT 500000      /* 0.5 sec */

static void cb(int id, void *arg)
{
        int64_t timeout = pev_timer_get(id);

        printf("Hej %" PRId64 "\n", timeout);
        pev_timer_set(id, timeout + TIMEOUT);
}

static void br(int signo, void *arg)
{
        pev_exit(10);
}

int main(void)
{
        pev_init();
        pev_sig_add(SIGINT, br, NULL);
        pev_timer_add(TIMEOUT, 0, cb, NULL);

        return pev_run();
}
```

Gives the following output:

```sh
$ gcc -I. -o example example.c pev.c
$ ./example
Hej 500000
Hej 1000000
Hej 1500000
Hej 2000000
Hej 2500000
^C
```


Implementation Notes
--------------------

**Note:** The timer implementation uses `setitimer()` for maximum
	portability.  Depending on the system, this can potentially cause
	problems if your application also use `sleep()`, `usleep()`, or
	`alarm()`, which may all use the same back end implantation in your
	operating system.  Please check the documentation for your OS for
	more information on the subject.


Building and Testing
--------------------

For those that don't just take the sources and integrate into their own
project.  You may have to set `CC`, to install you must set `prefix`.
Example:

    make clean
    make CC=clang
    make install prefix=/usr/local
    ...
    make uninstall prefix=/usr/local

The tests in `test/` cover timers, sockets and signals.  They report
their results in [TAP][] format:

    make check


History and Background
----------------------

The design evolved over time in the [SMCRoute][] project, where I wanted
to keep the tool small and with as few (no) external dependencies as
possible.

It started out as a refactor of the socket polling functionality, and
really came into its own in 2017 when I found Mr Rich Felker's mention
of the classic [timer-to-pipe pattern][1] on Stack Overflow.

In the years passed I've noticed many times the need for a really small
and, most importantly, *portable* event loop.  So here's the code I
wrote for SMCRoute, cleaned up and now fully free in the public domain.

Take care!  
 /Joachim :-)

[1]:               https://stackoverflow.com/questions/2328127/select-able-timers/6800676#6800676
[TAP]:             https://testanything.org/
[SMCRoute]:        https://github.com/troglobit/SMCRoute
[GitHub issues]:   https://github.com/troglobit/pev/issues
[pull requests]:   https://github.com/troglobit/pev/pulls
[License]:         https://unlicense.org/
[License Badge]:   https://img.shields.io/badge/License-Unlicense-blue.svg
[GitHub]:          https://github.com/troglobit/pev/actions/workflows/build.yml/
[GitHub Status]:   https://github.com/troglobit/pev/actions/workflows/build.yml/badge.svg
[Coverity Scan]:   https://scan.coverity.com/projects/30840
[Coverity Status]: https://scan.coverity.com/projects/30840/badge.svg
