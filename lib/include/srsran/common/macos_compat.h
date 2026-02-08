/**
 * macOS compatibility layer for srsRAN
 *
 * This header provides Linux API compatibility for macOS using native APIs:
 * - timerfd -> kqueue EVFILT_TIMER
 * - signalfd -> kqueue EVFILT_SIGNAL
 * - epoll -> kqueue
 */

#ifndef SRSRAN_MACOS_COMPAT_H
#define SRSRAN_MACOS_COMPAT_H

#ifdef __APPLE__

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/event.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * timerfd compatibility using kqueue
 */

#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#endif

#ifndef TFD_NONBLOCK
#define TFD_NONBLOCK O_NONBLOCK
#endif

#ifndef TFD_CLOEXEC
#define TFD_CLOEXEC O_CLOEXEC
#endif

struct itimerspec {
    struct timespec it_interval;  /* Timer interval */
    struct timespec it_value;     /* Initial expiration */
};

/**
 * Create a timer file descriptor using kqueue
 * Returns a kqueue fd that can be used for timer events
 */
static inline int timerfd_create(int clockid, int flags)
{
    (void)clockid;
    (void)flags;
    int kq = kqueue();
    if (kq < 0) {
        return -1;
    }

    /* Set non-blocking if requested */
    if (flags & TFD_NONBLOCK) {
        int fl = fcntl(kq, F_GETFL);
        if (fl >= 0) {
            fcntl(kq, F_SETFL, fl | O_NONBLOCK);
        }
    }

    return kq;
}

/**
 * Set the timer using kqueue EVFILT_TIMER
 */
static inline int timerfd_settime(int fd, int flags,
                                   const struct itimerspec *new_value,
                                   struct itimerspec *old_value)
{
    (void)flags;
    (void)old_value;

    if (!new_value) {
        errno = EINVAL;
        return -1;
    }

    /* Convert timespec to milliseconds for kqueue */
    int64_t interval_ms = (new_value->it_interval.tv_sec * 1000) +
                          (new_value->it_interval.tv_nsec / 1000000);
    int64_t value_ms = (new_value->it_value.tv_sec * 1000) +
                       (new_value->it_value.tv_nsec / 1000000);

    /* Use the initial value if set, otherwise interval */
    int64_t timer_ms = (value_ms > 0) ? value_ms : interval_ms;

    if (timer_ms <= 0) {
        /* Disarm the timer */
        struct kevent ev;
        EV_SET(&ev, 1, EVFILT_TIMER, EV_DELETE, 0, 0, NULL);
        kevent(fd, &ev, 1, NULL, 0, NULL);
        return 0;
    }

    struct kevent ev;
    uint16_t ev_flags = EV_ADD | EV_ENABLE;

    /* If interval is set, make it repeating */
    if (interval_ms > 0) {
        /* Timer will repeat */
    } else {
        ev_flags |= EV_ONESHOT;
    }

    EV_SET(&ev, 1, EVFILT_TIMER, ev_flags, NOTE_USECONDS, timer_ms * 1000, NULL);

    if (kevent(fd, &ev, 1, NULL, 0, NULL) < 0) {
        return -1;
    }

    return 0;
}

/**
 * Read from timerfd - returns number of expirations
 * For kqueue compatibility, we wait for events and return count
 */
static inline ssize_t timerfd_read(int fd, uint64_t *expirations)
{
    struct kevent ev;
    struct timespec ts = {0, 0};

    int n = kevent(fd, NULL, 0, &ev, 1, &ts);
    if (n < 0) {
        return -1;
    }

    if (n == 0) {
        errno = EAGAIN;
        return -1;
    }

    if (expirations) {
        *expirations = (ev.data > 0) ? ev.data : 1;
    }

    return sizeof(uint64_t);
}

/*
 * signalfd compatibility using kqueue
 */

struct signalfd_siginfo {
    uint32_t ssi_signo;    /* Signal number */
    int32_t  ssi_errno;    /* Error number */
    int32_t  ssi_code;     /* Signal code */
    uint32_t ssi_pid;      /* PID of sender */
    uint32_t ssi_uid;      /* UID of sender */
    int32_t  ssi_fd;       /* File descriptor */
    uint32_t ssi_tid;      /* Kernel timer ID */
    uint32_t ssi_band;     /* Band event */
    uint32_t ssi_overrun;  /* POSIX timer overrun count */
    uint32_t ssi_trapno;   /* Trap number */
    int32_t  ssi_status;   /* Exit status or signal */
    int32_t  ssi_int;      /* Integer sent by sigqueue */
    uint64_t ssi_ptr;      /* Pointer sent by sigqueue */
    uint64_t ssi_utime;    /* User CPU time consumed */
    uint64_t ssi_stime;    /* System CPU time consumed */
    uint64_t ssi_addr;     /* Address that generated signal */
    uint8_t  __pad[48];    /* Padding */
};

/**
 * Create a signal file descriptor using kqueue
 */
static inline int signalfd(int fd, const sigset_t *mask, int flags)
{
    (void)flags;

    int kq;
    if (fd == -1) {
        kq = kqueue();
        if (kq < 0) {
            return -1;
        }
    } else {
        kq = fd;
    }

    /* Add signal filters for common signals */
    struct kevent evs[8];
    int n = 0;

    if (sigismember(mask, SIGINT)) {
        EV_SET(&evs[n++], SIGINT, EVFILT_SIGNAL, EV_ADD | EV_ENABLE, 0, 0, NULL);
    }
    if (sigismember(mask, SIGTERM)) {
        EV_SET(&evs[n++], SIGTERM, EVFILT_SIGNAL, EV_ADD | EV_ENABLE, 0, 0, NULL);
    }
    if (sigismember(mask, SIGHUP)) {
        EV_SET(&evs[n++], SIGHUP, EVFILT_SIGNAL, EV_ADD | EV_ENABLE, 0, 0, NULL);
    }
    if (sigismember(mask, SIGQUIT)) {
        EV_SET(&evs[n++], SIGQUIT, EVFILT_SIGNAL, EV_ADD | EV_ENABLE, 0, 0, NULL);
    }
    if (sigismember(mask, SIGALRM)) {
        EV_SET(&evs[n++], SIGALRM, EVFILT_SIGNAL, EV_ADD | EV_ENABLE, 0, 0, NULL);
    }
    if (sigismember(mask, SIGIO)) {
        EV_SET(&evs[n++], SIGIO, EVFILT_SIGNAL, EV_ADD | EV_ENABLE, 0, 0, NULL);
    }

    if (n > 0 && kevent(kq, evs, n, NULL, 0, NULL) < 0) {
        if (fd == -1) {
            close(kq);
        }
        return -1;
    }

    return kq;
}

/*
 * epoll compatibility using kqueue
 */

#define EPOLL_CTL_ADD 1
#define EPOLL_CTL_DEL 2
#define EPOLL_CTL_MOD 3

#define EPOLLIN     0x001
#define EPOLLOUT    0x004
#define EPOLLERR    0x008
#define EPOLLHUP    0x010
#define EPOLLONESHOT 0x40000000

typedef union epoll_data {
    void    *ptr;
    int      fd;
    uint32_t u32;
    uint64_t u64;
} epoll_data_t;

struct epoll_event {
    uint32_t     events;
    epoll_data_t data;
};

/**
 * Create an epoll instance using kqueue
 */
static inline int epoll_create(int size)
{
    (void)size;
    return kqueue();
}

static inline int epoll_create1(int flags)
{
    (void)flags;
    return kqueue();
}

/**
 * Control epoll instance - add/modify/delete file descriptors
 */
static inline int epoll_ctl(int epfd, int op, int fd, struct epoll_event *event)
{
    struct kevent ev[2];
    int n = 0;

    switch (op) {
        case EPOLL_CTL_ADD:
        case EPOLL_CTL_MOD: {
            if (event->events & EPOLLIN) {
                uint16_t flags = EV_ADD | EV_ENABLE;
                if (event->events & EPOLLONESHOT) {
                    flags |= EV_ONESHOT;
                }
                EV_SET(&ev[n++], fd, EVFILT_READ, flags, 0, 0, event->data.ptr);
            }
            if (event->events & EPOLLOUT) {
                uint16_t flags = EV_ADD | EV_ENABLE;
                if (event->events & EPOLLONESHOT) {
                    flags |= EV_ONESHOT;
                }
                EV_SET(&ev[n++], fd, EVFILT_WRITE, flags, 0, 0, event->data.ptr);
            }
            break;
        }
        case EPOLL_CTL_DEL: {
            EV_SET(&ev[n++], fd, EVFILT_READ, EV_DELETE, 0, 0, NULL);
            EV_SET(&ev[n++], fd, EVFILT_WRITE, EV_DELETE, 0, 0, NULL);
            break;
        }
        default:
            errno = EINVAL;
            return -1;
    }

    /* For delete, ignore errors (filter may not exist) */
    if (op == EPOLL_CTL_DEL) {
        kevent(epfd, ev, n, NULL, 0, NULL);
        return 0;
    }

    return kevent(epfd, ev, n, NULL, 0, NULL);
}

/**
 * Wait for events on epoll instance
 */
static inline int epoll_wait(int epfd, struct epoll_event *events,
                              int maxevents, int timeout)
{
    struct kevent *kevents = (struct kevent *)malloc(maxevents * sizeof(struct kevent));
    if (!kevents) {
        return -1;
    }

    struct timespec ts;
    struct timespec *pts = NULL;

    if (timeout >= 0) {
        ts.tv_sec = timeout / 1000;
        ts.tv_nsec = (timeout % 1000) * 1000000;
        pts = &ts;
    }

    int n = kevent(epfd, NULL, 0, kevents, maxevents, pts);

    if (n < 0) {
        free(kevents);
        return -1;
    }

    /* Convert kqueue events to epoll events */
    for (int i = 0; i < n; i++) {
        events[i].data.fd = (int)kevents[i].ident;
        events[i].data.ptr = kevents[i].udata;
        events[i].events = 0;

        if (kevents[i].filter == EVFILT_READ) {
            events[i].events |= EPOLLIN;
        }
        if (kevents[i].filter == EVFILT_WRITE) {
            events[i].events |= EPOLLOUT;
        }
        if (kevents[i].flags & EV_EOF) {
            events[i].events |= EPOLLHUP;
        }
        if (kevents[i].flags & EV_ERROR) {
            events[i].events |= EPOLLERR;
        }
    }

    free(kevents);
    return n;
}

#ifdef __cplusplus
}
#endif

#endif /* __APPLE__ */

#endif /* SRSRAN_MACOS_COMPAT_H */
