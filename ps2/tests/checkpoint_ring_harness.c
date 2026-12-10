/* Host-only stubs for player, audio and dynamic snapshot boundaries. */
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define __PS2__ 1
#define MAX_CHECKPOINTS 100
#define MAX_COPY_LINKS 4
#define AUTO_CHECKPOINT_TIME 1.f
typedef struct { float x, timeElapsed; bool flying; } Player;
typedef struct { int value; } CopyLink;
static CopyLink copy_links[MAX_COPY_LINKS];
static int copy_link_count;
static struct {
    Player player, player2, old_player;
    float camera_x,camera_y,camera_intended_y,ground_y,ceiling_y,ground_y_gfx;
    bool mirroring,dual,dead,practice_mode;
    int mirror_mult;
    float mirror_timer,original_mirror_factor,intended_mirror_factor,mirror_speed_factor,mirror_factor,dual_portal_y;
    unsigned char speed;
} state;
static struct { bool autoCheckpoints,quickCheckpoints,practiceMusicSync; } settingsState;
static struct { float wall_y,song_offset; } level_info;
static int current_fading_effect;
static bool p1_trail;
static unsigned live,peak,fail_color,fail_trig;
static void *allocate(void) {
    int *p=malloc(sizeof(int)); assert(p);
    *p=(int)state.player.x;
    ++live; if(live>peak) peak=live;
    return p;
}
static void release(void *p) {
    if(p) { assert(live); --live; free(p); }
}
static void *col_snapshot_save(void *p) {
    if(fail_color) { release(p); return NULL; }
    if(!p) return allocate();
    *(int *)p=(int)state.player.x;
    return p;
}
static void *trig2_save(void) { return fail_trig?NULL:allocate(); }
static void trig2_free_snapshot(void *p) { release(p); }
static void col_snapshot_restore(const void *p) { assert(p && *(const int *)p==(int)state.player.x); }
static void trig2_restore(const void *p) { assert(p && *(const int *)p==(int)state.player.x); }
static bool player_gamemode_is_flying(const Player *p) { return p->flying; }
static void seek_music(float offset) { (void)offset; }
static void update_attempt_text_pos(void) {}
void delete_last_checkpoint(void);
#define free release
/* PRODUCTION_RING */
#undef free
static void check_ring(void) {
    for(int i=0;i<checkpoint_count;++i) {
        int n=(checkpoint_pointer+MAX_CHECKPOINTS-i)%MAX_CHECKPOINTS;
        CheckpointData *c=&checkpoints[n];
        assert(c->col_snap && c->trig2);
        assert(*(int *)c->col_snap==(int)c->p1.x);
        assert(*(int *)c->trig2==(int)c->p1.x);
    }
}
int main(void) {
    state.practice_mode=true; settingsState.autoCheckpoints=true;
    fail_color=1;
    assert(!try_new_checkpoint() && !checkpoint_count && !checkpoint_pointer && !live);
    fail_color=0; fail_trig=1;
    assert(!try_new_checkpoint() && !checkpoint_count && !checkpoint_pointer && !live);
    fail_trig=0;
    for(int i=1;i<=100;++i) {state.player.x=(float)i; new_checkpoint();}
    assert(checkpoint_count==100 && checkpoint_pointer==0 && live==200 && peak==200);
    check_ring();
    state.player.x=101; fail_color=1;
    assert(!try_new_checkpoint() && checkpoint_count==99 && checkpoint_pointer==0 && live==198);
    check_ring();
    fail_color=0; new_checkpoint();
    assert(checkpoint_count==100 && checkpoint_pointer==1 && live==200);
    state.player.x=102; fail_trig=1;
    assert(!try_new_checkpoint() && checkpoint_count==99 && checkpoint_pointer==1 && live==198);
    check_ring();
    fail_trig=0; new_checkpoint();
    assert(checkpoint_count==100 && checkpoint_pointer==2 && live==200 && peak==200);
    state.old_player.flying=true; pseudo_checkpoint_exists=true;
    restore_checkpoint();
    assert(checkpoint_count==99 && checkpoint_pointer==1 && !pseudo_checkpoint_exists && state.player.x==101);
    check_ring();
    pseudo_checkpoint_exists=true; new_checkpoint(); assert(!pseudo_checkpoint_exists);
    pseudo_checkpoint_exists=true; delete_last_checkpoint(); assert(!pseudo_checkpoint_exists && checkpoint_count==99);
    check_ring();
    state.dead=true; int before=checkpoint_pointer;
    assert(!try_new_checkpoint() && checkpoint_pointer==before);
    clear_practice_mode(); assert(!live && !checkpoint_count);
    puts("PASS: checkpoint color/trigger OOM, full ring wrap, valid restoration, pseudo discard and unchanged peak");
    return 0;
}
