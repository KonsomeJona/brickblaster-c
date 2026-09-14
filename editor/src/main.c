/* Standalone raylib port of the EDITOR.ASM screen.
 * Original 640x480 layout, atlas panel, cursor, arrows and F1-F12 mapping.
 * Play mode uses the converted BrickBlaster engine, on a copy of the grid. */
#include "document.h"
#include "playtest.h"
#include "draw.h"
#include "audio.h"
#include "i18n.h"
#include "brick_visual.h"
#include "asm_random.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define UI_W 640
#define UI_H 480
typedef enum { NONE, IMPORT, EXPORT_LEVEL, EXPORT_BANK, DISCARD_IMPORT,
               OVERWRITE, QUIT, NEW_DOCUMENT, COMMANDS } Dialog;
static Document doc;
static Game game;
static Assets assets;
static AudioState sounds;
static DrawContext renderer;
static Vector2 mouse;
static Dialog dialog, export_kind;
static char path[1024] = "custom.lv0", message[256] = "Pret. Importez un monde ou dessinez votre premier niveau.";
static int brush, color, world, difficulty, playing, paused, quit_app, stroke;
static int keyboard_col, keyboard_row, path_selected, pending_fire;
static double accumulator;
static double next_cursor_move;
static RenderTexture2D ui;
static int smoke, frame;
static int input_enabled=1;
static const Difficulty difficulties[] = {DIFFICULTY_EASY, DIFFICULTY_MEDIUM, DIFFICULTY_HARD};
static const Color colors[] = {{79,202,124,255},{85,151,239,255},{185,113,225,255},{240,158,79,255}};
static const Color background = {0,0,0,255}, panel = {20,24,42,255}, muted = {160,168,190,255};

static void label(const char *s, int x, int y, int size, Color c) { DrawText(s,x,y,size,c); }
static int button(Rectangle r, const char *text, int active, int enabled) {
    int hover = enabled && input_enabled && CheckCollisionPointRec(mouse, r);
    DrawRectangleRec(r, hover ? (Color){44,46,68,255} : panel);
    DrawRectangleLinesEx(r,1,active ? ORANGE : muted);
    label(text, (int)r.x+8, (int)r.y+(int)(r.height-12)/2, 12, enabled ? RAYWHITE : muted);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
static void open_dialog(Dialog kind) {
#ifdef __EMSCRIPTEN__
    if(kind==IMPORT) { dialog=NONE; stroke=0; EM_ASM({ window.BrickEditor.requestImport(); }); return; }
    if(kind==EXPORT_LEVEL || kind==EXPORT_BANK) {
        dialog=NONE; stroke=0;
        EM_ASM({ window.BrickEditor.download($0); },kind==EXPORT_BANK);
        return;
    }
#endif
    dialog = kind;
    path_selected = 1;
    stroke = 0;
    if (kind == EXPORT_LEVEL) snprintf(path,sizeof(path),"level_%02d.lvl",doc.board.current+1);
    if (kind == EXPORT_BANK) snprintf(path,sizeof(path),"custom.lv%d",world);
}
static void import_file(void) {
    char err[180];
    if (doc_import(&doc,path,err,sizeof(err))) {
        snprintf(message,sizeof(message),"Import termine : %d niveau(x).",doc_count(&doc));
        const char *ext = GetFileExtension(path);
        if (strcmp(ext,".lv0")==0) world=0;
        if (strcmp(ext,".lv1")==0) world=1;
        if (strcmp(ext,".lv2")==0) world=2;
        assets_select_world(&assets,world);
        dialog=NONE;
    } else { snprintf(message,sizeof(message),"Import refuse : %s",err); dialog=IMPORT; }
}
static void export_file(void) {
    char err[180];
    if (doc_export(&doc,path,export_kind==EXPORT_BANK,err,sizeof(err))) {
        snprintf(message,sizeof(message),export_kind==EXPORT_BANK ?
                 "Monde exporte (31200 octets)." : "Niveau exporte (390 octets). Le monde complet reste a sauvegarder.");
        dialog=NONE;
    } else { snprintf(message,sizeof(message),"Echec : %s",err); dialog=export_kind; }
}
static void start_test(void) {
    playtest_start(&game,&doc,&assets,IsAudioDeviceReady() ? &sounds : NULL,world,difficulties[difficulty]);
    playing=1; paused=0; accumulator=0; stroke=0; pending_fire=0;
}
static void navigate(int delta) {
    int next=doc.board.current+delta;
    if (next>=0 && next<doc_count(&doc)) doc.board.current=next;
    stroke=0;
}
static void append_level(void) {
    snprintf(message,sizeof(message),doc_append(&doc) ? "Nouveau niveau ajoute." : "Le monde contient deja 80 niveaux.");
}
static void new_document(void) {
    if(doc_dirty(&doc)) dialog=NEW_DOCUMENT;
    else { doc_init(&doc); snprintf(message,sizeof(message),"Nouveau monde vide."); }
}
static void paint(int index, unsigned char value) {
    if (doc_grid(&doc)[index]==value) return;
    if (!stroke) { doc_checkpoint(&doc); stroke=1; }
    doc_grid(&doc)[index]=value;
}
static void editor_input(void) {
    int ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
    /* Added workspace commands; the original commands below keep ASM order. */
    if (ctrl && IsKeyPressed(KEY_N)) { new_document(); return; }
    if (ctrl && IsKeyPressed(KEY_O)) { open_dialog(IMPORT); return; }
    if (ctrl && IsKeyPressed(KEY_S)) { open_dialog(EXPORT_BANK); return; }
    if (ctrl && IsKeyPressed(KEY_E)) { open_dialog(EXPORT_LEVEL); return; }
    if (IsKeyPressed(KEY_ESCAPE)) { dialog=COMMANDS; stroke=0; return; }
    if (IsKeyPressed(KEY_TAB)) { start_test(); return; }
    if (ctrl && IsKeyPressed(KEY_Z)) { doc_undo(&doc); stroke=0; return; }
    if (ctrl && IsKeyPressed(KEY_Y)) { doc_redo(&doc); stroke=0; return; }

    /* MAIN.ASM calls refresh_mouse before refresh_editor. Absolute pointing
     * is a raylib adaptation; retain the original mouse bounds and grid. */
    Rectangle grid={BRICK_ORIGIN_X,0,ED_COLS*32,416};
    int over_grid=CheckCollisionPointRec(mouse,grid);
    int buttons=(IsMouseButtonDown(MOUSE_BUTTON_LEFT)?1:0) |
                (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)?2:0) |
                (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)?4:0);
    Vector2 delta=GetMouseDelta();
    if(over_grid && (delta.x || delta.y || buttons)) {
        keyboard_col=(int)((mouse.x-grid.x)/32);
        keyboard_row=(int)(mouse.y/16);
        if(keyboard_row<2) keyboard_row=2;
        if(keyboard_row>25) keyboard_row=25;
    }
    /* EDITOR.ASM: Space wins over Delete, then read_click tests BL == 2.
     * Left+right and middle therefore DRAW, and painting consumes the frame
     * before function keys or arrows can change the brush/cursor. */
    if(IsKeyDown(KEY_SPACE)) {
        paint(keyboard_row*ED_COLS+keyboard_col,doc_brush(brush,color)); return;
    }
    if(IsKeyDown(KEY_DELETE)) {
        paint(keyboard_row*ED_COLS+keyboard_col,0); return;
    }
    if(over_grid && buttons) {
        paint(keyboard_row*ED_COLS+keyboard_col,buttons==2 ? 0 : doc_brush(brush,color)); return;
    }
    stroke=0;
    /* Original first-match priority, including a key held during painting.
     * Latch until release so swap cannot repeat on every render frame. */
    static int function_latch;
    if(function_latch && !IsKeyDown(function_latch)) function_latch=0;
    if(function_latch) return;
    for(int i=0;i<12;i++) if(IsKeyDown(KEY_F1+i)) {
        function_latch=KEY_F1+i;
        if(i<4) brush=i;
        else if(i<8) color=i-4;
        else if(i==8) brush=4;
        else if(i==9) doc_swap(&doc);
        else if(i==10) open_dialog(IMPORT);
        else open_dialog(EXPORT_BANK);
        return;
    }
    for(int i=0;i<4;i++) if(IsKeyPressed(KEY_ONE+i)) { color=i; return; }
    /* Added clickable atlas icons do not change their original art. */
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
       CheckCollisionPointRec(mouse,(Rectangle){535,22,101,216})) {
        int row=(int)((mouse.y-22)/18);
        if(row<4) brush=row;
        else if(row<8) color=row-4;
        else if(row==8) brush=4;
        else if(row==9) doc_swap(&doc);
        else if(row==10) open_dialog(IMPORT);
        else if(row==11) open_dialog(EXPORT_BANK);
        return;
    }
    if(IsKeyPressed(KEY_PAGE_UP)) { navigate(1); return; }
    if(IsKeyPressed(KEY_PAGE_DOWN)) { navigate(-1); return; }
    /* Attente 4/5 retraces plus the normal wait_synchro. */
    int arrow=IsKeyDown(KEY_UP) ? KEY_UP : IsKeyDown(KEY_DOWN) ? KEY_DOWN :
              IsKeyDown(KEY_RIGHT) ? KEY_RIGHT : IsKeyDown(KEY_LEFT) ? KEY_LEFT : 0;
    if(!arrow) next_cursor_move=0;
    else {
        if(GetTime()>=next_cursor_move) {
            if(arrow==KEY_LEFT && keyboard_col>0) keyboard_col--;
            if(arrow==KEY_RIGHT && keyboard_col<ED_COLS-1) keyboard_col++;
            if(arrow==KEY_UP && keyboard_row>0) keyboard_row--;
            if(arrow==KEY_DOWN && keyboard_row<25) keyboard_row++;
            next_cursor_move=GetTime()+((arrow==KEY_UP||arrow==KEY_DOWN)?5.0:6.0)/60.0;
        }
        return;
    }
    if(ctrl && IsKeyPressed(KEY_INSERT)) append_level();
}
static void test_input(void) {
    if (IsKeyPressed(KEY_TAB)||IsKeyPressed(KEY_ESCAPE)) { playing=0; accumulator=0; return; }
    if (IsKeyPressed(KEY_R)) { start_test(); return; }
    if (IsKeyPressed(KEY_P)) paused=!paused;
    if (paused || game.state==STATE_NEW_PLAY || game.state==STATE_GAME_OVER) return;
    FrameInput fi={0};
    fi.move_left=IsKeyDown(KEY_LEFT)||IsKeyDown(KEY_A);
    fi.move_right=IsKeyDown(KEY_RIGHT)||IsKeyDown(KEY_D);
    Vector2 delta=GetMouseDelta();
    fi.pointer_active=(delta.x!=0 || delta.y!=0) && mouse.x>=BRICK_ORIGIN_X && mouse.x<BRICK_ORIGIN_X+ED_COLS*32;
    fi.pointer_game_x=mouse.x;
    fi.fire_pressed=IsKeyPressed(KEY_SPACE) ||
        (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse,(Rectangle){BRICK_ORIGIN_X,0,ED_COLS*32,480}));
    fi.fire_held=IsKeyDown(KEY_SPACE)||IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    fi.button_speed_mul=1;
    /* Fixed 60 Hz engine steps, independent of resize/render stalls. Keep a
     * fire edge pending if the render frame is shorter than one engine tick. */
    pending_fire |= fi.fire_pressed;
    accumulator += fmin(GetFrameTime(),.1);
    while (accumulator>=1.0/60.0) {
        fi.fire_pressed=pending_fire;
        pending_fire=0;
        game_update(&game,&fi);
        asm_calc_random(); /* DRAW.ASM: wait_synchro, once per simulation tick. */
        accumulator-=1.0/60.0;
        if(game.state==STATE_NEW_PLAY || game.state==STATE_GAME_OVER) { accumulator=0; break; }
    }
}
static void draw_editor(void) {
    BeginTextureMode(renderer.canvas);
    ClearBackground(BLACK);
    int set=world==1 ? 1 : 0;
    int bg=doc.board.current%ASSETS_BG_COUNT;
    if(assets.backgrounds_loaded[set][bg]) DrawTexture(assets.backgrounds[set][bg],0,0,WHITE);
    /* FILE.ASM:create_border — five 42x96 tiles on each side. */
    for(int y=0;y<480;y+=96) {
        DrawTextureRec(assets.sprite_sheet,(Rectangle){579,610,42,96},(Vector2){70,y},WHITE);
        DrawTextureRec(assets.sprite_sheet,(Rectangle){579,514,42,96},(Vector2){528,y},WHITE);
    }
    for(int i=0;i<ED_CELLS;i++) {
        int x=BRICK_ORIGIN_X+(i%ED_COLS)*32, y=(i/ED_COLS)*16;
        unsigned char b=doc_grid(&doc)[i];
        if(b && b!=0xff) {
            Brick brick;
            brick_init(&brick,i,b);
            BrickVisual source=brick_visual(&brick,1,0);
            if(assets.sprite_sheet_loaded) DrawTextureRec(assets.sprite_sheet,(Rectangle){source.x,source.y,32,16},(Vector2){x,y},WHITE);
            else DrawRectangle(x,y,31,15,colors[b>>6]);
        }
    }
    /* EDITOR.ASM:33-55 / Blaster.inc:355-388: actual panel and selector art. */
    DrawTextureRec(assets.sprite_sheet,(Rectangle){456,94,101,238},(Vector2){535,16},WHITE);
    int type_row=brush==4 ? 8 : brush;
    DrawTextureRec(assets.sprite_sheet,(Rectangle){33,163,14,16},(Vector2){546,22+18*type_row},WHITE);
    DrawTextureRec(assets.sprite_sheet,(Rectangle){33,163,14,16},(Vector2){546,22+18*(color+4)},WHITE);
    DrawTextureRec(assets.sprite_sheet,(Rectangle){0,163,32,16},
                   (Vector2){BRICK_ORIGIN_X+keyboard_col*32,keyboard_row*16},WHITE);
    /* init_panel / init_score / option_text_editor, with the original font. */
    font_draw_string(&renderer.font,TextFormat("%02d",doc.board.current+1),123,9,WHITE);
    font_draw_string(&renderer.font,"000000",426,9,WHITE);
    font_draw_string(&renderer.font,"level editor      ",195,446,WHITE);
    EndTextureMode();
}
/* Added file commands live in transient overlays. The default screen remains
 * the original editor canvas, with no surrounding toolbar or grid overlay. */
static void draw_workspace(void) {
    ClearBackground(BLACK);
    DrawTexturePro(renderer.canvas.texture,(Rectangle){0,0,640,-480},
                   (Rectangle){0,0,640,480},(Vector2){0,0},0,WHITE);
    if(playing) {
        const char *status=paused ? "pause" : game.state==STATE_NEW_PLAY ? "niveau termine" :
            game.state==STATE_GAME_OVER ? "partie terminee" :
            (game.state==STATE_READY_TO_PLAY || game.state==STATE_READY_TO_PLAY_AGAIN) ? "espace pour lancer" : "";
        if(*status) {
            DrawRectangle(195,446,270,22,BLACK);
            font_draw_string(&renderer.font,status,195,446,WHITE);
        }
    }
    if(dialog==NONE) return;
    DrawRectangle(0,0,640,480,(Color){0,0,0,170});
    DrawRectangle(76,40,488,400,panel);
    DrawRectangleLines(76,40,488,400,ORANGE);
    if(dialog==COMMANDS) {
        label("COMMANDES DE L'EDITEUR",96,56,20,ORANGE);
        label("F1-F4 briques | F5-F8 couleurs | F9 teleporteur",96,86,12,RAYWHITE);
        label("F10 echange | F11 importer | F12 exporter monde",96,104,12,RAYWHITE);
        if(button((Rectangle){96,132,216,28},"Importer (F11 / Ctrl O)",0,1)) open_dialog(IMPORT);
        if(button((Rectangle){324,132,216,28},"Exporter monde (F12)",0,1)) open_dialog(EXPORT_BANK);
        if(button((Rectangle){96,168,216,28},"Exporter niveau (Ctrl E)",0,1)) open_dialog(EXPORT_LEVEL);
        if(button((Rectangle){324,168,216,28},"Jouer / Tester (Tab)",1,1)) { dialog=NONE; start_test(); }
        if(button((Rectangle){96,204,216,28},"Precedent (PgDn)",0,1)) navigate(-1);
        if(button((Rectangle){324,204,216,28},"Suivant (PgUp)",0,1)) navigate(1);
        if(button((Rectangle){96,240,216,28},"Ajouter (Ctrl Inser)",0,1)) append_level();
        if(button((Rectangle){324,240,216,28},"Nouveau monde (Ctrl N)",0,1)) { dialog=NONE; new_document(); }
        if(button((Rectangle){96,276,216,28},"Annuler (Ctrl Z)",0,1)) doc_undo(&doc);
        if(button((Rectangle){324,276,216,28},"Retablir (Ctrl Y)",0,1)) doc_redo(&doc);
        if(button((Rectangle){96,312,216,28},TextFormat("Monde : %d",world),0,1)) {
            world=(world+1)%3; assets_select_world(&assets,world);
        }
        const char *names[]={"Facile","Moyen","Difficile"};
        if(button((Rectangle){324,312,216,28},names[difficulty],0,1)) difficulty=(difficulty+1)%3;
        label("Souris : poser / effacer | Fleches, Espace, Suppr",96,354,12,muted);
        label("En test : P pause, R recommencer, Tab/Echap retour",96,374,12,muted);
        if(button((Rectangle){324,400,216,26},"Retour (Echap)",0,1)) dialog=NONE;
        return;
    }
    const char *title=dialog==IMPORT ? "IMPORTER NIVEAU / MONDE" :
        dialog==EXPORT_LEVEL ? "EXPORTER NIVEAU (.lvl)" :
        dialog==EXPORT_BANK ? "EXPORTER MONDE (.lv0/1/2)" :
        dialog==OVERWRITE ? "REMPLACER CE FICHIER ?" :
        dialog==NEW_DOCUMENT ? "CREER UN MONDE VIDE ?" :
        dialog==QUIT ? "QUITTER SANS EXPORTER ?" : "REMPLACER LE DOCUMENT ?";
    label(title,96,64,20,ORANGE);
    int entry=dialog==IMPORT||dialog==EXPORT_LEVEL||dialog==EXPORT_BANK;
    if(entry) {
        label("Chemin du fichier : Ctrl V coller / Ctrl A remplacer",96,120,12,RAYWHITE);
        DrawRectangle(96,152,444,32,path_selected ? (Color){44,46,68,255} : background);
        BeginScissorMode(96,152,444,32);
        int width=MeasureText(path,14);
        label(path,104-(width>424 ? width-424 : 0),162,14,RAYWHITE);
        EndScissorMode();
        label(dialog==IMPORT ? "390 octets : niveau | 31200 octets : monde" :
              "Le dossier de destination doit deja exister.",96,208,12,muted);
    } else label("Les modifications non exportees seront remplacees.",96,152,12,RAYWHITE);
    /* Fit long file errors in the dialog without spilling into the canvas. */
    for(int line=0;line<4;line++) {
        size_t offset=(size_t)line*55;
        if(offset>=strlen(message)) break;
        char part[56]; snprintf(part,sizeof(part),"%.55s",message+offset);
        label(part,96,246+line*18,12,muted);
    }
    int yes=button((Rectangle){264,390,132,28},entry?"Valider":"Confirmer",1,1)||(input_enabled && IsKeyPressed(KEY_ENTER));
    int no=button((Rectangle){408,390,132,28},"Annuler",0,1)||(input_enabled && IsKeyPressed(KEY_ESCAPE));
    if(no) dialog=NONE;
    else if(yes) {
        if(dialog==QUIT) quit_app=1;
        else if(dialog==NEW_DOCUMENT) { doc_init(&doc); dialog=NONE; }
        else if(dialog==DISCARD_IMPORT) import_file();
        else if(dialog==OVERWRITE) export_file();
        else if(dialog==IMPORT) { if(doc_dirty(&doc)) dialog=DISCARD_IMPORT; else import_file(); }
        else { export_kind=dialog; if(FileExists(path)) dialog=OVERWRITE; else export_file(); }
    }
}
static void path_input(void) {
    int ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
    if(ctrl && IsKeyPressed(KEY_A)) path_selected=1;
    if(ctrl && IsKeyPressed(KEY_V)) {
        const char *clip=GetClipboardText();
        if(clip) {
            if(path_selected) path[0]=0;
            size_t used=strlen(path);
            snprintf(path+used,sizeof(path)-used,"%s",clip);
            path_selected=0;
        }
    }
    if(IsKeyPressed(KEY_BACKSPACE)||IsKeyPressedRepeat(KEY_BACKSPACE)) {
        size_t n=strlen(path);
        if(path_selected) path[0]=0;
        else if(n) { do { --n; } while(n && (path[n]&0xc0)==0x80); path[n]=0; }
        path_selected=0;
    }
    for(int c=GetCharPressed();c;c=GetCharPressed()) {
        if(c<32 || ctrl) continue;
        if(path_selected) path[0]=0;
        path_selected=0;
        int n; const char *encoded=CodepointToUTF8(c,&n);
        size_t used=strlen(path);
        if(used+(size_t)n<sizeof(path)) { memcpy(path+used,encoded,n); path[used+n]=0; }
    }
}
#ifdef __EMSCRIPTEN__
/* Browser file picker/download and public library call the same document model
 * as the desktop editor. No second JavaScript simulation or grid is maintained. */
EMSCRIPTEN_KEEPALIVE int bb_state(int field) {
    switch(field) {
    case 0: return doc_dirty(&doc);
    case 1: return doc.board.current;
    case 2: return doc_count(&doc);
    case 3: return playing;
    case 4: return world;
    case 5: return difficulty;
    case 6: return paused;
    case 7: return brush;
    case 8: return color;
    case 9: return game.state;
    default: return -1;
    }
}
EMSCRIPTEN_KEEPALIVE const char *bb_error(void) { return message; }
EMSCRIPTEN_KEEPALIVE int bb_import(const char *file,int selected_world) {
    if(!doc_import(&doc,file,message,sizeof(message))) return 0;
    if(selected_world>=0 && selected_world<3) world=selected_world;
    assets_select_world(&assets,world);
    playing=paused=0; accumulator=0; stroke=0; dialog=NONE;
    return 1;
}
EMSCRIPTEN_KEEPALIVE const char *bb_export(int bank) {
    static char name[64];
    unsigned char saved[ED_BANK_BYTES];
    /* Mode 2 produces bytes for play/share without marking the local drawing saved. */
    if(bank==2) memcpy(saved,doc.saved,sizeof(saved));
    if(bank) snprintf(name,sizeof(name),"/custom.lv%d",world);
    else snprintf(name,sizeof(name),"/level_%02d.lvl",doc.board.current+1);
    int ok=doc_export(&doc,name,bank!=0,message,sizeof(message));
    if(bank==2) memcpy(doc.saved,saved,sizeof(saved));
    if(!ok) return NULL;
    return name;
}
EMSCRIPTEN_KEEPALIVE void bb_options(int selected_world,int selected_difficulty) {
    if(selected_world>=0 && selected_world<3) { world=selected_world; assets_select_world(&assets,world); }
    if(selected_difficulty>=0 && selected_difficulty<3) difficulty=selected_difficulty;
}
EMSCRIPTEN_KEEPALIVE void bb_command(int command) {
    switch(command) {
    case 1: doc_init(&doc); playing=paused=0; break;
    case 2: if(playing) { playing=0; accumulator=0; } else start_test(); break;
    case 3: if(playing) paused=!paused; break;
    case 4: if(playing) start_test(); break;
    case 5: navigate(-1); break;
    case 6: navigate(1); break;
    case 7: append_level(); break;
    case 8: doc_undo(&doc); break;
    case 9: doc_redo(&doc); break;
    case 10: dialog=COMMANDS; return;
    }
    dialog=NONE; stroke=0;
}
#endif
static void update_frame(void) {
        SetWindowTitle(TextFormat("BrickBlaster - Editeur original | %02d/%02d%s | F11 importer / F12 exporter / Tab tester / Echap commandes",
                                 doc.board.current+1,doc_count(&doc),doc_dirty(&doc)?" *":""));
#ifndef __EMSCRIPTEN__
        if(WindowShouldClose()) { if(doc_dirty(&doc)) dialog=QUIT; else { quit_app=1; return; } }
#endif
        float scale=fminf((float)GetScreenWidth()/UI_W,(float)GetScreenHeight()/UI_H);
        float ox=(GetScreenWidth()-UI_W*scale)/2, oy=(GetScreenHeight()-UI_H*scale)/2;
        Vector2 m=GetMousePosition();
        mouse=(Vector2){(m.x-ox)/scale,(m.y-oy)/scale};
#ifdef __EMSCRIPTEN__
        input_enabled=EM_ASM_INT({ return window.BrickEditor.hasCanvasFocus() ? 1 : 0; });
#endif
        int closed_menu=input_enabled && dialog==COMMANDS && IsKeyPressed(KEY_ESCAPE);
        if(closed_menu) {
            dialog=NONE;
            /* Consume this frame so the editor does not reopen the menu. */
            stroke=0;
        } else if(input_enabled && (dialog==IMPORT||dialog==EXPORT_LEVEL||dialog==EXPORT_BANK)) path_input();
        if(dialog==NONE && !closed_menu && input_enabled) {
            if(playing) test_input(); else editor_input();
#ifndef __EMSCRIPTEN__
            if(!playing && IsFileDropped()) {
                FilePathList files=LoadDroppedFiles();
                if(files.count) { snprintf(path,sizeof(path),"%s",files.paths[0]);
                    if(doc_dirty(&doc)) dialog=DISCARD_IMPORT; else import_file(); }
                UnloadDroppedFiles(files);
            }
#endif
        }
        if(smoke && frame==5) { FrameInput fi={0}; fi.fire_pressed=1; game_update(&game,&fi); }
        if(playing) draw_frame_to_canvas(&renderer,&game); else draw_editor();
        BeginTextureMode(ui);
        draw_workspace();
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(ui.texture,(Rectangle){0,0,UI_W,-UI_H},
                       (Rectangle){ox,oy,UI_W*scale,UI_H*scale},(Vector2){0,0},0,WHITE);
        EndDrawing();
        /* Editing/overlays also execute wait_synchro in the original. */
        if(!playing || paused || dialog!=NONE || game.state==STATE_NEW_PLAY || game.state==STATE_GAME_OVER)
            asm_calc_random();
        if(smoke && ++frame==120) { TakeScreenshot("smoke-test.png"); playing=0; }
        if(smoke && frame==125) { TakeScreenshot("smoke-editor.png"); quit_app=1; return; }

}
int main(int argc, char **argv) {
    smoke=argc>1 && strcmp(argv[1],"--smoke")==0; frame=0;
    char initial[1024]="";
    if(argc>1 && !smoke) {
        snprintf(initial,sizeof(initial),"%s/%s",GetWorkingDirectory(),argv[1]);
        if(argv[1][0]=='/' || (strlen(argv[1])>1 && argv[1][1]==':')) snprintf(initial,sizeof(initial),"%s",argv[1]);
    }
#ifndef __EMSCRIPTEN__
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (smoke ? FLAG_WINDOW_HIDDEN : 0));
#endif
#ifdef __EMSCRIPTEN__
    ChangeDirectory("/");
#else
    ChangeDirectory(GetApplicationDirectory());
#endif
#ifdef __EMSCRIPTEN__
    /* Keep the original framebuffer fixed; CSS scales its whole 4:3 surface.
     * GLFW maps pointer coordinates from that CSS box into these 640x480 pixels. */
    InitWindow(UI_W,UI_H,"BrickBlaster - Editeur original");
#else
    InitWindow(UI_W*2,UI_H*2,"BrickBlaster - Editeur original");
#endif
#ifndef __EMSCRIPTEN__
    SetWindowMinSize(UI_W,UI_H);
#endif
    SetExitKey(KEY_NULL);
#ifndef __EMSCRIPTEN__
    SetTargetFPS(60);
#endif
    assets_load(&assets);
    i18n_set_language(LANG_FR);
    if(!smoke) { InitAudioDevice(); if(IsAudioDeviceReady()) audio_init(&sounds); }
    draw_init(&renderer,&assets);
    ui=LoadRenderTexture(UI_W,UI_H);
    doc_init(&doc);
    asm_random_reset(); /* MAIN.ASM: init_random, two startup warm-up calls. */
    if(*initial) { snprintf(path,sizeof(path),"%s",initial); import_file(); }
#ifdef __EMSCRIPTEN__
    bb_import("assets/levels/Blaster.lv0",0);
#endif
    if(smoke) {
        snprintf(path,sizeof(path),"assets/levels/Blaster.lv0");
        import_file();
        start_test();
    }
    puts("EDITOR_READY");
    fflush(stdout);
#ifdef __EMSCRIPTEN__
    EM_ASM({ Module.editorReady=true; window.BrickEditor.ready(); });
    emscripten_set_main_loop(update_frame,0,1);
#else
    while(!quit_app) update_frame();
#endif
    UnloadRenderTexture(ui);
    draw_shutdown(&renderer);
    assets_unload(&assets);
    if(IsAudioDeviceReady()) { audio_shutdown(&sounds); CloseAudioDevice(); }
    CloseWindow();
    return 0;
}
