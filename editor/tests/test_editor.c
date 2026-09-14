#include "document.h"
#include "playtest.h"
#include "brick_visual.h"
#include "collision.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Document d;
static Game game;
static unsigned char original[ED_BANK_BYTES];
static char error[256];

static void original_visuals(void) {
    Brick b;
    /* Golden atlas addresses from Blaster.inc / MAIN.ASM:4918-5000.
     * In particular, EDIT and PLAY do not share the multi-hit base. */
    for(int color=0;color<4;color++) {
        brick_init(&b,0,(unsigned char)(0x24|(color<<6)));
        BrickVisual edit=brick_visual(&b,1,0), play=brick_visual(&b,0,0);
        assert(edit.x==33 && play.x==66);
        assert(edit.y==95+17*color && play.y==edit.y);
        b.hp--;
        assert(brick_visual(&b,0,0).x==99);
        brick_init(&b,0,(unsigned char)(0x08|(color<<6)));
        assert(brick_visual(&b,1,0).x==585);
        assert(brick_visual(&b,1,0).y==29+17*color);
        b.reflet_timer=5;
        assert(brick_visual(&b,0,0).y==301+17*color);
        b.reflet_timer=2;
        assert(brick_visual(&b,0,0).y==97+17*color);
        b.reflet_timer=1;
        assert(brick_visual(&b,0,0).y==29+17*color);
        brick_init(&b,0,(unsigned char)(0x18|(color<<6)));
        assert(brick_visual(&b,1,25).x==231);
        assert(brick_visual(&b,0,4).x==231);
        assert(brick_visual(&b,0,5).x==264);
        assert(brick_visual(&b,0,25).x==396);
        assert(brick_visual(&b,0,30).x==231);
    }
}

static void write_bytes(const char *path, const void *data, size_t n) {
    FILE *f=fopen(path,"wb"); assert(f);
    assert(fwrite(data,1,n,f)==n); assert(fclose(f)==0);
}
static void assert_file(const char *path, const void *data, size_t n) {
    unsigned char buf[ED_BANK_BYTES+1];
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fread(buf,1,sizeof(buf),f)==n);
    assert(memcmp(buf,data,n)==0); fclose(f);
}
static void brushes_and_history(void) {
    const unsigned char bases[]={0x21,0x24,0x08,0x11,0x18};
    for(int t=0;t<5;t++) for(int c=0;c<4;c++)
        assert(doc_brush(t,c)==(bases[t]|(c<<6)));
    doc_init(&d); assert(doc_count(&d)==1); assert(!doc_dirty(&d));
    doc_checkpoint(&d); doc_grid(&d)[37]=doc_brush(4,3);
    assert(doc_dirty(&d));
    doc_undo(&d); assert(doc_grid(&d)[37]==0); assert(!doc_dirty(&d));
    doc_redo(&d); assert(doc_grid(&d)[37]==0xd8);
    doc_swap(&d); assert(doc_grid(&d)[37]==0);
    doc_swap(&d); assert(doc_grid(&d)[37]==0xd8);
    for(int i=1;i<ED_LEVELS;i++) { assert(doc_append(&d)); assert(d.board.current==i); }
    assert(!doc_append(&d)); assert(doc_count(&d)==80);
    doc_undo(&d); assert(doc_count(&d)==79);
    doc_redo(&d); assert(doc_count(&d)==80);
}
static void imports_and_exports(const char *source) {
    doc_init(&d);
    FILE *f=fopen(source,"rb"); assert(f);
    assert(fread(original,1,sizeof(original),f)==sizeof(original)); fclose(f);
    assert(doc_import(&d,source,error,sizeof(error)));
    assert(doc_count(&d)==40); assert(!doc_dirty(&d));
    assert(doc_export(&d,"roundtrip.lv0",1,error,sizeof(error)));
    assert_file("roundtrip.lv0",original,sizeof(original));
    d.board.current=17;
    assert(doc_export(&d,"single.lvl",0,error,sizeof(error)));
    assert_file("single.lvl",original+17*ED_CELLS,ED_CELLS);
    d.board.current=3;
    assert(doc_import(&d,"single.lvl",error,sizeof(error)));
    assert(memcmp(doc_grid(&d),original+17*ED_CELLS,ED_CELLS)==0);
    assert(memcmp(d.board.bytes,original,3*ED_CELLS)==0);
    assert(memcmp(d.board.bytes+4*ED_CELLS,original+4*ED_CELLS,ED_BANK_BYTES-4*ED_CELLS)==0);
    assert(doc_dirty(&d));
    doc_undo(&d); assert(memcmp(d.board.bytes,original,ED_BANK_BYTES)==0);
    write_bytes("bad.lvl",original,ED_CELLS-1);
    assert(!doc_import(&d,"bad.lvl",error,sizeof(error)));
    assert(memcmp(d.board.bytes,original,ED_BANK_BYTES)==0);
    write_bytes("bad.lvl",original,ED_CELLS+1);
    assert(!doc_import(&d,"bad.lvl",error,sizeof(error)));
    unsigned char sentinel[ED_CELLS]; memset(sentinel,0xff,sizeof(sentinel));
    write_bytes("bad.lvl",sentinel,sizeof(sentinel));
    assert(!doc_import(&d,"bad.lvl",error,sizeof(error)));
    assert(!doc_import(&d,"missing/no-file",error,sizeof(error)));
    assert(memcmp(d.board.bytes,original,ED_BANK_BYTES)==0);
    assert(!doc_export(&d,"missing/sub/file.lv0",1,error,sizeof(error)));
    write_bytes("roundtrip.lv0.tmp","keep",4);
    assert(!doc_export(&d,"roundtrip.lv0",1,error,sizeof(error)));
    assert_file("roundtrip.lv0",original,sizeof(original));
    assert_file("roundtrip.lv0.tmp","keep",4);
    remove("roundtrip.lv0.tmp");
    doc_checkpoint(&d); doc_grid(&d)[13]=0;
    assert(doc_export(&d,"roundtrip.lv0",1,error,sizeof(error)));
    assert_file("roundtrip.lv0",d.board.bytes,ED_BANK_BYTES);
    assert(!doc_dirty(&d));
    remove("roundtrip.lv0"); remove("single.lvl"); remove("bad.lvl");
}
static void playtest_snapshot(void) {
    doc_init(&d);
    /* A normal brick lies directly above the ball, away from the paddle. */
    int cell=10*ED_COLS+6;
    doc_grid(&d)[cell]=doc_brush(0,0);
    memcpy(original,d.board.bytes,ED_BANK_BYTES);
    playtest_start(&game,&d,NULL,NULL,1,DIFFICULTY_EASY);
    assert(game.state==STATE_READY_TO_PLAY);
    assert(game.world==1 && game.current_level.bricks[cell]==0x21);
    assert(game.bricks[cell].active && game.bricks[cell].hp==1);
    assert(game.ball_count==1 && game.balls[0].is_magnetic);
    FrameInput fi={0}; fi.fire_pressed=1;
    game_update(&game,&fi);
    assert(game.state==STATE_PLAYING);
    fi.fire_pressed=0;
    ball_init(&game.balls[0],game.bricks[cell].x+10,game.bricks[cell].y+20);
    game.balls[0].is_magnetic=0;
    ball_set_velocity(&game.balls[0],0,-4);
    for(int i=0;i<120 && game.state==STATE_PLAYING;i++) game_update(&game,&fi);
    assert(!game.bricks[cell].active);
    assert(game.state==STATE_NEW_PLAY);
    assert(memcmp(d.board.bytes,original,ED_BANK_BYTES)==0);
    playtest_start(&game,&d,NULL,NULL,1,DIFFICULTY_HARD);
    assert(game.bricks[cell].active && game.score==0);
    assert(game.difficulty==DIFFICULTY_HARD);
    /* Repeated test resets preserve the editor and begin from its current slot. */
    assert(doc_append(&d)); doc_grid(&d)[70]=doc_brush(1,2);
    playtest_start(&game,&d,NULL,NULL,0,DIFFICULTY_MEDIUM);
    assert(game.level_num==2 && game.bricks[70].hp==4);
    assert(!game.bricks[cell].active);

    /* Repeated contact must not re-arm an active indestructible reflection. */
    doc_init(&d);
    doc_grid(&d)[cell]=0x08;
    playtest_start(&game,&d,NULL,NULL,0,DIFFICULTY_EASY);
    game.bricks[cell].reflet_timer=2;
    ball_init(&game.balls[0],game.bricks[cell].x+10,game.bricks[cell].y+20);
    game.balls[0].is_magnetic=0;
    ball_set_velocity(&game.balls[0],1,-4);
    for(int i=0;i<10 && game.balls[0].vy<0;i++) {
        collision_bricks(&game.balls[0],game.bricks,BRICK_COUNT);
        ball_move(&game.balls[0]);
    }
    assert(game.balls[0].vy>0);
    assert(game.bricks[cell].reflet_timer==2);
}
static void all_original_levels(const char *source, int world) {
    assert(doc_import(&d,source,error,sizeof(error)));
    unsigned char saved[ED_BANK_BYTES];
    memcpy(saved,d.board.bytes,sizeof(saved));
    const Difficulty modes[]={DIFFICULTY_EASY,DIFFICULTY_MEDIUM,DIFFICULTY_HARD};
    for(int n=0;n<doc_count(&d);n++) for(int diff=0;diff<3;diff++) {
        d.board.current=n;
        playtest_start(&game,&d,NULL,NULL,world,modes[diff]);
        assert(memcmp(game.current_level.bricks,doc_grid(&d),ED_CELLS)==0);
        for(int i=0;i<ED_CELLS;i++) {
            const unsigned char raw=doc_grid(&d)[i];
            assert(game.bricks[i].raw==raw);
            assert(game.bricks[i].x==112+32*(i%13));
            assert(game.bricks[i].y==16*(i/13));
        }
        FrameInput input={0}; input.button_speed_mul=1;
        input.fire_pressed=1;
        for(int frame=0;frame<360;frame++) {
            game_update(&game,&input);
            input.fire_pressed=0;
            if(game.state==STATE_NEW_PLAY || game.state==STATE_GAME_OVER) break;
        }
        assert(memcmp(saved,d.board.bytes,sizeof(saved))==0);
    }
}

int main(int argc,char **argv) {
    assert(argc==4);
    brushes_and_history();
    original_visuals();
    for(int i=1;i<argc;i++) imports_and_exports(argv[i]);
    playtest_snapshot();
    for(int i=1;i<argc;i++) all_original_levels(argv[i],i-1);
    puts("PASS: original bank roundtrip, single import, invalid I/O, history, brush codes, real engine collision and restart.");
    return 0;
}
