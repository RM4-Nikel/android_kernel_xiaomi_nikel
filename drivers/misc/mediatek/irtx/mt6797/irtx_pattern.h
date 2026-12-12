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

/* PWM memory mode reads each u32 LSB first, one bit per microsecond.
 * The caller zeroes the buffer, including the final partial word. */
static void irtx_pattern_encode(const u32 *pattern, size_t slices, u32 *wave)
{
	size_t i;
	u32 bit = 0, j;

	for (i = 0; i < slices; i++) {
		if (!(i & 1))
			for (j = 0; j < pattern[i]; j++)
				wave[(bit + j) / 32] |= 1U << ((bit + j) % 32);
		bit += pattern[i];
	}
}
