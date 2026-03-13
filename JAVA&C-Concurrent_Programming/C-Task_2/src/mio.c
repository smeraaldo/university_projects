#include "mio.h"

#include <stdint.h>
#include <stdlib.h>
#include <sys/epoll.h>
#include <unistd.h>
#include <errno.h>

#include "err.h"
#include "debug.h"
#include "executor.h"
#include "waker.h"

// Maximum number of events to handle per epoll_wait call.
#define MAX_EVENTS 64

struct Mio {
    int epoll_fd;
    Executor* executor;
    size_t registered_count;
};

Mio* mio_create(Executor* executor) {
    Mio* mio = malloc(sizeof(Mio));
    if (!mio) fatal("Malloc failed.");

    mio->executor = executor;

    mio->epoll_fd = epoll_create1(0);
    if (mio->epoll_fd == -1) {
        free(mio);
        syserr("Epoll_create1 failed.");
    }

    mio->registered_count = 0;

    return mio;
}

void mio_destroy(Mio* mio) {
    if (mio) {
        close(mio->epoll_fd);
        free(mio);
    }
}

int mio_register(Mio* mio, int fd, uint32_t events, Waker waker) {
    debug("Registering (in Mio = %p) fd = %d with ", mio, fd);

    struct epoll_event ev = {
        .events = events,
        .data.ptr = waker.future // Przechowujemy future, aby wybudzić zadanie.
    };

    int res = epoll_ctl(mio->epoll_fd, EPOLL_CTL_ADD, fd, &ev);
    if (res == 0) {
        mio->registered_count++;
    } else if (res == -1 && errno == EEXIST) {
        int res2 = epoll_ctl(mio->epoll_fd, EPOLL_CTL_MOD, fd, &ev);
        return res2;
    }

    return res;
}

int mio_unregister(Mio* mio, int fd) {
    debug("Unregistering (from Mio = %p) fd = %d\n", mio, fd);

    int res = epoll_ctl(mio->epoll_fd, EPOLL_CTL_DEL, fd, NULL);
    if (res == 0) {
        mio->registered_count--;
    }
    return res;
}

void mio_poll(Mio* mio) {
    debug("Mio (%p) polling\n", mio);

    debug("Registered count: %zu \n", mio->registered_count);
    if (mio->registered_count > 0) {
        struct epoll_event events[MAX_EVENTS];
        int n = epoll_wait(mio->epoll_fd, events, MAX_EVENTS, -1);
        if (n == -1) fatal("Epoll_wait failed.");

        for (int i = 0; i < n; ++i) {
            Future* fut = (Future*)events[i].data.ptr;

            if (fut) {
                Waker waker = { .executor = mio->executor, .future = fut };
                waker_wake(&waker);
            }
        }
    }
}
