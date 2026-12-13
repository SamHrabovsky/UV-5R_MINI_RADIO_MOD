/* N44 group notes. Each 2 KiB cable image has the next-channel key at byte 0
 * and 17 records at byte 16 (ALL, then the 16 bands). Each record holds the
 * 16-byte group name and five 20-byte display lines. Unused bytes are 0xff.
 * The key lives in MS2. Only the note data is stored in the two NOR banks. */
#define ZONE_BYTES 2048u
#define ZONE_CHUNK 512u
#define ZONE_LINES 5
#define ZONE_COLS 20
#define ZONE_RECORD (16 + ZONE_LINES * ZONE_COLS)
static const u8 zone_magic[8] = {'U','V','M','Z','O','N','E','1'};
static u32 zone_bank, zone_generation;
static char info_lines[ZONE_LINES][ZONE_COLS + 1];
static bool info_present, info_read_ok;

/* The header is at offset 0, the payload at 256. Commit byte 14 is written
 * last. An interrupted write leaves the previous bank readable. */
static void zone_storage_load(void)
{
    u8 header[16];
    u32 bank;
    for (bank = ZONE_BANK_A; bank <= ZONE_BANK_B; bank += 4096) {
        if (!nor_read(bank, header, sizeof(header)) || memcmp(header, zone_magic, 8) || header[14] != 0) continue;
        u32 generation = get32(header + 8);
        if (zone_bank && (int)(generation - zone_generation) <= 0) continue;
        if (nor_read(bank + 256, chan_sector, ZONE_BYTES) &&
            crc16_ccitt(chan_sector, ZONE_BYTES) == (header[12] | (header[13] << 8))) {
            zone_bank = bank;
            zone_generation = generation;
        }
    }
}
static bool zone_read(unsigned off, u8 *out, unsigned n)
{
    if (off > ZONE_BYTES || n > ZONE_BYTES - off) return false;
    if (!zone_bank) memset(out, 0xff, n);
    else if (!nor_read(zone_bank + 256 + off, out, n)) return false;
    if (!off && n) out[0] = down_is_next;
    return true;
}
static bool zone_claimable(u32 bank)
{
    u8 page[256];
    unsigned off;
    for (off = 0; off < 4096; off += sizeof(page)) {
        if (!nor_read(bank + off, page, sizeof(page))) return false;
        if (!off && !memcmp(page, zone_magic, sizeof(zone_magic))) return true;
        if (!all_ff(page, sizeof(page))) return false;
    }
    return true;
}
static bool zone_matches(u32 bank)
{
    u8 page[256];
    unsigned off;
    if (!bank) return all_ff(chan_sector, ZONE_BYTES);
    for (off = 0; off < ZONE_BYTES; off += sizeof(page))
        if (!nor_read(bank + 256 + off, page, sizeof(page)) || memcmp(page, chan_sector + off, sizeof(page))) return false;
    return true;
}
static bool zone_save_notes(void)
{
    u8 header[16], verify[16];
    u16 crc;
    unsigned off;
    u32 bank;
    if (zone_matches(zone_bank)) return true;
    bank = zone_bank == ZONE_BANK_A ? ZONE_BANK_B : ZONE_BANK_A;
    if (!zone_claimable(bank)) {
        if (zone_bank || !zone_claimable(ZONE_BANK_B)) return false;
        bank = ZONE_BANK_B;
    }
    memset(header, 0xff, sizeof(header));
    memcpy(header, zone_magic, sizeof(zone_magic));
    put32(header + 8, zone_generation + 1);
    crc = crc16_ccitt(chan_sector, ZONE_BYTES);
    header[12] = crc; header[13] = crc >> 8;
    if (!nor_erase_app(bank) || !nor_program(bank, header, sizeof(header))) return false;
    for (off = 0; off < ZONE_BYTES; off += 256)
        if (!all_ff(chan_sector + off, 256) && !nor_program(bank + 256 + off, chan_sector + off, 256)) return false;
    if (!zone_matches(bank) || !nor_read(bank, verify, sizeof(verify)) || memcmp(header, verify, sizeof(header))) return false;
    header[14] = 0;
    if (!nor_program(bank + 14, header + 14, 1) || !nor_read(bank + 14, verify, 1) || verify[0]) return false;
    zone_bank = bank;
    ++zone_generation;
    return true;
}
static bool zone_write_chunk(unsigned off, const u8 *data, unsigned len, u8 *received)
{
    bool next;
    if (off >= ZONE_BYTES || off % ZONE_CHUNK || len != ZONE_CHUNK) return false;
    if (!off) *received = 0;
    memcpy(chan_sector + off, data, len);
    *received |= 1u << (off / ZONE_CHUNK);
    if (off + len < ZONE_BYTES) return true;
    if (*received != 15 || chan_sector[0] > 1) return false;
    next = chan_sector[0] != 0;
    chan_sector[0] = 0xff;
    bool saved = zone_save_notes();
    chan_sector[0] = next;  /* a lost final ACK may cause a repeat */
    if (!saved) return false;
    if (down_is_next != next) {
        bool old = down_is_next;
        down_is_next = next;
        ext_tick(true);
        if (!ext_have || ext_saved[29] != next) { down_is_next = old; return false; }
    }
    return true;
}
static void zone_info_open(void)
{
    u8 record[ZONE_RECORD];
    char name[17];
    unsigned line, k;
    mode_label(mode_sel, name, sizeof(name));
    info_present = false;
    info_read_ok = zone_read(16 + mode_sel * ZONE_RECORD, record, sizeof(record));
    memset(info_lines, 0, sizeof(info_lines));
    if (info_read_ok) {
        unsigned n = strlen(name);
        if (!memcmp(record, name, n) && (n == 16 || record[n] == 0xff)) {
            for (line = 0; line < ZONE_LINES; ++line) {
                const u8 *p = record + 16 + line * ZONE_COLS;
                for (k = 0; k < ZONE_COLS && p[k] != 0xff && p[k]; ++k)
                    info_lines[line][k] = p[k] >= 32 && p[k] <= 126 ? (char)p[k] : '?';
                if (k) info_present = true;
            }
        }
    }
    scr = SCR_ZONE_INFO;
}
static void draw_zone_info(void)
{
    char name[17];
    unsigned line;
    mode_label(mode_sel, name, sizeof(name));
    g_fill(0, 0, 128, 128, C_BLACK);
    g_fill(0, 0, 128, MENU_ROW, C_BLUE);
    g_text_center(&F6, F6.base + 2, name, C_WHITE);
    if (info_present) {
        for (line = 0; line < ZONE_LINES; ++line)
            g_text(&F6, 4, 20 + F6.base + 17 * line, info_lines[line], C_WHITE);
    } else g_text_center(&F6, 55, !info_read_ok ? "READ ERROR" : mode_sel ? "NO GROUP INFO" : "ALL STORED CHANNELS", C_WHITE);
    g_text_center(&F5, 123, "V/M OR EXIT TO RETURN", C_SLAVE);
}
