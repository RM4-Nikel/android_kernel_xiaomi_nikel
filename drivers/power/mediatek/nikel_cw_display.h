/* SPDX-License-Identifier: GPL-2.0 */
#ifndef NIKEL_CW_DISPLAY_H
#define NIKEL_CW_DISPLAY_H

/* Presentation only. Never feed this state back into the MTK meter or RTC. */
struct nikel_cw_display {
	unsigned long changed;
	int level;
	bool valid;
	bool powered;
	bool advanced;
};

/* now is monotonic boot time including suspend, in seconds. */
static inline int nikel_cw_step(struct nikel_cw_display *s, unsigned long now,
				int raw, int mtk, bool powered, bool full)
{
	unsigned long elapsed;
	int next = raw;

	/* Leave reserve tracking, empty/absent batteries and errors to MTK. */
	if (raw <= 5 || raw > 100 || mtk <= 5 || mtk > 100) {
		s->valid = false;
		return mtk;
	}

	if (!s->valid || s->powered != powered)
		s->changed = now;
	elapsed = now - s->changed;

	if (full) {
		next = mtk;
		s->advanced = next > raw;
	} else if (!s->valid) {
		s->advanced = false;
	} else if (powered) {
		/* Xiaomi cw_bat_work: scale a stalled top-off by 1% per 420 s. */
		if (raw >= 95 && raw <= s->level) {
			next = s->level + (int)(elapsed / 420);
			s->advanced = next > raw;
		} else {
			s->advanced = false;
		}
	} else if (raw > s->level && raw <= s->level + 3) {
		/* Suppress a small upward rebound while unplugged. */
		next = s->level;
		s->advanced = false;
	} else if (s->advanced && raw >= 90 && raw < s->level) {
		/* Unwind only a previous top-off lead, never below the gauge. */
		next = s->level - (int)(elapsed / 60);
		if (next <= raw) {
			next = raw;
			s->advanced = false;
		}
	} else {
		s->advanced = false;
	}

	/* Keep Pie's 100% indication tied to MTK's full state on external power. */
	if (powered && !full && next >= 100)
		next = 99;
	if (!s->valid || next != s->level)
		s->changed = now;
	s->powered = powered;
	s->level = next;
	s->valid = true;
	return next;
}

#endif
