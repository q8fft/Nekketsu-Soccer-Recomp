/* settings.h - the window of the program with only the original game (settings.c, settings.rc). */
#define TITLE L"Nekketsu Soccer Recomp"
#define ID_WINDOW 100
#define ID_PLAY 101
#define ID_GO_ON 102
#define ID_RESET 103
#define ID_SHAPE 110                    /* the lists, one after another */
#define ID_FULL 111
#define ID_PLAYER 112
#define ID_SOURCE 113
#define ID_SMOOTH 120                   /* the three checks, one after another */
#define ID_PACE 121
#define ID_SPRITES 122
#define ID_VOLUME 130
#define ID_PERCENT 131
#define ID_PREPARING 132
#define ID_KEYS 140                     /* eight each */
#define ID_PADS 150
#ifndef RC_INVOKED
void settings_window(void);             /* until it is closed */
BOOL game_prepared(void);               /* launcher.c: compiled for this computer */
#endif
