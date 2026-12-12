/* Nikel /dev/irtx ABI: alternating mark/space durations in microseconds. */
#define NIKEL_IR_MAX_US 2000000U
#define NIKEL_IR_MAX_SLICES 65536U

static int irtx_pattern_duration(const u32 *pattern, size_t slices, u32 *total)
{
	size_t i;
	u32 sum = 0;

	if (!slices || slices > NIKEL_IR_MAX_SLICES)
		return -EINVAL;
	for (i = 0; i < slices; i++) {
		if (!pattern[i] || pattern[i] > NIKEL_IR_MAX_US - sum)
			return -EINVAL;
		sum += pattern[i];
	}
	*total = sum;
	return 0;
}

/* PWM_A goes directly to the IR transistor: one mark carrier cycle is
 * LSB-first 01, a space cycle is 00. Each bit lasts half a carrier period.
 * Use the actual 26 MHz tick period to avoid cumulative frequency drift. */
static u32 irtx_pattern_cycles(u32 duration, u32 period_ticks)
{
	return ((u64)duration * 26 + period_ticks / 2) / period_ticks;
}

static u32 irtx_pattern_bits(const u32 *pattern, size_t slices, u32 period_ticks)
{
	size_t i;
	u32 bits = 0;
	for (i = 0; i < slices; i++)
		bits += irtx_pattern_cycles(pattern[i], period_ticks) * 2;
	return bits;
}

static void irtx_pattern_encode(const u32 *pattern, size_t slices,
			       u32 period_ticks, u32 *wave)
{
	size_t i;
	u32 bit = 0, j, cycles;
	for (i = 0; i < slices; i++) {
		cycles = irtx_pattern_cycles(pattern[i], period_ticks);
		if (!(i & 1))
			for (j = 0; j < cycles; j++)
				wave[(bit + 2*j) / 32] |= 1U << ((bit + 2*j) % 32);
		bit += cycles * 2;
	}
}
