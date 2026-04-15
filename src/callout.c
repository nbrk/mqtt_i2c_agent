#include <callout.h>
#include <platform.h>

#include <assert.h>

#define MAX_CALLOUTS 32

static int s_msecv[MAX_CALLOUTS];
static void (*s_funcv[MAX_CALLOUTS])(void *);
static void *s_datav[MAX_CALLOUTS];

static int s_num_callouts = 0;

void call_schedule(int msec, void (*func)(void *), void *data)
{
        assert(s_num_callouts < MAX_CALLOUTS);
        assert(msec > 1); // XXX

        s_msecv[s_num_callouts] = msec;
        s_funcv[s_num_callouts] = func;
        s_datav[s_num_callouts] = data;

        s_num_callouts += 1;
}

void call_loop(void)
{
        return plat_call_loop(s_msecv, s_funcv, s_datav, s_num_callouts);
}
