#include "record.h"
#include "tuning.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef GEKKO
#include <fat.h>
#endif

#ifndef REC_ROOT                         /* the PC tests use another folder */
#define REC_ROOT "sd:/"
#endif
#define REC_DIR  REC_ROOT "pigeon"

static const char *const KIND_NAMES[REC_KIND_COUNT] = {
    "RIGHT", "LEFT", "BOTH", "STRONG", "SLOW", "STILL"
};

static rec_sample_t samples[REC_MAX_FRAMES];
static int          sample_count;
static int          countdown;
static uint32_t     first_frame;
static rec_kind_t   current_kind;
static rec_state_t  state = REC_NO_SD;
static bool         sd_ok;
static char         last_file[REC_PATH_SIZE];

static bool is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

bool record_init(void)
{
#ifdef GEKKO
    fatInitDefault();
#endif
    if (!is_dir(REC_DIR)) mkdir(REC_DIR, 0777);
    sd_ok = is_dir(REC_DIR);
    state = sd_ok ? REC_IDLE : REC_NO_SD;
    return sd_ok;
}

void record_start(rec_kind_t kind)
{
    if (!sd_ok || record_busy() || state == REC_SAVE_PENDING) return;
    current_kind = kind;
    sample_count = 0;
    countdown = REC_COUNTDOWN_FRAMES;
    state = REC_COUNTDOWN;
}

void record_stop(void)
{
    if (state == REC_COUNTDOWN)    record_cancel();
    else if (state == REC_RUNNING) state = sample_count > 0 ? REC_SAVE_PENDING
                                                            : REC_CANCELLED;
}

void record_cancel(void)
{
    if (record_busy()) state = REC_CANCELLED;
}

void record_update(const input_t *in, uint32_t frame)
{
    if (!record_busy()) return;
    if (!in->remote_ok || !in->nunchuk_ok) {
        record_cancel();
        return;
    }
    if (state == REC_COUNTDOWN) {
        if (--countdown > 0) return;
        state = REC_RUNNING;
        return;
    }

    if (sample_count == 0) first_frame = frame;
    rec_sample_t *s = &samples[sample_count++];
    s->frame     = frame - first_frame;
    s->remote_g  = in->remote_g;
    s->nunchuk_g = in->nunchuk_g;
    s->buttons   = in->held;
    if (sample_count == REC_MAX_FRAMES) record_stop();
}

int record_format_line(char *out, size_t size, const rec_sample_t *s)
{
    return snprintf(out, size, "%lu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%lu\n",
                    (unsigned long)s->frame,
                    (double)s->remote_g.x, (double)s->remote_g.y,
                    (double)s->remote_g.z, (double)s->nunchuk_g.x,
                    (double)s->nunchuk_g.y, (double)s->nunchuk_g.z,
                    (unsigned long)s->buttons);
}

static bool write_samples(const char *path)
{
    char line[REC_LINE_SIZE];
    FILE *f = fopen(path, "w");
    if (f == NULL) return false;

    bool ok = fputs("frame,wx,wy,wz,nx,ny,nz,buttons\n", f) >= 0;
    for (int i = 0; ok && i < sample_count; i++) {
        record_format_line(line, sizeof line, &samples[i]);
        ok = fputs(line, f) >= 0;
    }
    if (fclose(f) != 0) ok = false;
    if (!ok) remove(path);               /* never leave half a recording */
    return ok;
}

bool record_save(void)
{
    char path[REC_PATH_SIZE];
    struct stat st;

    if (state != REC_SAVE_PENDING) return false;
    state = REC_ERROR;
    for (int n = 1; n <= REC_MAX_FILES; n++) {
        snprintf(path, sizeof path, REC_DIR "/%s-%02d.CSV",
                 KIND_NAMES[current_kind], n);
        if (stat(path, &st) == 0) continue;      /* never overwrite */
        if (write_samples(path)) {
            strcpy(last_file, strrchr(path, '/') + 1);
            state = REC_SAVED;
        }
        break;
    }
    return state == REC_SAVED;
}

rec_state_t record_state(void) { return state; }

bool record_busy(void)
{
    return state == REC_COUNTDOWN || state == REC_RUNNING;
}

int record_frames_left(void)
{
    if (state == REC_COUNTDOWN) return countdown;
    if (state == REC_RUNNING)   return REC_MAX_FRAMES - sample_count;
    return 0;
}

const char *record_kind_name(rec_kind_t kind) { return KIND_NAMES[kind]; }
const char *record_last_file(void) { return last_file; }
