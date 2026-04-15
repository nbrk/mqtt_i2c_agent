#include <platform.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/epoll.h>
#include <sys/timerfd.h>

/*
 * TODO: rework
 */

#define MAX_TIMERS 64

void plat_call_loop(int const *msecv, void (*funcv[])(void *), void **datav, size_t len)
{
        size_t i;
        int epfd, tfd;
        struct itimerspec itspec;
        struct epoll_event epevt;
        int sec, nsec;
        bool running;
        int *tfdv;

        assert(msecv);
        assert(funcv);
        assert(datav);
        assert(len < MAX_TIMERS);

        tfdv = calloc(len, sizeof *tfdv);

        // create epoll
        epfd = epoll_create(len + 1);
        // epfd = epoll_create1(0);
        if (epfd == -1) {
                perror("Error from epoll_create");
                return;
        }

        // create and setup timers, add timers' fds to the epoll
        for (i = 0; i < len; ++i) {
                tfd = timerfd_create(CLOCK_MONOTONIC, 0);
                if (tfd == -1) {
                        perror("Error from timerfd_create");
                        return;
                }
                // printf("create timerfd with fd %d\n", tfd);
                tfdv[i] = tfd;

                memset(&epevt, 0, sizeof epevt);
                epevt.events = EPOLLIN;
                epevt.data.u32 = i; // the index in the provided input arrays
                if (epoll_ctl(epfd, EPOLL_CTL_ADD, tfd, &epevt) != 0) {
                        perror("Error from epoll_ctl");
                        return;
                }

                // start the timer
                sec = msecv[i] / 1000;
                nsec = (msecv[i] % 1000) * 1000000;
                memset(&itspec, 0, sizeof itspec);
                // printf("sec %d, nsec %d\n", sec, nsec);
                itspec.it_interval.tv_sec = sec;
                itspec.it_interval.tv_nsec = nsec;
                itspec.it_value.tv_sec = sec;
                itspec.it_value.tv_nsec = nsec;
                if (timerfd_settime(tfd, 0, &itspec, NULL) == -1) {
                        perror("Error from timerfd_settime");
                        return;
                }
        }

        // loop
        running = true;
        while (running) {
                int i;
                int numevts;
                struct epoll_event epevents[MAX_TIMERS];
                memset(epevents, 0, sizeof epevents);

                numevts = epoll_wait(epfd, epevents, MAX_TIMERS, -1);
                if (numevts == -1) {
                        perror("Error from epoll_wait");
                        break;
                } else if (numevts == 0) {
                        continue;
                }

                for (i = 0; i < numevts; ++i) {
                        if (epevents[i].events & EPOLLIN) {
                                int const vindex = epevents[i].data.u32;
                                [[maybe_unused]] int const fd = tfdv[vindex];
                                [[maybe_unused]] uint64_t nexps = 0;

                                (void) read(fd, &nexps, sizeof nexps);

                                funcv[vindex](datav[vindex]);
                        }
                }
        }

        close(epfd);

        free(tfdv);
}
