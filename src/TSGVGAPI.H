/* TSGVGAPI.H: records and constants of the VGA Planets Interface (TSGVGAPI.DLL).
 *
 * The number in front of a member is its offset in bytes.  The names of the functions are the vendor's (the DLL
 * exports them), the names of records, fields, variables and constants are ours.
 */
#ifdef GCWINNT
#ifndef TSGVGAPI_H
#define TSGVGAPI_H

#define RACES     11                /* races in a game of VGA Planets */
#define PATHSIZ   60
#define DESCSIZ   320
#define NOTARACE  12                /* get_race(): no such race */

struct vpgame {                     /* one record of TSGVGAPI.DAT, 1116 bytes */
/* 0000 */ CHAR num;                /*   number of the game, from 1 */
/* 0001 */ CHAR gameop[UIDSIZ];     /*   who runs the game */
/* 001f */ CHAR userid[RACES][UIDSIZ];
/* 0169 */ CHAR datpath[PATHSIZ];   /*   directory of the game's data */
/* 01a5 */ CHAR exepath[PATHSIZ];   /*   directory of HOST.EXE */
/* 01e1 */ CHAR desc[DESCSIZ];
/* 0321 */ CHAR maxgam;             /*   games per player, 0: any; valid in the first record */
/* 0322 */ CHAR ngames;             /*   number of records; valid in the first record */
/* 0323 */ CHAR maxtrn;             /*   nobody may join after this turn */
/* 0324 */ CHAR rname[RACES][20];
/* 0400 */ SHORT turn;
/* 0402 */ SHORT played[RACES];     /*   turns played by each race */
/* 0418 */ SHORT flags;             /*   GF... */
/* 041a */ SHORT rflags[RACES];     /*   RF... */
/* 0430 */ SHORT lastrn[RACES];     /*   last turn of each race */
/* 0446 */ SHORT lasdat[RACES];     /*   last date each player was here */
};

/* vpgame.flags */
#define GFMULTI   0x0001            /* a player may have several races */
#define GFCOMP    0x0002            /* players may take over from the computer */
#define GFHIDE    0x0004            /* User-IDs are kept from the other players */
#define GFAPPR    0x0008            /* new players must be approved */
#define GFACTIV   0x0010            /* turns are being changed */
#define GFMON     0x0020            /* days on which the cleanup changes the turn */
#define GFTUE     0x0040
#define GFWED     0x0080
#define GFTHU     0x0100
#define GFFRI     0x0200
#define GFSAT     0x0400
#define GFSUN     0x0800
#define GFCHG     0x1000            /* the turn is being changed now */
#define GFFLY     0x2000            /* write CHANGE.BAT when all turns are in */
#define GFDEL     0x4000            /* deleted */

/* vpgame.rflags */
#define RFEMPTY   0x0001            /* never been played */
#define RFCOMP    0x0002            /* computer player */
#define RFRESGN   0x0004            /* resigned */
#define RFWAIT    0x0008            /* awaiting approval */
#define RFDOWN    0x0010            /* has the RST file of this turn */
#define RFUP      0x0020            /* has sent the TRN file of this turn */
#define RFPLAY    0x0040            /* active player */
#define RFUPING   0x0080            /* upload begun */
#define RFDNING   0x0100            /* download begun */
#define RFNONE    0x0200            /* race not in this game */
#define RFTAKEN   (RFPLAY|RFWAIT)
#define RFOPEN    (RFEMPTY|RFCOMP|RFRESGN)

struct vpuser {                     /* one per channel, 324 bytes */
/* 000 */ CHAR game;                /*   number of the current game, 0: none */
/* 001 */ CHAR buf[DESCSIZ];        /*   file name, description being edited */
/* 141 */ CHAR target;              /*   race the Sysop works on, or gets the mail */
/* 142 */ CHAR race;                /*   current race, from 1; 0: none */
/* 143 */ CHAR step;                /*   day being asked, addressee of the mail, READING */
};

#define READING   50                /* vpuser.step: the user manual is being shown */
#define TO_ALL    12                /* vpuser.step while mail is written; 1 to RACES: that race */
#define TO_GAMEOP 13

struct dpkgame {                    /* a game for the Windows client, 1264 bytes */
/* 0000 */ CHAR num;
/* 0001 */ CHAR gameop[UIDSIZ];
/* 001f */ CHAR userid[RACES][UIDSIZ];
/* 0169 */ CHAR datpath[PATHSIZ];
/* 01a5 */ CHAR exepath[PATHSIZ];
/* 01e1 */ CHAR desc[DESCSIZ];
/* 0321 */ CHAR limits[3];          /*   maxgam, ngames, maxtrn */
/* 0324 */ CHAR rname[RACES][20];
/* 0400 */ INT turn;
/* 0404 */ INT played[RACES];
/* 0430 */ INT flags;
/* 0434 */ INT rflags[RACES];
/* 0460 */ INT lastrn[RACES];
/* 048c */ CHAR lasdat[RACES][9];   /*   as text */
};

#define VDAMSG    ((struct message *)vdaptr)

/* In the order of the DLL's export table. */
VOID EXPORT cs_send_int(INT chan,CHAR *name,INT value);
VOID EXPORT set_pointer(INT chan);
VOID EXPORT init__tsgvgapi(VOID);
GBOOL EXPORT vprou(VOID);
INT EXPORT get_racenum(INT count);
INT EXPORT load_game(INT num,INT bynum);
INT EXPORT count_player(struct vpgame *g,INT mask);
SHORT EXPORT edtdun(SHORT rc);
SHORT EXPORT send_mail(SHORT rc);
INT EXPORT init_game(VOID);
INT EXPORT get_race(CHAR *name);
INT EXPORT vpdwn(INT code);
INT EXPORT vpupl(INT code);
INT EXPORT check_game(VOID);
SHORT EXPORT save_batch(SHORT rc);
INT EXPORT get_turn(struct vpgame *g);
INT EXPORT count_games(CHAR *who);
INT EXPORT find_race(VOID);
INT EXPORT chk_pturn(VOID);
INT EXPORT chk_reg(VOID);
GBOOL EXPORT logon(VOID);
INT EXPORT new_player(VOID);
VOID EXPORT vpclo(VOID);
INT EXPORT mainpmt(VOID);
VOID EXPORT sysoppmt(VOID);
VOID EXPORT list_races(VOID);
VOID EXPORT game_stats(VOID);
VOID EXPORT display_score(VOID);
VOID EXPORT list_games(VOID);
VOID EXPORT set_flag(INT flag,INT race);
VOID EXPORT vp_prompt(VOID);
VOID EXPORT save_game(INT quick);
VOID EXPORT vpclean(VOID);
VOID EXPORT update_date(VOID);
VOID EXPORT chk_turn(VOID);
VOID EXPORT check_batch(INT num);
VOID EXPORT del_player(CHAR *who);
VOID EXPORT update_turn(INT g);
VOID EXPORT change_race(VOID);
VOID EXPORT vpcyc(VOID);
VOID EXPORT show_info(VOID);
VOID EXPORT cs_read(INT direction,struct saunam *dpknam);
VOID EXPORT cs_write(struct saunam *dpknam,USHORT length,VOID *value);
VOID EXPORT cs_xdone(VOID);
VOID EXPORT cs_abort(VOID);
VOID EXPORT cs_send_info(INT chan,CHAR *name);
VOID EXPORT cs_send_command(INT chan,CHAR *name);
VOID EXPORT cs_send_game(INT chan,CHAR *name);
VOID EXPORT cs_send_player(INT chan,CHAR *name);
VOID EXPORT poll_mail(VOID);
VOID log_error(CHAR *text);
CHAR *cut_text(CHAR *text,INT start,INT length);
INT count_active(VOID);

#endif
#else
#ifndef TSGVGAPI_H
#define TSGVGAPI_H

#define RACES     11                /* races in a game of VGA Planets */
#define PATHSIZ   60
#define DESCSIZ   320
#define NOTARACE  12                /* get_race(): no such race */

struct vpgame {                     /* one record of TSGVGAPI.DAT, 1116 bytes */
/* 0000 */ CHAR num;                /*   number of the game, from 1 */
/* 0001 */ CHAR gameop[UIDSIZ];     /*   who runs the game */
/* 001f */ CHAR userid[RACES][UIDSIZ];
/* 0169 */ CHAR datpath[PATHSIZ];   /*   directory of the game's data */
/* 01a5 */ CHAR exepath[PATHSIZ];   /*   directory of HOST.EXE */
/* 01e1 */ CHAR desc[DESCSIZ];
/* 0321 */ CHAR maxgam;             /*   games per player, 0: any; valid in the first record */
/* 0322 */ CHAR ngames;             /*   number of records; valid in the first record */
/* 0323 */ CHAR maxtrn;             /*   nobody may join after this turn */
/* 0324 */ CHAR rname[RACES][20];
/* 0400 */ SHORT turn;
/* 0402 */ SHORT played[RACES];     /*   turns played by each race */
/* 0418 */ SHORT flags;             /*   GF... */
/* 041a */ SHORT rflags[RACES];     /*   RF... */
/* 0430 */ SHORT lastrn[RACES];     /*   last turn of each race */
/* 0446 */ SHORT lasdat[RACES];     /*   last date each player was here */
};

/* vpgame.flags */
#define GFMULTI   0x0001            /* a player may have several races */
#define GFCOMP    0x0002            /* players may take over from the computer */
#define GFHIDE    0x0004            /* User-IDs are kept from the other players */
#define GFAPPR    0x0008            /* new players must be approved */
#define GFACTIV   0x0010            /* turns are being changed */
#define GFMON     0x0020            /* days on which the cleanup changes the turn */
#define GFTUE     0x0040
#define GFWED     0x0080
#define GFTHU     0x0100
#define GFFRI     0x0200
#define GFSAT     0x0400
#define GFSUN     0x0800
#define GFCHG     0x1000            /* the turn is being changed now */
#define GFFLY     0x2000            /* write CHANGE.BAT when all turns are in */
#define GFDEL     0x4000            /* deleted */

/* vpgame.rflags */
#define RFEMPTY   0x0001            /* never been played */
#define RFCOMP    0x0002            /* computer player */
#define RFRESGN   0x0004            /* resigned */
#define RFWAIT    0x0008            /* awaiting approval */
#define RFDOWN    0x0010            /* has the RST file of this turn */
#define RFUP      0x0020            /* has sent the TRN file of this turn */
#define RFPLAY    0x0040            /* active player */
#define RFUPING   0x0080            /* upload begun */
#define RFDNING   0x0100            /* download begun */
#define RFNONE    0x0200            /* race not in this game */
#define RFTAKEN   (RFPLAY|RFWAIT)
#define RFOPEN    (RFEMPTY|RFCOMP|RFRESGN)

struct vpuser {                     /* one per channel, 324 bytes */
/* 000 */ CHAR game;                /*   number of the current game, 0: none */
/* 001 */ CHAR buf[DESCSIZ];        /*   file name, description being edited */
/* 141 */ CHAR target;              /*   race the Sysop works on, or gets the mail */
/* 142 */ CHAR race;                /*   current race, from 1; 0: none */
/* 143 */ CHAR step;                /*   day being asked, addressee of the mail, READING */
};

#define READING   50                /* vpuser.step: the user manual is being shown */
#define TO_ALL    12                /* vpuser.step while mail is written; 1 to RACES: that race */
#define TO_GAMEOP 13

struct dpkgame {                    /* a game for the Windows client, 1193 bytes */
/* 0000 */ CHAR num;
/* 0001 */ CHAR gameop[UIDSIZ];
/* 001f */ CHAR userid[RACES][UIDSIZ];
/* 0169 */ CHAR datpath[PATHSIZ];
/* 01a5 */ CHAR exepath[PATHSIZ];
/* 01e1 */ CHAR desc[DESCSIZ];
/* 0321 */ CHAR limits[3];          /*   maxgam, ngames, maxtrn */
/* 0324 */ CHAR rname[RACES][20];
/* 0400 */ SHORT turn;
/* 0402 */ SHORT played[RACES];
/* 0418 */ SHORT flags;
/* 041a */ SHORT rflags[RACES];
/* 0430 */ SHORT lastrn[RACES];
/* 0446 */ CHAR lasdat[RACES][9];   /*   as text */
};

#define VDAMSG    ((struct message *)vdaptr)

/* In the order of the DLL's export table. */
VOID EXPORT cs_send_int(INT chan,CHAR *name,INT value);
VOID EXPORT set_pointer(INT chan);
VOID EXPORT init__tsgvgapi(VOID);
GBOOL EXPORT vprou(VOID);
INT EXPORT get_racenum(INT count);
INT EXPORT load_game(INT num,INT bynum);
INT EXPORT count_player(struct vpgame *g,INT mask);
SHORT EXPORT edtdun(SHORT rc);
SHORT EXPORT send_mail(SHORT rc);
INT EXPORT init_game(VOID);
INT EXPORT get_race(CHAR *name);
INT EXPORT vpdwn(INT code);
INT EXPORT vpupl(INT code);
INT EXPORT check_game(VOID);
SHORT EXPORT save_batch(SHORT rc);
INT EXPORT get_turn(struct vpgame *g);
INT EXPORT count_games(CHAR *who);
INT EXPORT find_race(VOID);
INT EXPORT chk_pturn(VOID);
INT EXPORT chk_reg(VOID);
GBOOL EXPORT logon(VOID);
INT EXPORT new_player(VOID);
VOID EXPORT vpclo(VOID);
INT EXPORT mainpmt(VOID);
VOID EXPORT sysoppmt(VOID);
VOID EXPORT list_races(VOID);
VOID EXPORT game_stats(VOID);
VOID EXPORT display_score(VOID);
VOID EXPORT list_games(VOID);
VOID EXPORT set_flag(INT flag,INT race);
VOID EXPORT vp_prompt(VOID);
VOID EXPORT save_game(INT quick);
VOID EXPORT vpclean(VOID);
VOID EXPORT update_date(VOID);
VOID EXPORT chk_turn(VOID);
VOID EXPORT check_batch(INT num);
VOID EXPORT del_player(CHAR *who);
VOID EXPORT update_turn(INT g);
VOID EXPORT change_race(VOID);
VOID EXPORT vpcyc(VOID);
VOID EXPORT show_info(VOID);
VOID EXPORT cs_read(INT direction,struct saunam *dpknam);
VOID EXPORT cs_write(struct saunam *dpknam,USHORT length,VOID *value);
VOID EXPORT cs_xdone(VOID);
VOID EXPORT cs_abort(VOID);
VOID EXPORT cs_send_info(INT chan,CHAR *name);
VOID EXPORT cs_send_command(INT chan,CHAR *name);
VOID EXPORT cs_send_game(INT chan,CHAR *name);
VOID EXPORT cs_send_player(INT chan,CHAR *name);
VOID EXPORT poll_mail(VOID);
VOID log_error(CHAR *text);
CHAR *cut_text(CHAR *text,INT start,INT length);
INT count_active(VOID);

#endif
#endif
