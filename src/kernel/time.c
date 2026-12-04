/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/time.h>
#include <kernel/time/clocksource.h>
#include <kernel/drivers/timer.h>
#include <kernel/drivers/rtc/rtc.h>
#include <kernel/event/event.h>
#include <kernel/cm/cm.h>
#include <kernel/sync/sync.h>
#include <kernel/thread.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

static struct bintime	boottime;

static struct timehands	th0;
struct timehands	*timehands = &th0;

volatile u64		time_second;
volatile u64		time_uptime;

static int		time_initialized;
static s64		time_zone_offset;

static spin_t		time_spin = SPIN_INITIALIZER("time", LO_TIMEKEEPING);
static u32		time_generation;

#define	BINTIME_NS_SCALE	((~0ULL / NSEC_PER_SEC) + 1)
#define	BINTIME_US_SCALE	((~0ULL / USEC_PER_SEC) + 1)

int
time_uptime_is_tick(void)
{
	struct timecounter	*tc;

	tc = __atomic_load_n(&timehands->th_counter, __ATOMIC_ACQUIRE);
	return (tc != NULL && (tc->tc_flags & TC_FLAGS_TICK) != 0);
}

static void
bintime_add_delta(struct bintime *bt, u64 delta, u64 scale)
{
	unsigned __int128	prod;
	u64			frac_inc;
	u64			sec_inc;

	prod = (unsigned __int128)delta * scale;
	sec_inc = (u64)(prod >> 64);
	frac_inc = (u64)prod;

	bt->sec += sec_inc;
	bt->frac += frac_inc;
	if (bt->frac < frac_inc) {
		bt->sec++;
	}
}

static void
bintime_from_state(struct bintime *bt, const struct timehands *th)
{
	struct timecounter	*tc;
	u64			now;
	u64			delta;

	tc = th->th_counter;
	if (tc == NULL) {
		bt->sec = 0;
		bt->frac = 0;
		return;
	}

	now = tc->tc_get_timecount(tc);
	delta = (now - th->th_offset_count) & th->th_counter_mask;

	*bt = th->th_offset;
	bintime_add_delta(bt, delta, th->th_scale);
}

static void
bintime_from_counter(struct bintime *bt)
{
	struct timehands	state;
	struct timehands	*th;
	u32		generation;

	th = timehands;
	for (;;) {
		generation = __atomic_load_n(&time_generation,
		    __ATOMIC_ACQUIRE);
		if ((generation & 1U) != 0) {
			__asm__ volatile("pause" ::: "memory");
			continue;
		}
		state.th_offset.sec = __atomic_load_n(&th->th_offset.sec,
		    __ATOMIC_RELAXED);
		state.th_offset.frac = __atomic_load_n(&th->th_offset.frac,
		    __ATOMIC_RELAXED);
		state.th_offset_count = __atomic_load_n(&th->th_offset_count,
		    __ATOMIC_RELAXED);
		state.th_scale = __atomic_load_n(&th->th_scale,
		    __ATOMIC_RELAXED);
		state.th_counter_mask = __atomic_load_n(&th->th_counter_mask,
		    __ATOMIC_RELAXED);
		state.th_counter = __atomic_load_n(&th->th_counter,
		    __ATOMIC_RELAXED);
		bintime_from_state(bt, &state);
		__atomic_thread_fence(__ATOMIC_ACQUIRE);
		if (generation == __atomic_load_n(&time_generation,
		    __ATOMIC_RELAXED)) {
			return;
		}
	}
}

static void
timehands_publish(struct timehands *th, const struct timehands *state)
{
	__atomic_store_n(&th->th_offset.sec, state->th_offset.sec,
	    __ATOMIC_RELAXED);
	__atomic_store_n(&th->th_offset.frac, state->th_offset.frac,
	    __ATOMIC_RELAXED);
	__atomic_store_n(&th->th_offset_count, state->th_offset_count,
	    __ATOMIC_RELAXED);
	__atomic_store_n(&th->th_scale, state->th_scale, __ATOMIC_RELAXED);
	__atomic_store_n(&th->th_counter_mask, state->th_counter_mask,
	    __ATOMIC_RELAXED);
	__atomic_store_n(&th->th_counter, state->th_counter, __ATOMIC_RELAXED);
	(void)__atomic_fetch_add(&time_generation, 1, __ATOMIC_RELEASE);
}

void
bintime_add(struct bintime *bt, const struct bintime *bt2)
{
	u64	frac;

	frac = bt->frac;
	bt->frac += bt2->frac;
	bt->sec += bt2->sec;
	if (bt->frac < frac) {
		bt->sec++;
	}
}

void
bintime_sub(struct bintime *bt, const struct bintime *bt2)
{
	u64	frac;

	frac = bt->frac;
	bt->frac -= bt2->frac;
	bt->sec -= bt2->sec;
	if (bt->frac > frac) {
		bt->sec--;
	}
}

void
bintime_add_ns(struct bintime *bt, u64 ns)
{
	unsigned __int128	prod;
	u64			frac_inc;
	u64			sec_inc;

	prod = (unsigned __int128)ns * BINTIME_NS_SCALE;
	sec_inc = (u64)(prod >> 64);
	frac_inc = (u64)prod;

	bt->sec += sec_inc;
	bt->frac += frac_inc;
	if (bt->frac < frac_inc) {
		bt->sec++;
	}
}

void
bintime_sub_ns(struct bintime *bt, u64 ns)
{
	unsigned __int128	prod;
	u64			frac_dec;
	u64			sec_dec;
	u64			frac;

	prod = (unsigned __int128)ns * BINTIME_NS_SCALE;
	sec_dec = (u64)(prod >> 64);
	frac_dec = (u64)prod;

	bt->sec -= sec_dec;
	frac = bt->frac;
	bt->frac -= frac_dec;
	if (bt->frac > frac) {
		bt->sec--;
	}
}

static void
bintime_to_timespec(const struct bintime *bt, struct timespec *ts)
{
	ts->tv_sec = bt->sec;
	ts->tv_nsec = (long)((unsigned __int128)bt->frac * NSEC_PER_SEC >>
	    64);
}

static void
bintime_to_timeval(const struct bintime *bt, struct timeval *tv)
{
	tv->tv_sec = bt->sec;
	tv->tv_usec = (long)((unsigned __int128)bt->frac * USEC_PER_SEC >>
	    64);
}

void
binuptime(struct bintime *bt)
{
	bintime_from_counter(bt);
}

void
nanouptime(struct timespec *ts)
{
	struct bintime	bt;

	binuptime(&bt);
	bintime_to_timespec(&bt, ts);
}

void
microuptime(struct timeval *tv)
{
	struct bintime	bt;

	binuptime(&bt);
	bintime_to_timeval(&bt, tv);
}

void
bintime(struct bintime *bt)
{
	binuptime(bt);
	bintime_add(bt, &boottime);
}

void
nanotime(struct timespec *ts)
{
	struct bintime	bt;

	bintime(&bt);
	bintime_to_timespec(&bt, ts);
}

void
microtime(struct timeval *tv)
{
	struct bintime	bt;

	bintime(&bt);
	bintime_to_timeval(&bt, tv);
}

void
getbinuptime(struct bintime *bt)
{
	binuptime(bt);
}

void
getnanouptime(struct timespec *ts)
{
	nanouptime(ts);
}

void
getmicrouptime(struct timeval *tv)
{
	microuptime(tv);
}

void
getbintime(struct bintime *bt)
{
	bintime(bt);
}

void
getnanotime(struct timespec *ts)
{
	nanotime(ts);
}

void
getmicrotime(struct timeval *tv)
{
	microtime(tv);
}

static void
time_check_sleepers(void)
{
	(void)thread_wake_deadlines(timer_get_ticks());
}

void
time_tick(void)
{
	struct timehands	state;
	struct timehands	*th;
	struct timecounter	*tc;
	u64			now;
	u64			delta;

	if (__atomic_load_n(&time_initialized, __ATOMIC_ACQUIRE) == 0) {
		return;
	}

	spin_lock(&time_spin);
	th = timehands;
	tc = th->th_counter;
	if (tc == NULL) {
		spin_unlock(&time_spin);
		return;
	}

	(void)__atomic_fetch_add(&time_generation, 1, __ATOMIC_ACQ_REL);
	state = *th;
	now = tc->tc_get_timecount(tc);
	delta = (now - state.th_offset_count) & state.th_counter_mask;

	bintime_add_delta(&state.th_offset, delta, state.th_scale);
	state.th_offset_count = now;

	time_uptime = state.th_offset.sec;
	time_second = boottime.sec + time_uptime;
	timehands_publish(th, &state);
	spin_unlock(&time_spin);

	time_check_sleepers();
}

static void
time_windup(void)
{
	struct timehands		state;
	struct timecounter	*tc;
	struct timehands	*th;
	u64			scale;
	int			changed;

	tc = tc_get_current();
	if (tc == NULL) {
		return;
	}

	changed = 0;
	scale = 0;
	spin_lock(&time_spin);
	th = timehands;
	if (th->th_counter != tc) {
		(void)__atomic_fetch_add(&time_generation, 1,
		    __ATOMIC_ACQ_REL);
		state = *th;
		if (state.th_counter != NULL) {
			bintime_from_state(&state.th_offset, th);
		}
		state.th_counter = tc;
		state.th_offset_count = tc->tc_get_timecount(tc);
		state.th_counter_mask = tc->tc_counter_mask;
		state.th_scale = (~0ULL / tc->tc_frequency) + 1;
		scale = state.th_scale;
		timehands_publish(th, &state);
		changed = 1;
	}
	spin_unlock(&time_spin);
	if (changed) {
		printk("[TIME] windup with %s: scale=0x%lx\n",
		    tc->tc_name, scale);
	}
}

s64
time_get_offset(void)
{
	return (time_zone_offset);
}

void
time_set_offset(s64 offset)
{
	time_zone_offset = offset;
}

int
calendar_is_leap_year(u32 year)
{
	return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}

u32
calendar_days_in_month(u32 year, u32 month)
{
	static const u32	days[] = { 31, 28, 31, 30, 31, 30,
	    31, 31, 30, 31, 30, 31 };

	if (month < 1 || month > 12) {
		return (0);
	}
	if (month == 2 && calendar_is_leap_year(year)) {
		return (29);
	}
	return (days[month - 1]);
}

u64
calendar_to_epoch(const struct calendar_time *ct)
{
	u64	days;
	u32	y;

	if (ct == NULL || ct->year < CALENDAR_EPOCH_YEAR || ct->month < 1 ||
	    ct->month > 12 || ct->mday < 1) {
		return (0);
	}
	days = 0;
	for (y = CALENDAR_EPOCH_YEAR; y < ct->year; y++) {
		days += calendar_is_leap_year(y) ? 366 : 365;
	}
	for (y = 1; y < ct->month; y++) {
		days += calendar_days_in_month(ct->year, y);
	}
	days += ct->mday - 1;
	return (days * 86400ULL + ct->hour * 3600ULL + ct->min * 60ULL +
	    ct->sec);
}

void
calendar_from_epoch(u64 seconds, struct calendar_time *ct)
{
	u64	days;
	u32	secs;
	u32	len;

	if (ct == NULL) {
		return;
	}
	days = seconds / 86400ULL;
	secs = (u32)(seconds % 86400ULL);
	ct->hour = (u8)(secs / 3600);
	ct->min = (u8)((secs % 3600) / 60);
	ct->sec = (u8)(secs % 60);
	ct->year = CALENDAR_EPOCH_YEAR;
	for (;;) {
		len = calendar_is_leap_year(ct->year) ? 366 : 365;
		if (days < len) {
			break;
		}
		days -= len;
		ct->year++;
	}
	ct->month = 1;
	for (;;) {
		len = calendar_days_in_month(ct->year, ct->month);
		if (len == 0 || days < len) {
			break;
		}
		days -= len;
		ct->month++;
	}
	ct->mday = (u8)(days + 1);
	ct->pad[0] = 0;
	ct->pad[1] = 0;
}

void
time_init(void)
{
	struct timecounter	*tc;
	int			zone_hours;

	if (time_initialized) {
		return;
	}

	if (rtc_read_time(&boottime) != 0) {
		boottime.sec = 0;
		boottime.frac = 0;
	}

	zone_hours = (int)cm_get_i32_default(0, "SYSTEM", "Time",
	    "TimezoneOffset", 0);
	time_zone_offset = (s64)zone_hours * 3600;
	printk("[TIME] timezone offset: %d hours\n",
	    zone_hours);

	th0.th_offset.sec = 0;
	th0.th_offset.frac = 0;
	th0.th_offset_count = 0;
	th0.th_scale = 0;
	th0.th_counter_mask = 0;
	th0.th_counter = NULL;
	timehands = &th0;
	time_second = 0;
	time_uptime = 0;
	__atomic_store_n(&time_initialized, 1, __ATOMIC_RELEASE);

	tc = tc_get_current();
	if (tc != NULL) {
		time_windup();
		printk("[TIME] initialized with %s\n",
		    tc->tc_name);
	} else {
		printk("[TIME] initialized, waiting for "
		    "clocksource\n");
	}
}

void	time_windup_current(void);

void
time_windup_current(void)
{
	if (__atomic_load_n(&time_initialized, __ATOMIC_ACQUIRE) != 0) {
		time_windup();
	}
}
