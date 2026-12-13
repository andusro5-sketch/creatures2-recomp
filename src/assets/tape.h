/* Extraction from the ORIGINAL Thalamus cassette of Creatures 2 (two .tap files: side A and side B).
 *
 * The cassette is played on the cycle-exact core. Side A's Cyberload boot (encrypted stages, timer-driven
 * decryption, its own turbo loader) runs as on a real C64 and starts the game, which then asks for side B and
 * loads its files with its own loader ($4800, X = file number from $133D; the IRQ handler at $4000 reads the
 * pulses). Every file loads to $5800-$AFFF.
 *
 * Result: the machine as the game first enters its loader (all of side A loaded, the "rewind side B" screen up),
 * and, for each of the 12 files on side B, exactly what the original loader writes. */
#ifndef CREATURES2_TAPE_H
#define CREATURES2_TAPE_H
#include "../c64/machine.h"

#define TAPE_FILES 13                   /* file numbers 1..12 (side B names 1..9, A, B, C); 0 is not on the tape */
#define TAPE_FIRST_FILE 1
#define TAPE_MAX_PATCH 26000
#define TAPE_LOADER_ENTRY 0x4800        /* the game's cassette loader: X = file number, never returns */
#define TAPE_LOADER_DONE  0x48A0        /* where the game continues once the file is in */
#define TAPE_FILE_VAR     0x133D        /* the file number the game asks for (the game's progress) */
typedef struct {
    uint32_t n;                         /* bytes written while the file loaded */
    int32_t tape_pos;                   /* side B pulse index where this file's load started */
    uint16_t addr[TAPE_MAX_PATCH];
    uint8_t  val[TAPE_MAX_PATCH];
    u8 a, x, y, p, sp;                  /* registers / flags at TAPE_LOADER_DONE */
    u8 colram[1024];                    /* colour RAM afterwards (the loading screen writes some) */
    Cia cia1_before, cia1_after, cia2_before, cia2_after;
    u8 vic_before[64], vic_after[64];
    u8 sid_before[32], sid_after[32];
    u8 colram_before[1024];
} TapeFile;

typedef struct {
    Machine start;                      /* state at the first entry to TAPE_LOADER_ENTRY (side A done) */
    TapeFile file[TAPE_FILES];          /* file[0] stays empty */
} TapeAssets;

typedef void (*TapeProgress)(const char *what, int percent);
int tape_is_side_a(const char *path);   /* quick check (reads only the boot header) */
int tape_extract(const char *side_a, const char *side_b, TapeAssets *out, TapeProgress cb, char *err, int errlen);
int tape_assets_save(const char *path, const TapeAssets *a);
int tape_assets_load(const char *path, TapeAssets *a);
uint32_t tape_assets_fingerprint(const TapeAssets *a);
/* the loading screen: tape_extract also keeps the machine as side A's Cyberload picture is up and its music
 * starts. Run it with no tape and the loader waits for the tape forever, music and all. */
extern Machine tape_loader_snapshot; extern int tape_loader_valid;
int tape_loader_save(const char *path);
int tape_loader_load(const char *path);
/* native replacement for the cassette loader: apply side B file `file` to the running machine */
void tape_file_apply(const TapeAssets *a, int file);

/* research hooks (optional) */
extern void (*tape_frame_hook)(long frame, int side);
extern void (*tape_eol_hook)(int raster);   /* raster line callback while side A plays */
#endif
