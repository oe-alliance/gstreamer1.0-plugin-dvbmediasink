/* Unit tests of the AAC AudioSpecificConfig parser of dvbaudiosink (the
 * values of the ADTS header). The sink source is included, so its static
 * functions are reachable; nothing opens a device.
 * Build: as test_videosink.c. Exit code 0: all passed. */
#include "../../gstdvbaudiosink.c"

static int failed, passed;

#define CHECK(cond, ...) do { \
	if (cond) { passed++; } \
	else { failed++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } \
} while (0)

/* builds an ASC bit by bit */
typedef struct
{
	guint8 data[16];
	guint bits;
} asc_writer;

static void put(asc_writer *w, guint32 value, guint n)
{
	while (n--)
	{
		if ((value >> n) & 1)
			w->data[w->bits >> 3] |= 0x80 >> (w->bits & 7);
		w->bits++;
	}
}

static void check(const char *name, const guint8 *data, gsize size, gboolean ok, guint32 profile, guint32 rate_idx, guint32 channels)
{
	guint32 p = 99, r = 99, c = 99;
	gboolean res = aac_parse_asc(data, size, &p, &r, &c);
	CHECK(res == ok, "%s: parse %d, want %d", name, res, ok);
	if (res && ok)
		CHECK(p == profile && r == rate_idx && c == channels, "%s: profile %u rate_idx %u channels %u, want %u %u %u",
			name, p, r, c, profile, rate_idx, channels);
}

int main(int argc, char **argv)
{
	asc_writer w;
	gst_init(&argc, &argv);

	/* AAC LC 44.1 kHz stereo */
	{
		const guint8 lc[] = { 0x12, 0x10 };
		check("LC 44.1k 2ch", lc, sizeof(lc), TRUE, 1, 4, 2);
		check("1 byte", lc, 1, FALSE, 0, 0, 0);
		check("empty", lc, 0, FALSE, 0, 0, 0);
	}
	/* HE-AAC v1, explicit: AOT 5, core 24 kHz, stereo, SBR 48 kHz, core AOT 2 -> LC 24 kHz
	 * (before: profile Main) */
	memset(&w, 0, sizeof(w));
	put(&w, 5, 5); put(&w, 6, 4); put(&w, 2, 4); put(&w, 3, 4); put(&w, 2, 5);
	check("HE-AAC v1 explicit", w.data, (w.bits + 7) / 8, TRUE, 1, 6, 2);
	check("HE-AAC cut after the channels", w.data, 2, FALSE, 0, 0, 0);
	/* the fallback for such a cut ASC: the core rate from its first 13 bits, not the caps */
	{
		guint32 p = 99, r = 99, c = 99;
		CHECK(aac_parse_asc_head(w.data, 2, &p, &r, &c) && p == 1 && r == 6 && c == 2,
			"HE-AAC head: profile %u rate_idx %u channels %u, want 1 6 2", p, r, c);
		CHECK(!aac_parse_asc_head(w.data, 1, &p, &r, &c), "HE-AAC head of 1 byte taken");
	}
	/* HE-AAC v2 (AOT 29), mono core */
	memset(&w, 0, sizeof(w));
	put(&w, 29, 5); put(&w, 6, 4); put(&w, 1, 4); put(&w, 3, 4); put(&w, 2, 5);
	check("HE-AAC v2 explicit", w.data, (w.bits + 7) / 8, TRUE, 1, 6, 1);
	/* AOT escape: 31 + 6 bits -> AOT 32, no ADTS profile: LC */
	memset(&w, 0, sizeof(w));
	put(&w, 31, 5); put(&w, 0, 6); put(&w, 3, 4); put(&w, 2, 4);
	check("AOT escape", w.data, (w.bits + 7) / 8, TRUE, 1, 3, 2);
	/* explicit sampling frequency: 48000 -> index 3; 47000 -> nearest, 48000 */
	memset(&w, 0, sizeof(w));
	put(&w, 2, 5); put(&w, 15, 4); put(&w, 48000, 24); put(&w, 2, 4);
	check("rate index 15, 48000", w.data, (w.bits + 7) / 8, TRUE, 1, 3, 2);
	memset(&w, 0, sizeof(w));
	put(&w, 2, 5); put(&w, 15, 4); put(&w, 47000, 24); put(&w, 1, 4);
	check("rate index 15, 47000", w.data, (w.bits + 7) / 8, TRUE, 1, 3, 1);
	/* channel configuration 0 (program config element): 0, the sink takes the caps */
	{
		const guint8 pce[] = { 0x12, 0x00 };
		check("channel configuration 0", pce, sizeof(pce), TRUE, 1, 4, 0);
	}
	/* reserved rate index 13 */
	memset(&w, 0, sizeof(w));
	put(&w, 2, 5); put(&w, 13, 4); put(&w, 2, 4);
	check("rate index 13", w.data, (w.bits + 7) / 8, FALSE, 0, 0, 0);
	/* AAC Main / SSR / LTP keep their profile */
	{
		const guint8 main_[] = { 0x0a, 0x10 }, ltp[] = { 0x22, 0x10 };
		check("AAC Main", main_, sizeof(main_), TRUE, 0, 4, 2);
		check("AAC LTP", ltp, sizeof(ltp), TRUE, 3, 4, 2);
	}
	/* ER AAC LD (AOT 23): LC */
	memset(&w, 0, sizeof(w));
	put(&w, 23, 5); put(&w, 3, 4); put(&w, 2, 4);
	check("ER AAC LD", w.data, (w.bits + 7) / 8, TRUE, 1, 3, 2);

	printf("dvbaudiosink: %d passed, %d failed (version %s)\n", passed, failed, PLUGIN_VERSION);
	return failed ? 1 : 0;
}
