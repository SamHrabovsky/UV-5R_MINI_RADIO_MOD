/* N40 editor media. The desktop page edits only the bytes following this signature.
 * Each slot has a little-endian byte count and a fixed capacity. Zero selects
 * the original asset. PCM is unsigned mono at 16 kHz, photos are big-endian RGB565,
 * roger tones are little-endian frequencies (one every 20 ms, zero for silence). */
#include "app_config.h"
#include "audio_config.h"
#include "asm/dac.h"

enum media_id { M_PHOTO, M_BOOT, M_KEY1, M_KEY2, M_KEY3, M_KEY4,
                M_TEXT_NEW, M_TEXT_DELIVERED, M_ROGER, M_COIN, M_MORSE, M_CHIRP, M_COUNT };
static const u32 media_capacity[M_COUNT] = {
    32768, 64000, 6400, 6400, 6400, 6400, 16000, 16000, 100, 100, 100, 100
};
static const struct {
    char signature[16];
    u8 slots[4 * M_COUNT + 32768 + 64000 + 4 * 6400 + 2 * 16000 + 4 * 100];
} media_bank = {"UV5MINI_MEDIA_01", {0}};

static const u8 *media_slot(unsigned id, unsigned *size)
{
    const u8 *p = media_bank.slots;
    unsigned i;
    /* The editor changes this read-only flash object after linking. */
    __asm__ volatile("" : "+r"(p));
    for (i = 0; i < id; ++i) p += 4 + media_capacity[i];
    *size = p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
    return *size && *size <= media_capacity[id] ? p + 4 : 0;
}

/* app_init creates the SDK's default DAC channel before mini_app_main.
 * The Mini uses its right DAC pin and PB8/PB9 speaker amplifier for local audio. */
static bool media_play(unsigned id)
{
    extern struct audio_dac_channel default_dac;
    s16 pcm[160];
    unsigned size, pos = 0, stalled = 0;
    const u8 *samples = media_slot(id, &size);
    int old_rate;
    if (!samples || !radio.ready || !radio.frequency_hz || radio.transmitting) return false;
    old_rate = app_audio_output_samplerate_get();
    rf_speaker(false);
    rf_write(0x47, 0x6042);
    app_audio_state_switch(APP_AUDIO_STATE_WTONE, SYS_MAX_VOL);
    app_audio_set_volume(APP_AUDIO_STATE_WTONE, get_tone_vol(), 0);
    app_audio_output_samplerate_set(16000);
    app_audio_output_start();
    rf_speaker(true);
    while (pos < size && stalled < 15 && !update_pending) {
        unsigned i, count = size - pos;
        int written;
        if (count > 160) count = 160;
        for (i = 0; i < count; ++i) pcm[i] = ((int)samples[pos + i] - 128) * 256;
        written = audio_dac_write(&default_dac, pcm, count * sizeof(*pcm));
        if (written < 0 || written > (int)(count * sizeof(*pcm)) || (written & 1)) break;
        if (!written) { ++stalled; os_time_dly(1); }
        else { pos += written / sizeof(*pcm); stalled = 0; }
    }
    if (pos == size) {
        int drain_ms = audio_output_buf_time();
        if (drain_ms > 0) rf_settle(drain_ms < 100 ? drain_ms : 100);
    }
    rf_speaker(false);
    app_audio_output_stop();
    if (old_rate > 0) app_audio_output_samplerate_set(old_rate);
    app_audio_state_exit(APP_AUDIO_STATE_WTONE);
    radio.audible = false;
    mini_rf_poll(&radio);
    return true;
}

static unsigned media_roger(unsigned id, u16 *hz, u16 *ms)
{
    unsigned size, pos, count = 0;
    const u8 *p = media_slot(id, &size);
    if (!p || (size & 1)) return 0;
    for (pos = 0; pos < size; pos += 2) {
        u16 f = p[pos] | ((u16)p[pos + 1] << 8);
        if (f > 3500) return 0;
        if (count && hz[count - 1] == f) ms[count - 1] += 20;
        else { hz[count] = f; ms[count++] = 20; }
    }
    return count;
}
