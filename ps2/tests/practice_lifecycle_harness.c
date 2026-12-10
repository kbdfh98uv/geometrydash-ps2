/* Host-only: extract production teardown; stub gameplay/audio boundaries. */
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#define __PS2__ 1
#define MAX_CHECKPOINTS 100
static struct { void *col_snap, *trig2; } checkpoints[MAX_CHECKPOINTS];
static int checkpoint_count, checkpoint_pointer;
static bool pseudo_checkpoint_exists;
static struct { bool practice_mode; } state;
static struct { bool practiceMusicSync; } settingsState;
static struct { float song_offset; } level_info = { 12.5f };
static unsigned live, frees, resets, reloads, seeks, stops, starts, practice_songs;
static void *allocate(void) {
    void *p=malloc(8);
    assert(p);
    ++live;
    return p;
}
static void release(void *p) {
    if (p) { assert(live); --live; ++frees; free(p); }
}
static void trig2_free_snapshot(void *p) { release(p); }
static void init_variables(void) { assert(!live && !state.practice_mode); ++resets; }
static void reload_level(void) { assert(!live && !state.practice_mode); ++reloads; }
static void seek_music(float f) { assert(f==12.5f); ++seeks; }
static void stop_music(void) { ++stops; }
static void play_level_song(float f) { assert(f==12.5f); ++starts; }
static void play_practice_song(void) { ++practice_songs; }
#define free release
/* PRODUCTION_LIFECYCLE */
#undef free
static void fill(void) {
    for (int i=0;i<MAX_CHECKPOINTS;++i) {
        checkpoints[i].col_snap=allocate();
        checkpoints[i].trig2=allocate();
    }
    checkpoint_count=MAX_CHECKPOINTS;
    checkpoint_pointer=73;
    pseudo_checkpoint_exists=true;
    state.practice_mode=true;
}
static void check_empty(void) {
    assert(!live && !checkpoint_count && !checkpoint_pointer && !pseudo_checkpoint_exists && !state.practice_mode);
    for (int i=0;i<MAX_CHECKPOINTS;++i)
        assert(!checkpoints[i].col_snap && !checkpoints[i].trig2);
}
int main(void) {
    fill(); clear_practice_mode(); check_empty();
    assert(frees==200);
    clear_practice_mode(); check_empty(); assert(frees==200);
    settingsState.practiceMusicSync=true;
    start_practice_mode(); assert(state.practice_mode && !stops);
    fill(); exit_practice_mode(); check_empty();
    assert(frees==400 && resets==1 && reloads==1 && seeks==1 && !stops && !starts);
    settingsState.practiceMusicSync=false;
    start_practice_mode(); assert(state.practice_mode && stops==1 && practice_songs==1);
    fill(); exit_practice_mode(); check_empty();
    assert(frees==600 && resets==2 && reloads==2 && seeks==1 && stops==2 && starts==1);
    puts("PASS: 600 snapshot releases, idempotent teardown, both practice music modes");
    return 0;
}
