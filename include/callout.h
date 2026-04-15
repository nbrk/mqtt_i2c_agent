/**
 * @file callout.h
 */
#pragma once

void call_schedule(int msec, void (*func)(void *), void *data);
void call_loop(void);
