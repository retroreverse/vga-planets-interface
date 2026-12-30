/* TSGVGAPI.C: VGA Planets Interface for Worldgroup, by Chris DiGiacomo (The Sourcerors Guild), 1997.
 *
 * Lets a BBS host games of VGA Planets: players join a race, fetch their RST file, send their TRN file and mail
 * each other; the batch files that change the turns are written for the BBS's cleanup.
 */
#include "gcomm.h"
#include "brkthu.h"
#include "majorbbs.h"
#include "filexfer.h"
#include "ftg.h"
#include "ftf.h"
#include "gme.h"
#include "gcspsrv.h"
#include "tsgvgapi.h"
#include "vpmsg.h"

CHAR *daynam[7]={"Sunday ","Monday ","Tuesday ","Wednesday ","Thrusday ","Friday ","Saturday "};

struct module vpmodule={            /* module interface block */
     "",
     logon,                         /*   user logon supplemental routine */
     vprou,                         /*   input routine if selected */
     vpcyc,                         /*   status-input routine if selected */
     NULL,                          /*   "injoth" routine for this module */
     NULL,                          /*   user logoff supplemental routine */
     NULL,                          /*   hangup (lost carrier) routine */
     vpclean,                       /*   midnight cleanup routine */
     del_player,                    /*   delete-account routine */
     vpclo                          /*   finish-up (sys shutdown) routine */
};

struct agent vpagent={              /* client/server agent */
     "TSGVGAPI",
     cs_read,
     cs_write,
     cs_xdone,
     cs_abort
};

INT vpstate;                        /* module's state number */
INT substt;                         /* substate: the number of the message that asks */
INT nfree;                          /* spare records in games[] */
INT ngames;                         /* records in games[] and in the file */
INT dwncrd;                         /* credits for a download */
INT upcrd;                          /* credits for an upload */
HMCVFILE vpmb;
FILE *datfp;                        /* TSGVGAPI.DAT, always open */
FILE *tmpfp;
FILE *docfp;                        /* the user manual being shown */
FILE *batfp;
struct vpgame *gp;                  /* current game */
struct vpgame *games;
struct vpuser *pl;                  /* current user */
struct vpuser *players;
#ifdef GCWINNT
CHAR expdat[1636];                  /* date a demo code expires; also lines of the error log */
#else
CHAR expdat[618];                   /* date a demo code expires; also lines of the error log */
#endif
                                    /*   (size inferred from the next variable) */
CHAR *mailbuf;                      /* text being edited, of the current user */
CHAR *mailbufs;

VOID EXPORT
init__tsgvgapi(VOID)
{
     INT i,turn;
     struct vpgame rec;

     stzcpy(vpmodule.descrp,gmdnam("TSGVGAPI.MDF"),MNMSIZ);
     vpstate=register_module(&vpmodule);
     register_agent(&vpagent);
     vpmb=opnmsg("tsgvgapi.mcv");
     dwncrd=numopt(DWNCRD,-32767,32767);
     upcrd=numopt(UPCRD,-32767,32767);
     if ((datfp=fopen("tsgvgapi.dat","rb+")) == NULL) {
          datfp=fopen("tsgvgapi.dat","wb+");
          ngames=0;
     }
     else {
          if (filelength(fileno(datfp))/sizeof(struct vpgame) >= 1) {
               fread(&rec,sizeof(struct vpgame),1,datfp);
               ngames=rec.ngames;
          }
          else {
               ngames=0;
          }
     }
     nfree=ngames+1;
     games=(struct vpgame *)alczer((ngames+1)*sizeof(struct vpgame));
     players=(struct vpuser *)alczer(nterms*sizeof(struct vpuser));
     dclvda(sizeof(struct message));
     fseek(datfp,0L,SEEK_SET);
     for (i=0 ; i < ngames ; i++) {
          fread(&games[i],sizeof(struct vpgame),1,datfp);
          nfree--;
          pl=players;
          if ((turn=get_turn(&games[i])) != games[i].turn && !(games[i].flags&GFCHG)) {
               update_turn(i);
               games[i].turn=turn;
          }
     }
     check_batch(0);
     if (chk_reg() == 0) {
          shocst("VGA Planets Interface 3.3","VGA Planets Interface #%s",bturno);
     }
     else if (chk_reg() > 0) {
          shocst("VGA Planets Interface 3.3","VGA Planets Interface expires on %s",expdat);
     }
     else {
          shocst("VGA Planets Interface 3.3","VGA Planets Interface Invalid Authorization Code!");
     }
     mailbufs=alczer(txtlen()*nterms);
     rtkick(600,chk_turn);
}

GBOOL EXPORT
vprou(VOID)                         /* input from a user in the module */
{
     INT i,ok;
     CHAR path[80];

     setmbk(vpmb);
     substt=usrptr->substt;
     set_pointer(usrnum);
     margv[0][0]=toupper(margv[0][0]);
     switch (substt) {
     case 0:
          if (chk_reg() < 0 && usrnum != nterms-1) {
               prfmsg(BADCOD);
               outprf(usrnum);
               return(0);
          }
          if (chk_reg() < 0 && usrnum == nterms-1) {
               prfmsg(DEMMODE);
               outprf(usrnum);
          }
          if (hasmkey(VPENTKY)) {
               substt=VPMAIN;
               memset(pl,0,sizeof(struct vpuser));
               if (ngames <= 0 || (ngames == 1 && (games->flags&GFDEL || games->num == 0))) {
                    if (hasmkey(VPHLPKY)) {
                         memset(gp,0,sizeof(struct vpgame));
                         substt=VPINIT;
                         vp_prompt();
                    }
                    else {
                         prfmsg(NOGAMES);
                         outprf(usrnum);
                         return(0);
                    }
               }
               else {
                    if ((pl->game=find_race()) == 0) {
                         return(0);
                    }
                    load_game(pl->game-1,0);
                    pl->race=get_racenum(0);
                    update_date();
                    if (new_player()) {
                         vp_prompt();
                    }
                    else {
                         show_info();
                    }
               }
          }
          else {
               prfmsg(NOENT);
               outprf(usrnum);
               return(0);
          }
          break;
     case DAYS:
          if (sameas(margv[0],"X")) {
               substt=VPINIT;
               vp_prompt();
          }
          else {
               ok=0;
               if (margv[0][0] == 'Y') {
                    ok=1;
               }
               else if (margv[0][0] == 'N') {
                    ok=2;
               }
               i=0;
               switch (pl->step) {
               case 0:
                    if (ok == 1) {
                         gp->flags|=GFSUN;
                    }
                    else if (ok == 2) {
                         gp->flags&=~GFSUN;
                    }
                    if (gp->flags&GFMON) {
                         i=1;
                    }
                    break;
               case 1:
                    if (ok == 1) {
                         gp->flags|=GFMON;
                    }
                    else if (ok == 2) {
                         gp->flags&=~GFMON;
                    }
                    if (gp->flags&GFTUE) {
                         i=1;
                    }
                    break;
               case 2:
                    if (ok == 1) {
                         gp->flags|=GFTUE;
                    }
                    else if (ok == 2) {
                         gp->flags&=~GFTUE;
                    }
                    if (gp->flags&GFWED) {
                         i=1;
                    }
                    break;
               case 3:
                    if (ok == 1) {
                         gp->flags|=GFWED;
                    }
                    else if (ok == 2) {
                         gp->flags&=~GFWED;
                    }
                    if (gp->flags&GFTHU) {
                         i=1;
                    }
                    break;
               case 4:
                    if (ok == 1) {
                         gp->flags|=GFTHU;
                    }
                    else if (ok == 2) {
                         gp->flags&=~GFTHU;
                    }
                    if (gp->flags&GFFRI) {
                         i=1;
                    }
                    break;
               case 5:
                    if (ok == 1) {
                         gp->flags|=GFFRI;
                    }
                    else if (ok == 2) {
                         gp->flags&=~GFFRI;
                    }
                    if (gp->flags&GFSAT) {
                         i=1;
                    }
                    break;
               case 6:
                    if (ok == 1) {
                         gp->flags|=GFSAT;
                    }
                    else if (ok == 2) {
                         gp->flags&=~GFSAT;
                    }
                    break;
               }
               pl->step++;
               if (pl->step == 7) {
                    substt=VPINIT;
                    vp_prompt();
               }
               else {
                    if (i == 1) {
                         prfmsg(DAY,daynam[pl->step],"YES");
                    }
                    else {
                         prfmsg(DAY,daynam[pl->step],"NO");
                    }
                    outprf(usrnum);
               }
          }
          break;
     case DODOWN:
          if (sameas(margv[0],"X")) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (ftgnew() >= 1) {
               i=atoi(margv[0]);
               ok=1;
               switch (i) {
               case 2:
                    stzcpy(ftgptr->tagspc,"VGAP.ZIP",TSLENG);
                    break;
               case 4:
                    stzcpy(ftgptr->tagspc,"VGADOC.ZIP",TSLENG);
                    break;
               case 3:
                    stzcpy(ftgptr->tagspc,"DATA.ZIP",TSLENG);
                    break;
               case 1:
                    if (pl->race > 0) {
                         if (gp->rflags[pl->race-1]&RFPLAY) {
                              if (tstcrd(dwncrd)) {
                                   sprintf(pl->buf,"PLAYER%d.RST",pl->race);
                                   stzcpy(ftgptr->tagspc,pl->buf,TSLENG);
                                   gp->rflags[pl->race-1]|=RFDNING;
                              }
                              else {
                                   prfmsg(NDWNCRD,dwncrd);
                                   prfmsg(substt);
                                   outprf(usrnum);
                                   ok=0;
                              }
                         }
                         else {
                              prfmsg(NOTACT);
                              prfmsg(substt);
                              outprf(usrnum);
                              ok=0;
                         }
                    }
                    else {
                         prfmsg(NOTAPLY);
                         prfmsg(substt);
                         outprf(usrnum);
                         ok=0;
                    }
                    break;
               default:
                    prfmsg(substt);
                    outprf(usrnum);
                    ok=0;
                    break;
               }
               if (ok == 1) {
                    ftgptr->tshndl=vpdwn;
                    ftgsbm("?");
                    outprf(usrnum);
                    return(1);
               }
          }
          else {
               ftgsbm("");
               outprf(usrnum);
          }
          break;
     case DOUPLOAD:
          if (sameas(margv[0],"X")) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (ftgnew() >= 1) {
               i=atoi(margv[0]);
               ok=1;
               switch (i) {
               case 1:
                    if (pl->race > 0) {
                         if (gp->rflags[pl->race-1]&RFPLAY) {
                              if (tstcrd(upcrd)) {
                                   sprintf(pl->buf,"PLAYER%d.TRN",pl->race);
                                   gp->rflags[pl->race-1]|=RFUPING;
                              }
                              else {
                                   prfmsg(NUPCRD,upcrd);
                                   prfmsg(substt);
                                   outprf(usrnum);
                                   ok=0;
                              }
                         }
                         else {
                              prfmsg(NOTACT);
                              prfmsg(substt);
                              outprf(usrnum);
                              ok=0;
                         }
                    }
                    else {
                         prfmsg(NOTAPLY);
                         prfmsg(substt);
                         outprf(usrnum);
                         ok=0;
                    }
                    break;
               case 2:
                    if (hasmkey(VPHLPKY)) {
                         strcpy(pl->buf,"DATA.ZIP");
                    }
                    else {
                         prfmsg(NOACCES);
                         prfmsg(substt);
                         outprf(usrnum);
                         ok=0;
                    }
                    break;
               case 3:
                    if (hasmkey(VPHLPKY)) {
                         strcpy(pl->buf,"VGAP.ZIP");
                    }
                    else {
                         prfmsg(NOACCES);
                         prfmsg(substt);
                         outprf(usrnum);
                         ok=0;
                    }
                    break;
               case 4:
                    if (hasmkey(VPHLPKY)) {
                         strcpy(pl->buf,"VGADOC.ZIP");
                    }
                    else {
                         prfmsg(NOACCES);
                         prfmsg(substt);
                         outprf(usrnum);
                         ok=0;
                    }
                    break;
               default:
                    prfmsg(substt);
                    outprf(usrnum);
                    ok=0;
                    break;
               }
               if (ok == 1) {
                    fileup(pl->buf,"?",vpupl);
                    outprf(usrnum);
                    return(1);
               }
          }
          else {
               ftgsbm("");
               outprf(usrnum);
          }
          break;
     case VPMAIN:
          if (sameas("X",margv[0])) {
               substt=VPEXIT;
          }
          else {
               mainpmt();
          }
          break;
     case VPINIT:
          if (sameas("X",margv[0])) {
               if (check_game()) {
                    save_game(0);
                    if (ngames > 0) {
                         substt=VPMAIN;
                         vp_prompt();
                    }
                    else {
                         substt=VPEXIT;
                    }
               }
               else {
                    prfmsg(BADGAM);
                    sysoppmt();
               }
          }
          else if (sameas("Q",margv[0])) {
               if (ngames <= 0 || (ngames == 1 && games->num == 0)) {
                    substt=VPEXIT;
               }
               else if ((pl->game=find_race()) == 0) {
                    substt=VPEXIT;
               }
               else {
                    load_game(pl->game-1,0);
                    pl->race=get_racenum(0);
                    substt=VPMAIN;
                    vp_prompt();
               }
          }
          else {
               sysoppmt();
          }
          break;
     case SWITCH:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               list_games();
               prfmsg(substt);
               outprf(usrnum);
          }
          else {
               i=atoi(margv[0]);
               if (i > 0 && i <= ngames) {
                    if (games[i-1].flags&GFCHG) {
                         prfmsg(TURNCHG,i);
                         prfmsg(substt);
                         outprf(usrnum);
                    }
                    else if (games[i-1].flags&GFDEL || games[i-1].num == 0) {
                         prfmsg(INVGAM,i);
                         prfmsg(substt);
                         outprf(usrnum);
                    }
                    else if (load_game(i,1)) {
                         pl->race=get_racenum(0);
                         update_date();
                         substt=VPMAIN;
                         prfmsg(VPSTOP);
                         outprf(usrnum);
                    }
                    else {
                         prfmsg(INVGAM,i);
                         prfmsg(substt);
                         outprf(usrnum);
                    }
               }
               else {
                    prfmsg(INVGAM,i);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case SENDM:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               game_stats();
               prfmsg(substt);
               outprf(usrnum);
          }
          else if (pl->race > 0 || sameas(gp->gameop,usaptr->userid) || hasmkey(VPHLPKY)) {
               rstrin();
               if (sameas(margv[0],"All")) {
                    pl->step=TO_ALL;
                    memset(vdaptr,0,sizeof(struct message));
                    memset(mailbuf,0,txtlen());
                    bgnedt(txtlen(),mailbuf,0,NULL,send_mail,ED_FIXTOP);
               }
               else if (sameas(margv[0],"Gameop")) {
                    pl->step=TO_GAMEOP;
                    memset(vdaptr,0,sizeof(struct message));
                    memset(mailbuf,0,txtlen());
                    bgnedt(txtlen(),mailbuf,0,NULL,send_mail,ED_FIXTOP);
               }
               else {
                    i=get_race(margv[0]);
                    if (pl->race-1 == i) {
                         prfmsg(MAILS);
                         prfmsg(substt);
                         outprf(usrnum);
                    }
                    else if (i >= 0 && i < RACES) {
                         if (gp->rflags[i]&RFPLAY || gp->rflags[i]&RFWAIT) {
                              if (sameas(usaptr->userid,gp->userid[i])) {
                                   prfmsg(MAILS);
                                   prfmsg(substt);
                                   outprf(usrnum);
                              }
                              else {
                                   pl->step=i+1;
                                   memset(vdaptr,0,sizeof(struct message));
                                   memset(mailbuf,0,txtlen());
                                   bgnedt(txtlen(),mailbuf,0,NULL,send_mail,ED_FIXTOP);
                              }
                         }
                         else {
                              prfmsg(NOPLAY);
                              prfmsg(substt);
                              outprf(usrnum);
                         }
                    }
                    else {
                         prfmsg(INVRACE);
                         prfmsg(substt);
                         outprf(usrnum);
                    }
               }
          }
          else {
               prfmsg(NOTAPLY);
               prfmsg(substt);
               outprf(usrnum);
          }
          break;
     case JOIN:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               list_races();
               prfmsg(substt);
               outprf(usrnum);
          }
          else {
               rstrin();
               i=get_race(margv[0]);
               ok=0;
               if (i >= 0 && i < RACES) {
                    switch (gp->rflags[i]) {
                    case RFCOMP:
                         if (gp->flags&GFCOMP) {
                              ok=1;
                         }
                         else {
                              prfmsg(COMPLY);
                              prfmsg(substt);
                              outprf(usrnum);
                         }
                         break;
                    case RFNONE:
                         prfmsg(NOTVPLY);
                         prfmsg(substt);
                         outprf(usrnum);
                         break;
                    case RFWAIT:
                    case RFPLAY:
                         if (gp->flags&GFHIDE) {
                              prfmsg(USRPLY,"Another user");
                              prfmsg(substt);
                              outprf(usrnum);
                         }
                         else {
                              prfmsg(USRPLY,gp->userid[i]);
                              prfmsg(substt);
                              outprf(usrnum);
                         }
                         break;
                    default:
                         ok=1;
                         break;
                    }
                    if (ok == 1) {
                         if (strlen(gp->userid[i]) > 4 || gp->rflags[i]&RFPLAY || gp->rflags[i]&RFWAIT) {
                              if (gp->flags&GFHIDE) {
                                   prfmsg(USRPLY,"Another user");
                                   prfmsg(substt);
                                   outprf(usrnum);
                              }
                              else {
                                   prfmsg(USRPLY,gp->userid[i]);
                                   prfmsg(substt);
                                   outprf(usrnum);
                              }
                         }
                         else {
                              prfmsg(JGAME,gp->rname[i],gp->num);
                              strcpy(gp->userid[i],usaptr->userid);
                              if (gp->flags&GFAPPR) {
                                   set_flag(RFWAIT,i);
                                   prfmsg(APROVEM);
                              }
                              else {
                                   set_flag(RFPLAY,i);
                              }
                              if (ynopt(VPSNGUP)) {
                                   shocst("VGA Planets Interface Sign-Up","VGAP: User:%s Game:%d Race:%s",
                                          gp->userid[i],gp->num,gp->rname[i]);
                              }
                              substt=VPMAIN;
                              prfmsg(VPSTOP);
                              pl->race=get_racenum(0);
                              outprf(usrnum);
                         }
                    }
               }
               else {
                    prfmsg(INVRACE);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case CHANGE:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               change_race();
               prfmsg(substt);
               outprf(usrnum);
          }
          else {
               rstrin();
               i=get_race(margv[0]);
               if (i >= 0 && i < RACES) {
                    if (sameas(usaptr->userid,gp->userid[i])) {
                         pl->race=i+1;
                         prfmsg(CHANGED,gp->rname[pl->race-1]);
                         substt=VPMAIN;
                         vp_prompt();
                    }
                    else {
                         prfmsg(NOTRACE,gp->rname[i+1]);
                         prfmsg(substt);
                         outprf(usrnum);
                    }
               }
               else {
                    prfmsg(INVRACE);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case SETCOMP:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               game_stats();
               prfmsg(substt);
               outprf(usrnum);
          }
          else {
               rstrin();
               i=get_race(margv[0]);
               ok=0;
               if (i >= 0 && i < RACES) {
                    switch (gp->rflags[i]) {
                    case RFCOMP:
                         prfmsg(COMPLY);
                         prfmsg(substt);
                         outprf(usrnum);
                         break;
                    case RFNONE:
                         prfmsg(NOTVPLY);
                         prfmsg(substt);
                         outprf(usrnum);
                         break;
                    case RFWAIT:
                    case RFPLAY:
                         if (gp->flags&GFHIDE) {
                              prfmsg(USRPLY,"Another user");
                              prfmsg(substt);
                              outprf(usrnum);
                         }
                         else {
                              prfmsg(USRPLY,gp->userid[i]);
                              prfmsg(substt);
                              outprf(usrnum);
                         }
                         break;
                    default:
                         ok=1;
                         break;
                    }
                    if (ok == 1) {
                         prfmsg(COMPACT,gp->num,gp->rname[i]);
                         set_flag(RFCOMP,i);
                         substt=VPMAIN;
                         prfmsg(VPSTOP);
                         outprf(usrnum);
                    }
               }
               else {
                    prfmsg(INVRACE);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case APPPLY:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               list_races();
               prfmsg(substt);
               outprf(usrnum);
          }
          else {
               rstrin();
               i=get_race(margv[0]);
               if (i >= 0 && i < RACES) {
                    if (gp->rflags[i]&RFWAIT) {
                         set_flag(RFPLAY,i);
                         substt=VPMAIN;
                         prfmsg(VPSTOP);
                         outprf(usrnum);
                         if (onsys(gp->userid[i])) {
                              prfmlt(VPAPROV,gp->num);
                              injoth();
                         }
                    }
                    else {
                         prfmsg(NOAPP,i+1);
                         prfmsg(substt);
                         outprf(usrnum);
                    }
               }
               else {
                    prfmsg(INVRACE);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case REMOVE:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               list_races();
               prfmsg(substt);
               outprf(usrnum);
          }
          else {
               rstrin();
               i=get_race(margv[0]);
               if (i >= 0 && i < RACES) {
                    prfmsg(REMOVED,gp->rname[i]);
                    strcpy(gp->userid[i]," ");
                    set_flag(RFEMPTY,i);
                    substt=VPMAIN;
                    prfmsg(VPSTOP);
                    outprf(usrnum);
               }
               else {
                    prfmsg(INVRACE);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case SETDPATH:
          if (sameas("X",margv[0])) {
               substt=VPINIT;
               vp_prompt();
          }
          else if (inplen <= PATHSIZ && margc >= 1 && inplen > 1) {
               rstrin();
               strupr(margv[0]);
               i=strlen(margv[0]);
               if (margv[0][i-1] != '\\') {
                    margv[0][i]='\\';
                    margv[0][i+1]='\0';
               }
               strcpy(path,margv[0]);
               strcat(path,"SCORE.LOG");
               if (access(path,0) == 0) {
                    strcpy(gp->datpath,margv[0]);
                    substt=VPINIT;
                    vp_prompt();
               }
               else {
                    prfmsg(WRPATH);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          else {
               prfmsg(BADPATH);
               prfmsg(substt);
               outprf(usrnum);
          }
          break;
     case SETGPATH:
          if (sameas("X",margv[0])) {
               substt=VPINIT;
               vp_prompt();
          }
          else if (inplen <= PATHSIZ && margc >= 1 && inplen > 1) {
               rstrin();
               strupr(margv[0]);
               i=strlen(margv[0]);
               if (margv[0][i-1] != '\\') {
                    margv[0][i]='\\';
                    margv[0][i+1]='\0';
               }
               strcpy(path,margv[0]);
               strcat(path,"HOST.EXE");
               if (access(path,0) == 0) {
                    strcpy(gp->exepath,margv[0]);
                    substt=VPINIT;
                    vp_prompt();
               }
               else {
                    prfmsg(WRPATH);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          else {
               prfmsg(BADPATH);
               prfmsg(substt);
               outprf(usrnum);
          }
          break;
     case GAMEOP:
          if (sameas("X",margv[0])) {
               substt=VPINIT;
               vp_prompt();
          }
          else {
               rstrin();
               if ((i=hdluid(margv[0])) == 0) {
                    strcpy(gp->gameop,uidxrf.userid);
                    prfmsg(GOTOP,gp->gameop,gp->num);
                    substt=VPINIT;
                    vp_prompt();
               }
               else {
                    setmbk(vpmb);
                    usrptr->state=vpstate;
                    if (i == -1) {
                         prfmsg(GAMEOP);
                         usrptr->substt=GAMEOP;
                    }
                    outprf(usrnum);
               }
          }
          break;
     case SETPLY1:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else if (sameas("?",margv[0])) {
               list_races();
               prfmsg(substt);
               outprf(usrnum);
          }
          else {
               rstrin();
               i=get_race(margv[0]);
               if (i >= 0 && i < RACES) {
                    pl->target=i;
                    substt=SETPLY;
                    prfmsg(SETPLY,gp->rname[pl->target]);
                    outprf(usrnum);
               }
               else {
                    prfmsg(INVRACE);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case SETPLY:
          if (sameas("X",margv[0])) {
               substt=VPMAIN;
               vp_prompt();
          }
          else {
               rstrin();
               if (hdluid(margv[0]) == 0) {
                    stzcpy(gp->userid[pl->target],uidxrf.userid,UIDSIZ);
                    prfmsg(SETPLY2,gp->rname[pl->target],gp->userid[pl->target]);
                    set_flag(RFPLAY,pl->target);
                    if (ynopt(VPSNGUP)) {
                         shocst("VGA Planets Interface GameOp Set","VGAP: User:%s Game:%d Race:%s",
                                gp->userid[pl->target],gp->num,gp->rname[pl->target]);
                    }
                    substt=VPMAIN;
                    vp_prompt();
               }
               else {
                    clrxrf();
                    clrprf();
                    setmbk(vpmb);
                    usrptr->state=vpstate;
                    usrptr->substt=SETPLY;
                    prfmsg(NOUSER,margv[0]);
                    prfmsg(substt,gp->rname[pl->target]);
                    outprf(usrnum);
               }
          }
          break;
     case SETNUM:
          if (sameas("X",margv[0])) {
               substt=VPINIT;
               vp_prompt();
          }
          else {
               i=atoi(margv[0]);
               if (i >= 0 && i <= 200) {
                    games->maxgam=i;
                    substt=VPINIT;
                    vp_prompt();
               }
               else {
                    prfmsg(BADNUM,0,200);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     case SETTRN:
          if (sameas("X",margv[0])) {
               substt=VPINIT;
               vp_prompt();
          }
          else {
               i=atoi(margv[0]);
               if (i >= 0 && i <= 200) {
                    gp->maxtrn=i;
                    substt=VPINIT;
                    vp_prompt();
               }
               else {
                    prfmsg(BADNUM,0,100);
                    prfmsg(substt);
                    outprf(usrnum);
               }
          }
          break;
     }
     usrptr->substt=substt;
     if (chk_reg() < 0 && usrnum != nterms-1) {
          prfmsg(BADCOD);
          outprf(usrnum);
          return(0);
     }
     if (substt == VPEXIT) {
          prfmsg(substt);
          if (gp->num > 0) {
               save_game(1);
          }
          pl->game=0;
          return(0);
     }
     return(1);
}

VOID EXPORT
vpcyc(VOID)                         /* status input: the next piece of the user manual */
{
     if (status == CYCLE) {
          setmbk(vpmb);
          set_pointer(usrnum);
          if (pl->step == READING) {
               if (!feof(docfp)) {
                    prf("%s",mdfgets(pl->buf,230,docfp));
                    btuinj(usrnum,CYCLE);
               }
               else {
                    prf("\n");
                    fclose(docfp);
                    prfmsg(VPSTOP);
                    pl->step=0;
               }
               outprf(usrnum);
          }
     }
     else {
          dfsthn();
     }
}

VOID EXPORT
show_info(VOID)
{
     if ((docfp=fopen("TSGVPIUS.DOC","rt")) == NULL) {
          prfmsg(NODOC);
     }
     else {
          pl->step=READING;
          prf("%s",mdfgets(pl->buf,230,docfp));
          btuinj(usrnum,CYCLE);
     }
     outprf(usrnum);
}

INT EXPORT
mainpmt(VOID)                       /* a selection from the main menu */
{
     INT i,n,count,turn,g;

     i=0;
     n=atoi(margv[0]);
     if (n > 12) {
          if (sameas(gp->gameop,usaptr->userid) || hasmkey(VPHLPKY)) {
               i=1;
          }
     }
     else {
          i=1;
     }
     if (i == 1) {
          switch (n) {
          case 1:
               list_games();
               prfmsg(VPSTOP);
               outprf(usrnum);
               break;
          case 2:
               if (count_active() > 1) {
                    list_games();
                    substt=SWITCH;
                    prfmsg(substt);
               }
               else {
                    prfmsg(NOSWITCH);
                    prfmsg(VPSTOP);
               }
               outprf(usrnum);
               break;
          case 3:
               prf("\33[0;32m%s\33[0;37m\n",gp->desc);
               if (gp->flags&GFMULTI) {
                    prfmsg(YMULPLY);
               }
               else {
                    prfmsg(NMULPLY);
               }
               if (gp->maxtrn > 0) {
                    prfmsg(ALOWJOIN,gp->maxtrn);
               }
               if (gp->flags&GFCOMP) {
                    prfmsg(ALWJCOM);
               }
               else {
                    prfmsg(NALOWJC);
               }
               memset(pl->buf,0,DESCSIZ);
               if (gp->flags&GFSUN) {
                    strcat(pl->buf,daynam[0]);
               }
               if (gp->flags&GFMON) {
                    strcat(pl->buf,daynam[1]);
               }
               if (gp->flags&GFTUE) {
                    strcat(pl->buf,daynam[2]);
               }
               if (gp->flags&GFWED) {
                    strcat(pl->buf,daynam[3]);
               }
               if (gp->flags&GFTHU) {
                    strcat(pl->buf,daynam[4]);
               }
               if (gp->flags&GFFRI) {
                    strcat(pl->buf,daynam[5]);
               }
               if (gp->flags&GFSAT) {
                    strcat(pl->buf,daynam[6]);
               }
               prfmsg(CHKDAYS,pl->buf);
               prfmsg(VPSTOP);
               outprf(usrnum);
               break;
          case 4:
               if (get_racenum(1) <= 0 || gp->flags&GFMULTI) {
                    if ((n=count_games(usaptr->userid)) < games->maxgam || games->maxgam == 0) {
                         if (gp->turn <= gp->maxtrn || games->maxtrn == 0) {
                              if (count_player(gp,RFTAKEN) < RACES) {
                                   substt=JOIN;
                                   list_races();
                                   prfmsg(substt);
                                   outprf(usrnum);
                              }
                              else {
                                   prfmsg(GAMFUL);
                                   prfmsg(VPSTOP);
                                   substt=VPMAIN;
                                   outprf(usrnum);
                              }
                         }
                         else {
                              prfmsg(NOJOIN,gp->maxtrn);
                              prfmsg(VPSTOP);
                              substt=VPMAIN;
                              outprf(usrnum);
                         }
                    }
                    else {
                         prfmsg(MAXGAME,games->maxgam);
                         prfmsg(VPSTOP);
                         substt=VPMAIN;
                         outprf(usrnum);
                    }
               }
               else {
                    prfmsg(ALYPLY,gp->rname[get_racenum(0)-1]);
                    prfmsg(VPSTOP);
                    substt=VPMAIN;
                    outprf(usrnum);
               }
               break;
          case 5:
               if (pl->race > 0) {
                    if (ynopt(VPRESGN)) {
                         shocst("VGA Planets Interface Resign","VGAP: User:%s Game:%d Race:%s",
                                gp->userid[pl->race-1],gp->num,gp->rname[pl->race-1]);
                    }
                    strcpy(gp->userid[pl->race-1]," ");
                    set_flag(RFRESGN,pl->race-1);
                    pl->race=get_racenum(0);
                    prfmsg(RESIGNM);
               }
               else {
                    prfmsg(NOTAPLY);
               }
               prfmsg(VPSTOP);
               outprf(usrnum);
               break;
          case 6:
               if (get_racenum(1) > 1) {
                    change_race();
                    substt=CHANGE;
               }
               else {
                    prfmsg(ONLYONE);
                    prfmsg(VPSTOP);
                    outprf(usrnum);
               }
               break;
          case 7:
               list_races();
               prfmsg(VPSTOP);
               outprf(usrnum);
               break;
          case 8:
               game_stats();
               prfmsg(VPSTOP);
               outprf(usrnum);
               break;
          case 9:
               display_score();
               prfmsg(VPSTOP);
               outprf(usrnum);
               break;
          case 10:
               if (pl->race > 0 || sameas(gp->gameop,usaptr->userid) || hasmkey(VPHLPKY)) {
                    game_stats();
                    substt=SENDM;
                    prfmsg(substt);
               }
               else {
                    prfmsg(NOTAPLY);
                    prfmsg(VPSTOP);
               }
               outprf(usrnum);
               break;
          case 11:
               substt=DOUPLOAD;
               prfmsg(substt);
               outprf(usrnum);
               break;
          case 12:
               substt=DODOWN;
               prfmsg(substt);
               outprf(usrnum);
               break;
          case 13:
               substt=REMOVE;
               list_races();
               prfmsg(substt);
               outprf(usrnum);
               break;
          case 14:
               substt=APPPLY;
               list_races();
               prfmsg(substt);
               outprf(usrnum);
               break;
          case 15:
               substt=SETCOMP;
               list_races();
               prfmsg(substt);
               outprf(usrnum);
               break;
          case 16:
               substt=VPINIT;
               vp_prompt();
               break;
          case 17:
               memset(vdaptr,0,sizeof(struct message));
               memset(mailbuf,0,txtlen());
               sprintf(pl->buf,"%sDOTURN%d.BAT",gp->exepath,gp->num);
               if ((tmpfp=fopen(pl->buf,"rt")) == NULL) {
                    fopen(pl->buf,"wt");
                    mailbuf[0]=gp->exepath[0];
                    mailbuf[1]=gp->exepath[1];
                    mailbuf[2]='\r';
                    mailbuf[3]='C';
                    mailbuf[4]='D';
                    mailbuf[5]='\\';
                    strcat(mailbuf,&gp->exepath[3]);
                    mailbuf[strlen(mailbuf)-1]='\r';
                    strcat(mailbuf,"CPLAYER ");
                    strcat(mailbuf,gp->datpath);
                    mailbuf[strlen(mailbuf)-1]=' ';
                    strcat(mailbuf,"/%1\r");
                    strcat(mailbuf,"HOST ");
                    strcat(mailbuf,gp->datpath);
                    mailbuf[strlen(mailbuf)-1]='\r';
                    getcwd(pl->buf,DESCSIZ-1);
                    mailbuf[strlen(mailbuf)]=pl->buf[0];
                    strcat(mailbuf,":");
                    strcat(mailbuf,"\r");
                    strcat(mailbuf,"C");
                    strcat(mailbuf,"D");
                    strcat(mailbuf,"\\");
                    strcat(mailbuf,&pl->buf[3]);
                    mailbuf[strlen(mailbuf)]='\r';
                    strcat(mailbuf,"REM ** This is a simple example batch file to change      **\n");
                    strcat(mailbuf,"REM ** The turn.  Please make sure the you enter commands **\n");
                    strcat(mailbuf,"REM ** to return to the BBS directory for proper return   **\n");
                    strcat(mailbuf,"REM ** I have found that if you leave spaces after a line **\n");
                    strcat(mailbuf,"REM ** it will cause problems! Make sure you hit return!  **\n");
               }
               else {
                    i=0;
                    while (!feof(tmpfp)) {
                         mailbuf[i]=getc(tmpfp);
                         i++;
                    }
               }
               fclose(tmpfp);
               bgnedt(txtlen(),mailbuf,0,NULL,save_batch,ED_FIXTOP);
               break;
          case 18:
               pl->game=ngames+1;
               for (g=0 ; g < ngames ; g++) {
                    if (games[g].flags&GFDEL) {
                         pl->game=g+1;
                    }
               }
               gp=&games[pl->game-1];
               memset(gp,0,sizeof(struct vpgame));
               substt=VPINIT;
               vp_prompt();
               break;
          case 19:
               if (gp->flags&GFACTIV) {
                    gp->flags&=~GFACTIV;
                    prfmsg(OFACTIVE,gp->num);
               }
               else {
                    gp->flags|=GFACTIV;
                    prfmsg(ONACTIVE,gp->num);
               }
               check_batch(0);
               prfmsg(VPSTOP);
               outprf(usrnum);
               break;
          case 20:
               substt=SETPLY1;
               list_races();
               prfmsg(substt);
               outprf(usrnum);
               break;
          case 21:
               init_game();
               vp_prompt();
               break;
          case 22:
               if (gp->flags&GFACTIV) {
                    if ((turn=get_turn(gp)) != gp->turn) {
                         update_turn(gp->num-1);
                         gp->turn=turn;
                         if (gp->flags&GFCHG) {
                              gp->flags&=~GFCHG;
                         }
                         prfmsg(RESYNC,gp->num);
                    }
                    else if (gp->flags&GFFLY) {
                         i=0;
                         count=0;
                         while (i < nterms) {
                              if (usroff(i)->state == vpstate && players[i].game == gp->num) {
                                   count++;
                              }
                              i++;
                         }
                         if (count <= 1) {
                              gp->flags|=GFCHG;
                              check_batch(gp->num);
                              prfmsg(FTURNCH,gp->num);
                              substt=VPEXIT;
                         }
                         else {
                              prfmsg(USEIN,gp->num);
                         }
                    }
                    else {
                         prfmsg(NFTURNCH);
                    }
               }
               else {
                    prfmsg(NOTGACT);
               }
               if (substt != VPEXIT) {
                    prfmsg(VPSTOP);
               }
               outprf(usrnum);
               break;
          case 23:
               gp->flags|=GFDEL;
               gp->flags&=~GFACTIV;
               save_game(1);
               if (ngames <= 0 || (ngames == 1 && (games->flags&GFDEL || games->num == 0))) {
                    if (hasmkey(VPHLPKY)) {
                         memset(gp,0,sizeof(struct vpgame));
                         substt=VPINIT;
                         vp_prompt();
                    }
                    else {
                         prfmsg(NOGAMES);
                         outprf(usrnum);
                         return(0);
                    }
               }
               else {
                    if ((pl->game=find_race()) == 0) {
                         return(0);
                    }
                    load_game(pl->game-1,0);
                    pl->race=get_racenum(0);
                    update_date();
                    if (new_player()) {
                         vp_prompt();
                    }
                    else {
                         show_info();
                    }
               }
               break;
          default:
               vp_prompt();
               break;
          }
     }
     else {
          prfmsg(NOACCES);
          outprf(usrnum);
     }
}

VOID EXPORT
sysoppmt(VOID)                      /* a selection from the Sysop's menu */
{
     margv[0][0]=toupper(margv[0][0]);
     switch (margv[0][0]) {
     case '1':
          substt=SETDPATH;
          prfmsg(substt);
          outprf(usrnum);
          return;
     case '2':
          substt=SETGPATH;
          prfmsg(substt);
          outprf(usrnum);
          return;
     case '3':
          substt=GAMEOP;
          prfmsg(substt);
          outprf(usrnum);
          return;
     case '4':
          strcpy(pl->buf,gp->desc);
          bgnedt(DESCSIZ+1,pl->buf,0,NULL,edtdun,ED_FIXTOP);
          return;
     case '5':
          substt=SETNUM;
          prfmsg(substt);
          outprf(usrnum);
          return;
     case '6':
          if (gp->flags&GFMULTI) {
               gp->flags&=~GFMULTI;
          }
          else {
               gp->flags|=GFMULTI;
          }
          vp_prompt();
          break;
     case '7':
          substt=SETTRN;
          prfmsg(substt);
          outprf(usrnum);
          return;
     case '8':
          if (gp->flags&GFAPPR) {
               gp->flags&=~GFAPPR;
          }
          else {
               gp->flags|=GFAPPR;
          }
          vp_prompt();
          break;
     case '9':
          if (gp->flags&GFCOMP) {
               gp->flags&=~GFCOMP;
          }
          else {
               gp->flags|=GFCOMP;
          }
          vp_prompt();
          break;
     case 'A':
          if (gp->flags&GFHIDE) {
               gp->flags&=~GFHIDE;
          }
          else {
               gp->flags|=GFHIDE;
          }
          vp_prompt();
          break;
     case 'B':
          substt=DAYS;
          prfmsg(substt);
          pl->step=0;
          if (gp->flags&GFSUN) {
               prfmsg(DAY,daynam[pl->step],"YES");
          }
          else {
               prfmsg(DAY,daynam[pl->step],"NO");
          }
          outprf(usrnum);
          return;
     case 'C':
          if (gp->flags&GFFLY) {
               gp->flags&=~GFFLY;
          }
          else {
               gp->flags|=GFFLY;
          }
          vp_prompt();
          break;
     default:
          vp_prompt();
          break;
     }
}

INT EXPORT
get_race(CHAR *name)                /* index of a race, by number or name; NOTARACE */
{
     INT i,n,found;

     if (alldgs(name)) {
          n=atoi(name);
     }
     else {
          n=NOTARACE;
     }
     if (n > 0 && n <= RACES) {
          return(n-1);
     }
     i=0;
     n=0;
     found=0;
     while (i < RACES) {
          if (samein(name,gp->rname[i])) {
               found++;
               n=i;
          }
          i++;
     }
     if (found == 1) {
          return(n);
     }
     return(NOTARACE);
}

INT EXPORT
get_racenum(INT count)              /* first race of the user in this game, or how many */
{
     INT i=0,n=0;

     while (i < RACES) {
          if (sameas(gp->userid[i],usaptr->userid)) {
               if (count == 0) {
                    return(i+1);
               }
               n++;
          }
          i++;
     }
     if (count == 0) {
          return(0);
     }
     return(n);
}

INT EXPORT
find_race(VOID)                     /* number of a game for the user, his own first */
{
     INT j,i=0,chging=0,other=0;

     while (i < ngames) {
          if (!(games[i].flags&GFDEL)) {
               if (games[i].flags&GFCHG) {
                    chging=i+1;
               }
               else {
                    other=i+1;
                    for (j=0 ; j < RACES ; j++) {
                         if (sameas(games[i].userid[j],usaptr->userid)) {
                              return(i+1);
                         }
                    }
               }
          }
          i++;
     }
     if (other > 0) {
          return(other);
     }
     if (chging > 0) {
          prfmsg(TURNCHG,chging);
          if (!(usrptr->flags&ISGCSU)) {
               outprf(usrnum);
          }
          else {
               cs_send_info(usrnum,"sau:exit");
          }
     }
     else {
          prfmsg(NOGAMES);
          outprf(usrnum);
     }
     return(0);
}

VOID EXPORT
chk_turn(VOID)                      /* every 10 minutes: all turns in? turn changed? */
{
     INT i,count,k,n,race;
     CHAR path[80];

     for (i=0 ; i < ngames ; i++) {
          if (games[i].flags&GFACTIV && games[i].flags&GFFLY) {
               if (!(games[i].flags&GFCHG)) {
                    for (k=0,n=0 ; k < nterms ; k++) {
                         if (usroff(k)->state == vpstate && players[k].game == i+1) {
                              n=1;
                         }
                    }
                    if (n == 0) {
                         for (race=0,count=0 ; race < RACES ; race++) {
                              if (games[i].rflags[race]&RFPLAY && games[i].rflags[race]&RFUP) {
                                   count++;
                              }
                         }
                         if (count_player(&games[i],RFPLAY) <= count) {
                              games[i].flags|=GFCHG;
                              check_batch(i+1);
                         }
                    }
               }
               else if (games[i].flags&GFCHG) {
                    strcpy(path,games[i].datpath);
                    strcat(path,"CHANGE.BAT");
                    if (access(path,0) != 0) {
                         if ((n=get_turn(&games[i])) != games[i].turn) {
                              update_turn(i);
                              games[i].turn=n;
                         }
                         games[i].flags&=~GFCHG;
                    }
               }
          }
     }
     rtkick(600,chk_turn);
}

VOID EXPORT
update_turn(INT g)                  /* the turn of games[g] has changed */
{
     INT i;

     for (i=0 ; i < RACES ; i++) {
          if (games[g].lastrn[i] > games[g].turn) {
               games[g].lastrn[i]=games[g].turn;
          }
          if (games[g].played[i] > games[g].lastrn[i]) {
               games[g].played[i]=games[g].lastrn[i];
          }
          if (games[g].rflags[i]&RFUP && games[g].rflags[i]&RFPLAY) {
               games[g].played[i]++;
               games[g].lastrn[i]=games[g].turn;
          }
          games[g].rflags[i]&=~RFDOWN;
          games[g].rflags[i]&=~RFUP;
     }
}

INT EXPORT
get_turn(struct vpgame *g)          /* the turn number in HOST.LOG, 0 if there is none */
{
     CHAR *word;
     INT i;
     CHAR path[80];
     CHAR line[80];

     strcpy(path,g->datpath);
     strcat(path,"HOST.LOG");
     if (access(path,0) == 0) {
          if ((batfp=fopen(path,"rt")) != NULL) {
               for (i=0 ; i < 20 ; i++) {
                    fgets(line,80,batfp);
                    if (samein("Turn",line)) {
                         word=strtok(line," ");
                         while (word != NULL) {
                              if (alldgs(word) == 1) {
                                   i=atoi(word);
                                   fclose(batfp);
                                   return(i);
                              }
                              word=strtok(NULL," ");
                         }
                    }
               }
          }
     }
     fclose(batfp);
     return(0);
}

VOID EXPORT
game_stats(VOID)
{
     INT i;
     CHAR text[30];

     prfmsg(GSTATS);
     for (i=0 ; i < RACES ; i++) {
          if (gp->rflags[i]&RFPLAY) {
               if (gp->rflags[i]&RFUP) {
                    strcpy(text,"Uploaded Turn File");
               }
               else if (gp->rflags[i]&RFDOWN) {
                    strcpy(text,"Downloaded Turn File");
               }
               else {
                    strcpy(text,"Hasn't Picked Up Turn");
               }
               prf("\33[0;37m%-2d %-20s %-6d %-6d %-s %-s\n",i+1,gp->rname[i],gp->played[i],gp->lastrn[i],
                   ncdate(gp->lasdat[i]),text);
          }
     }
     outprf(usrnum);
}

VOID EXPORT
change_race(VOID)                   /* list the races of this user */
{
     INT i;

     for (i=0 ; i < RACES ; i++) {
          if (sameas(usaptr->userid,gp->userid[i])) {
               prf("\33[0;37m%-2d %-20s\n",i+1,gp->rname[i]);
          }
     }
     prfmsg(CHANGE);
     outprf(usrnum);
}

VOID EXPORT
list_races(VOID)
{
     INT i;
     CHAR num[10];
     CHAR text[30];

     prfmsg(LRACE);
     for (i=0 ; i < RACES ; i++) {
          prf("\33[0;37m%-2d %-20s",i+1,gp->rname[i]);
          if (gp->rflags[i]&RFRESGN) {
               strcpy(text,"Resigned on ");
               itoa(gp->lastrn[i],num,10);
               strcat(text,num);
          }
          else if (gp->rflags[i]&RFCOMP) {
               strcpy(text,"Computer Player");
          }
          else if (gp->rflags[i]&RFNONE) {
               strcpy(text,"In-Active Race");
          }
          else if (gp->rflags[i]&RFPLAY) {
               strcpy(text,"Player Active");
          }
          else if (gp->rflags[i]&RFWAIT) {
               strcpy(text,"Awaiting Approval");
          }
          else {
               strcpy(text,"Never been played");
          }
          prf("\33[0;37m%-20s",text);
          if (gp->flags&GFHIDE) {
               if (sameas(gp->gameop,usaptr->userid) || hasmkey(VPHLPKY)) {
                    strcpy(text,gp->userid[i]);
               }
               else {
                    strcpy(text,"<Not Listed>");
               }
          }
          else {
               strcpy(text,gp->userid[i]);
          }
          prf("\33[0;37m%s\n",text);
     }
     outprf(usrnum);
}

VOID EXPORT
display_score(VOID)
{
     CHAR line[80];

     strcpy(pl->buf,gp->datpath);
     strcat(pl->buf,"SCORE.LOG");
     if (access(pl->buf,0) == 0) {
          if ((tmpfp=fopen(pl->buf,"rt")) != NULL) {
               memset(vdaptr,0,sizeof(struct message));
               memset(mailbuf,0,txtlen());
               fgets(line,80,tmpfp);
               do {
                    line[79]='\r';
                    strcat(mailbuf,line);
                    fgets(line,80,tmpfp);
               } while (!feof(tmpfp));
          }
     }
     fclose(tmpfp);
     prf("%s",mailbuf);
     outprf(usrnum);
}

VOID EXPORT
list_games(VOID)
{
     INT i;

     if (ngames > 0) {
          for (i=0 ; i < ngames ; i++) {
               if (!(games[i].flags&GFDEL)) {
                    prfmsg(VPGAMEL,games[i].num,count_player(&games[i],RFTAKEN),count_player(&games[i],RFOPEN),
                           games[i].turn);
                    outprf(usrnum);
               }
          }
     }
     else {
          prfmsg(VPNOGAM);
          outprf(usrnum);
     }
}

VOID EXPORT
vp_prompt(VOID)                     /* the menu for the current substate */
{
     CHAR multi[4];
     CHAR appr[4];
     CHAR comp[4];
     CHAR hide[4];
     CHAR fly[4];
     INT n;
     CHAR days[11];

     setmbk(vpmb);
     if (!(usrptr->flags&INJOIP)) {
          if (gp->flags&GFMULTI) {
               strcpy(multi,"YES");
          }
          else {
               strcpy(multi,"NO");
          }
          if (gp->flags&GFCOMP) {
               strcpy(comp,"YES");
          }
          else {
               strcpy(comp,"NO");
          }
          if (gp->flags&GFAPPR) {
               strcpy(appr,"YES");
          }
          else {
               strcpy(appr,"NO");
          }
          if (gp->flags&GFHIDE) {
               strcpy(hide,"YES");
          }
          else {
               strcpy(hide,"NO");
          }
          if (gp->flags&GFFLY) {
               strcpy(fly,"YES");
          }
          else {
               strcpy(fly,"NO");
          }
          memset(days,0,11);
          if (gp->flags&GFSUN) {
               strcat(days,"S");
          }
          if (gp->flags&GFMON) {
               strcat(days,"M");
          }
          if (gp->flags&GFTUE) {
               strcat(days,"T");
          }
          if (gp->flags&GFWED) {
               strcat(days,"W");
          }
          if (gp->flags&GFTHU) {
               strcat(days,"Th");
          }
          if (gp->flags&GFFRI) {
               strcat(days,"F");
          }
          if (gp->flags&GFSAT) {
               strcat(days,"Sa");
          }
          prfmsg(VPTOP,gp->num,gp->turn,count_player(gp,RFOPEN),gp->gameop);
          if (pl->race == 0) {
               prfmsg(VPRACE,"<Not Playing>");
          }
          else {
               prfmsg(VPRACE,gp->rname[pl->race-1]);
          }
          if ((n=get_racenum(1)) > 1) {
               prf(" (%d)\n",n);
          }
          else {
               prf("\n");
          }
          if (substt == VPMAIN) {
               prfmsg(VPMAIN);
               if (sameas(gp->gameop,usaptr->userid) || hasmkey(VPHLPKY)) {
                    prfmsg(VPMAINS);
               }
          }
          else if (substt == VPINIT) {
               prfmsg(VPINIT,gp->datpath,gp->exepath,gp->gameop,gp->desc,games->maxgam,multi,gp->maxtrn,appr,comp,hide,
                      days,fly);
          }
     }
     prfmsg(VPMAINP);
     outprf(usrnum);
}

SHORT EXPORT
edtdun(SHORT rc)                      /* the description of a game has been edited */
{
     if (rc == 0) {
          usrptr->state=vpstate;
          substt=VPINIT;
          memset(gp->desc,0,DESCSIZ);
          strcpy(gp->desc,pl->buf);
          vp_prompt();
     }
     else {
          usrptr->state=vpstate;
          substt=VPINIT;
          vp_prompt();
     }
     return(1);
}

VOID EXPORT
save_game(INT quick)                /* write the current game; also number and set up a new one */
{
     struct vpgame *tmp;
     INT i;

     if (quick == 0) {
          for (i=0 ; i < RACES ; i++) {
               gp->lasdat[i]=today();
          }
          for (i=0 ; i < ngames ; i++) {
               if (games[i].num == 0) {
                    gp->num=i+1;
                    break;
               }
          }
          if (gp->num == 0) {
               gp->num=ngames+1;
               nfree--;
          }
          if (nfree == 0) {
               tmp=(struct vpgame *)alczer((ngames+1)*sizeof(struct vpgame));
               for (i=0 ; i < ngames+1 ; i++) {
                    movmem(&games[i],&tmp[i],sizeof(struct vpgame));
               }
               free(games);
               ngames++;
               games=(struct vpgame *)alczer((ngames+1)*sizeof(struct vpgame));
               for (i=0 ; i < ngames ; i++) {
                    movmem(&tmp[i],&games[i],sizeof(struct vpgame));
               }
               free(tmp);
               nfree++;
               if (pl->game <= 0) {
                    gp=games;
               }
               else {
                    gp=&games[pl->game-1];
               }
          }
          games->ngames=ngames;
          init_game();
     }
     fseek(datfp,(gp->num-1)*sizeof(struct vpgame),SEEK_SET);
     fwrite(gp,sizeof(struct vpgame),1,datfp);
     fflush(datfp);
}

INT EXPORT
load_game(INT num,INT bynum)        /* make a game the current one: by index, or by number */
{
     INT i;

     if (bynum == 0) {
          gp=&games[num];
     }
     else if (num > 0 && num <= ngames) {
          for (i=0 ; i < ngames ; i++) {
               if (games[i].num == num) {
                    gp=&games[i];
                    pl->game=i+1;
                    return(1);
               }
          }
     }
     return(0);
}

INT EXPORT
count_player(struct vpgame *g,INT mask)
{
     INT i,n;

     i=0;
     n=0;
     while (i < RACES) {
          if (g->rflags[i]&mask) {
               n++;
          }
          i++;
     }
     return(n);
}

SHORT EXPORT
save_batch(SHORT rc)                  /* the batch file has been edited */
{
     CHAR *cp;

     if (rc == 0) {
          sprintf(pl->buf,"%sDOTURN%d.BAT",gp->exepath,gp->num);
          tmpfp=fopen(pl->buf,"wt");
          for (cp=mailbuf ; *cp != '\0' ; cp++) {
               if (*cp == '\r') {
                    *cp='\n';
               }
          }
          strcat(mailbuf,"\n\0");
          fprintf(tmpfp,"%s",mailbuf);
          fclose(tmpfp);
     }
     usrptr->state=vpstate;
     substt=VPMAIN;
     vp_prompt();
     return(1);
}

VOID EXPORT
poll_mail(VOID)                     /* mail to all: one race per call */
{
     INT n;
     CHAR topic[58];
     CHAR from[UIDSIZ];

     setmbk(vpmb);
     n=get_racenum(0);
     if (gp->rflags[pl->target]&RFPLAY) {
          if (n == 0) {
               stzcpy(VDAMSG->from,usaptr->userid,UIDSIZ);
               stzcpy(from,usaptr->userid,UIDSIZ);
               sprintf(topic,"Game: %d - From: %s To: %s",gp->num,from,gp->rname[pl->target]);
          }
          else {
               sprintf(topic,"Game: %d - From: %s To: %s",gp->num,gp->rname[n-1],gp->rname[pl->target]);
               if (gp->flags&GFHIDE) {
                    stzcpy(from,"<UnKnown>",UIDSIZ);
                    stzcpy(VDAMSG->from,from,UIDSIZ);
               }
               else {
                    stzcpy(from,gp->userid[n-1],UIDSIZ);
                    stzcpy(VDAMSG->from,from,UIDSIZ);
               }
          }
          VDAMSG->forum=0;
          VDAMSG->msgid=0L;
          VDAMSG->thrid=0L;
          VDAMSG->attname[0]='\0';
          VDAMSG->nrpl=0;
          VDAMSG->flags=0L;
          VDAMSG->gmid.sysid=0L;
          VDAMSG->gmid.msgid=0L;
          stzcpy(VDAMSG->topic,"VGA Planets Interface Mail",TPCSIZ);
          stzcpy(VDAMSG->history,topic,HSTSIZ);
          VDAMSG->crdate=0;
          VDAMSG->crtime=0;
          stzcpy(VDAMSG->to,gp->userid[pl->target],UIDSIZ);
          if (simpsnd(VDAMSG,mailbuf,"") == -1) {
               log_error("Message Send Returned a Error");
               prfmsg(EERROR);
               outprf(usrnum);
          }
          if (onsys(gp->userid[pl->target])) {
               prfmlt(VPEMAIL,from);
               injoth();
          }
     }
     pl->target++;
     if (pl->target == RACES) {
          stop_polling(usrnum);
     }
     rstmbk();
}

SHORT EXPORT
send_mail(SHORT rc)                   /* the text of the mail has been written */
{
     INT n;
     CHAR topic[58];

     setmbk(vpmb);
     set_pointer(usrnum);
     if (rc == 0) {
          VDAMSG->forum=0;
          VDAMSG->msgid=0L;
          VDAMSG->thrid=0L;
          VDAMSG->attname[0]='\0';
          VDAMSG->nrpl=0;
          VDAMSG->flags=0L;
          VDAMSG->gmid.sysid=0L;
          VDAMSG->gmid.msgid=0L;
          n=get_racenum(0);
          stzcpy(VDAMSG->topic,"VGA Planets Interface Mail",TPCSIZ);
          VDAMSG->crdate=0;
          VDAMSG->crtime=0;
          if (n == 0) {
               stzcpy(VDAMSG->from,usaptr->userid,UIDSIZ);
          }
          else if (gp->flags&GFHIDE) {
               stzcpy(VDAMSG->from,"<UnKnown>",UIDSIZ);
          }
          else {
               stzcpy(VDAMSG->from,gp->userid[n-1],UIDSIZ);
          }
          if (pl->step == TO_ALL) {
               pl->target=0;
               begin_polling(usrnum,poll_mail);
          }
          else if (pl->step > 0 && pl->step <= RACES) {
               stzcpy(VDAMSG->to,gp->userid[pl->step-1],UIDSIZ);
               if (n == 0) {
                    sprintf(topic,"Game: %d - From: %s To: %s",gp->num,usaptr->userid,gp->rname[pl->step-1]);
               }
               else {
                    sprintf(topic,"Game: %d - From: %s To: %s",gp->num,gp->rname[n-1],gp->rname[pl->step-1]);
               }
               stzcpy(VDAMSG->history,topic,HSTSIZ);
               if (simpsnd(VDAMSG,mailbuf,"") == -1) {
                    log_error("Message Send Returned a Error");
                    prfmsg(EERROR);
                    outprf(usrnum);
               }
               if (onsys(gp->userid[pl->step-1])) {
                    prfmlt(VPEMAIL,VDAMSG->from);
                    injoth();
               }
          }
          else if (pl->step == TO_GAMEOP) {
               stzcpy(VDAMSG->to,gp->gameop,UIDSIZ);
               if (n == 0) {
                    sprintf(topic,"Game: %d - From: %s To: %s",gp->num,usaptr->userid,gp->gameop);
               }
               else {
                    sprintf(topic,"Game: %d - From: %s To: %s",gp->num,gp->rname[n-1],gp->gameop);
               }
               stzcpy(VDAMSG->history,topic,HSTSIZ);
               if (simpsnd(VDAMSG,mailbuf,"") == -1) {
                    log_error("Message Send Returned a Error");
                    prfmsg(EERROR);
                    outprf(usrnum);
               }
               if (onsys(gp->userid[pl->step-1])) {
                    prfmlt(VPEMAIL,VDAMSG->from);
                    injoth();
               }
          }
          else {
               usrptr->state=vpstate;
               substt=VPMAIN;
               usrptr->substt=substt;
               pl->step=0;
               prfmsg(MAILERR);
               outprf(usrnum);
               vp_prompt();
               return(1);
          }
     }
     pl->step=0;
     usrptr->state=vpstate;
     substt=VPMAIN;
     usrptr->substt=substt;
     vp_prompt();
     return(1);
}

VOID EXPORT
set_flag(INT flag,INT race)         /* set the status of a race */
{
     gp->rflags[race]&=~RFRESGN;
     gp->rflags[race]&=~RFCOMP;
     gp->rflags[race]&=~RFEMPTY;
     gp->rflags[race]&=~RFWAIT;
     gp->rflags[race]&=~RFPLAY;
     gp->rflags[race]&=~RFNONE;
     gp->rflags[race]|=flag;
}

INT EXPORT
count_games(CHAR *who)              /* games a user plays in, without the current one */
{
     INT j,i,n;

     i=0;
     n=0;
     while (i < ngames) {
          for (j=0 ; j < RACES ; j++) {
               if (sameas(games[i].userid[j],who)) {
                    n++;
                    j=RACES;
               }
          }
          i++;
     }
     j=0;
     i=0;
     while (j < RACES) {
          if (sameas(gp->userid[j],who)) {
               i++;
          }
          j++;
     }
     if (i > 0) {
          return(n-1);
     }
     return(n);
}

INT EXPORT
vpdwn(INT code)                     /* tagspec handler: a file for the user */
{
     INT rc;

     rc=0;
     setmbk(vpmb);
     set_pointer(usrnum);
     switch (code) {
#ifdef GCWINNT
     case TSHVIS:
          rc=1;
          break;
#endif
     case TSHDSC:
          sprintf(tshmsg,"file %s",ftgptr->tagspc);
          break;
     case TSHBEG:
          if (sameas(ftgptr->tagspc,"VGAP.ZIP") || sameas(ftgptr->tagspc,"VGADOC.ZIP")) {
               sprintf(tshmsg,"%s%s",games->exepath,ftgptr->tagspc);
          }
          else {
               sprintf(tshmsg,"%s%s",gp->datpath,ftgptr->tagspc);
          }
          strcpy(ftfscb->fname,ftgptr->tagspc);
#ifndef GCWINNT
     case TSHVIS:                       /* falls through */
#endif
          rc=1;
          break;
     case TSHFIN:
          usrptr->state=vpstate;
          usrptr->substt=DODOWN;
          substt=DODOWN;
          if (pl->race > 0) {
               gp->rflags[pl->race-1]&=~RFDNING;
               if (ftfscb->actfil > 0 && !(gp->rflags[pl->race-1]&RFDOWN)) {
                    gp->rflags[pl->race-1]|=RFDOWN;
                    dedcrd(dwncrd,0);
               }
          }
          prfmsg(substt);
          rc=1;
          break;
     }
     return(rc);
}

INT EXPORT
vpupl(INT code)                     /* upload handler: a file from the user */
{
     INT rc;

     rc=0;
     setmbk(vpmb);
     set_pointer(usrnum);
     switch (code) {
     case FUPBEG:
     case FUPEND:
          if (sameas(pl->buf,"VGAP.ZIP") || sameas(pl->buf,"VGADOC.ZIP")) {
               sprintf(ftfbuf,"%s%s",games->exepath,pl->buf);
          }
          else {
               ftfscb->maxbyt=100000L;
               sprintf(ftfbuf,"%s%s",gp->datpath,pl->buf);
          }
          rc=1;
          break;
     case FUPFIN:
          usrptr->substt=DOUPLOAD;
          substt=DOUPLOAD;
          if (pl->race > 0) {
               gp->rflags[pl->race-1]&=~RFUPING;
               if (ftfscb->actfil > 0) {
                    gp->rflags[pl->race-1]&=~RFUPING;
                    if (chk_pturn() && !(gp->rflags[pl->race-1]&RFUP)) {
                         gp->rflags[pl->race-1]|=RFUP;
                         dedcrd(upcrd,0);
                    }
               }
          }
          usrptr->state=vpstate;
          prfmsg(VPSTOP);
          rc=1;
          break;
     }
     return(rc);
}

INT EXPORT
chk_pturn(VOID)                     /* is the TRN file of the right race and turn? */
{
     CHAR race;
     LONG cmds;
     SHORT turn;
     INT ok;
     CHAR next[20];
     CHAR mine[20];
     CHAR path[80];
     CHAR sig[11];

     cmds=0L;
     turn=0;
     ok=0;
     prfmsg(CHKTURN);
     memset(mine,0,19);
     memset(next,0,19);
     strcpy(pl->buf,gp->datpath);
     strcat(pl->buf,"nextturn.hst");
     if ((tmpfp=fopen(pl->buf,"rb")) != NULL) {
          fread(next,18,1,tmpfp);
          fseek(tmpfp,18L,SEEK_SET);
          fread(&turn,2,1,tmpfp);
          fclose(tmpfp);
          strcpy(path,gp->datpath);
          sprintf(pl->buf,"%splayer%d.trn",path,pl->race);
          if ((tmpfp=fopen(pl->buf,"rb")) != NULL) {
               fread(sig,10,1,tmpfp);
               if (sameas(sig,"NCC1701AD9")) {
                    prfmsg(BADTURN3);
                    return(1);
               }
               fseek(tmpfp,0L,SEEK_SET);
               fread(&race,1,1,tmpfp);
               fseek(tmpfp,1L,SEEK_CUR);
               fread(&cmds,4,1,tmpfp);
               fread(mine,18,1,tmpfp);
               fclose(tmpfp);
               if (pl->race == race) {
                    if (strcmp(mine,next) == 0) {
                         prfmsg(GOODTURN,gp->rname[race-1],turn,cmds);
                         ok=1;
                    }
                    else {
                         prfmsg(BADTURN2,gp->rname[race-1],turn,cut_text(next,0,10),cut_text(next,11,8),
                                cut_text(mine,0,10),cut_text(mine,11,8));
                    }
               }
               else {
                    prfmsg(BADTURN1,gp->rname[pl->race-1],gp->rname[race-1]);
               }
          }
          else {
               prfmsg(NOTURN);
          }
     }
     else {
          prfmsg(NODATA);
     }
     if (ok == 0) {
          unlink(pl->buf);
     }
     return(ok);
}

VOID EXPORT
check_batch(INT num)                /* write TSGVGAPI.BAT for the cleanup, or CHANGE.BAT for one game */
{
     INT i,change,j,first,last;
#ifdef GCWINNT
     CHAR digits[104];
#else
     CHAR digits[3];
#endif
     CHAR line[220];
     CHAR text[80];
     CHAR comp[11];

     setmbk(vpmb);
     if (num == 0) {
          batfp=fopen("tsgvgapi.bat","wt");
          first=0;
          last=ngames;
     }
     else {
          strcpy(text,games[num-1].datpath);
          strcat(text,"CHANGE.BAT");
          batfp=fopen(text,"wt");
          first=num-1;
          last=num;
     }
     strcpy(line,"BBSRMB\n");
     fprintf(batfp,"%s",line);
     i=first;
     change=0;
     while (i < last) {
          if (games[i].flags&GFACTIV) {
               memset(comp,0,11);
               for (j=0 ; j < RACES ; j++) {
                    if (games[i].rflags[j]&RFCOMP) {
                         if (j+1 < 10) {
                              itoa(j+1,digits,10);
                              strcat(comp,digits);
                         }
                         else if (j+1 == 10) {
                              strcat(comp,"a");
                         }
                         else if (j+1 == 11) {
                              strcat(comp,"b");
                         }
                    }
               }
               switch (daytoday()) {
               case 0:
                    if (games[i].flags&GFSUN) {
                         change=1;
                    }
                    break;
               case 1:
                    if (games[i].flags&GFMON) {
                         change=1;
                    }
                    break;
               case 2:
                    if (games[i].flags&GFTUE) {
                         change=1;
                    }
                    break;
               case 3:
                    if (games[i].flags&GFWED) {
                         change=1;
                    }
                    break;
               case 4:
                    if (games[i].flags&GFTHU) {
                         change=1;
                    }
                    break;
               case 5:
                    if (games[i].flags&GFFRI) {
                         change=1;
                    }
                    break;
               case 6:
                    if (games[i].flags&GFSAT) {
                         change=1;
                    }
                    break;
               }
               if (games[i].flags&GFFLY && !ynopt(CHGTURN) && num == 0) {
                    change=0;
               }
               if (change == 1) {
                    sprintf(text,"CALL %sDOTURN%d.BAT %s",games[i].exepath,games[i].num,comp);
                    strcpy(line,text);
                    strcat(line,"\n");
                    fprintf(batfp,"%s",line);
               }
          }
          i++;
     }
     strcpy(line,"CALL BBSBTR.BAT\n");
     fprintf(batfp,"%s",line);
     fclose(batfp);
}

INT EXPORT
check_game(VOID)                    /* is everything set that a game needs? */
{
     CHAR path[80];

     if (strlen(gp->gameop) <= 1) {
          return(0);
     }
     strcpy(path,gp->datpath);
     strcat(path,"RACE.NM");
     if (access(path,0) != 0) {
          return(0);
     }
     strcpy(path,gp->exepath);
     strcat(path,"HOST.EXE");
     if (access(path,0) != 0) {
          return(0);
     }
     strcpy(path,gp->datpath);
     strcat(path,"SCORE.LOG");
     if (access(path,0) != 0) {
          return(0);
     }
     return(1);
}

INT EXPORT
init_game(VOID)                     /* reset the current game from the files of VGA Planets */
{
     INT i;
     CHAR path[80];
     CHAR text[80];

     for (i=0 ; i < RACES ; i++) {
          gp->rflags[i]=0;
          strcpy(path,gp->datpath);
          sprintf(text,"PLAYER%d.RST",i+1);
          strcat(path,text);
          if (access(path,0) == 0) {
               set_flag(RFEMPTY,i);
               strcpy(gp->userid[i]," ");
               gp->played[i]=0;
               gp->lastrn[i]=0;
               gp->lasdat[i]=today();
          }
          else {
               set_flag(RFNONE,i);
               strcpy(gp->userid[i]," ");
               gp->played[i]=0;
               gp->lastrn[i]=0;
               gp->lasdat[i]=today();
          }
     }
     gp->flags&=~GFACTIV;
     strcpy(path,gp->datpath);
     strcat(path,"RACE.NM");
     if (access(path,0) == 0) {
          if ((tmpfp=fopen(path,"rb")) != NULL) {
               fseek(tmpfp,330L,SEEK_SET);
               for (i=0 ; i < RACES ; i++) {
                    fgets(text,21,tmpfp);
                    stzcpy(gp->rname[i],text,20);
                    depad(gp->rname[i]);
               }
               fclose(tmpfp);
          }
     }
     else {
          return(0);
     }
     strcpy(path,gp->datpath);
     strcat(path,"SCORE.LOG");
     if (access(path,0) != 0) {
          return(0);
     }
     if ((gp->turn=get_turn(gp)) < 1) {
          return(0);
     }
     return(1);
}

#include "license.h"

VOID EXPORT
vpclean(VOID)                       /* midnight cleanup */
{
     check_batch(0);
}

GBOOL EXPORT
logon(VOID)                         /* remind a player of his turn */
{
     INT i,j,n;

     n=0;
     setmbk(vpmb);
     for (i=0 ; i < ngames ; i++) {
          if ((!(games[i].flags&GFDEL) && games[i].num > 0) || games[i].num == 0) {
               for (j=0 ; j < RACES ; j++) {
                    if (!(games[i].rflags[j]&RFUP) && sameas(usaptr->userid,games[i].userid[j])) {
                         n++;
                    }
               }
          }
     }
     if (n > 0) {
          prfmsg(VPLOGON);
          outprf(usrnum);
     }
     return(0);
}

VOID EXPORT
set_pointer(INT chan)               /* set pl, gp and mailbuf for a channel */
{
     pl=&players[chan];
     mailbuf=mailbufs+chan;
     if (pl->game == 0) {
          pl->game=1;
          load_game(0,0);
     }
     else if (pl->game > 1 && pl->game <= ngames) {
          load_game(pl->game-1,0);
     }
     else if (pl->game == ngames+1 && hasmkey(VPHLPKY)) {
          load_game(pl->game-1,0);
     }
     else {
          pl->game=1;
          load_game(0,0);
     }
     if (pl->race > 0 && pl->race <= RACES) {
          if (!sameas(usaptr->userid,gp->userid[pl->race-1])) {
               pl->race=get_racenum(0);
          }
     }
     else {
          pl->race=get_racenum(0);
     }
}

VOID EXPORT
update_date(VOID)                   /* the user has looked at his game today */
{
     INT i;

     for (i=0 ; i < RACES ; i++) {
          if (sameas(usaptr->userid,gp->userid[i])) {
               gp->lasdat[i]=today();
          }
     }
}

INT EXPORT
new_player(VOID)                    /* 1: the user knows the module, 0: show him the manual */
{
     INT j,i;

     for (i=0 ; i < ngames ; i++) {
          if (!(games[i].flags&GFDEL)) {
               for (j=0 ; j < RACES ; j++) {
                    if (sameas(usaptr->userid,games[i].userid[j])) {
                         return(1);
                    }
               }
          }
     }
     if (hasmkey(VPHLPKY)) {
          return(1);
     }
     return(0);
}

VOID EXPORT
del_player(CHAR *who)               /* the account is being deleted */
{
     INT i,j;

     for (i=0 ; i < ngames ; i++) {
          for (j=0 ; j < RACES ; j++) {
               if (sameas(who,games[i].userid[j])) {
                    games[i].rflags[j]&=~RFRESGN;
                    games[i].rflags[j]&=~RFCOMP;
                    games[i].rflags[j]&=~RFEMPTY;
                    games[i].rflags[j]&=~RFWAIT;
                    games[i].rflags[j]&=~RFPLAY;
                    games[i].rflags[j]|=RFRESGN;
                    strcpy(games[i].userid[j]," ");
               }
          }
     }
}

VOID EXPORT
vpclo(VOID)                         /* the BBS shuts down */
{
     INT i;

     clsmsg(vpmb);
     if (ftell(datfp) > 0L) {
          fseek(datfp,0L,SEEK_SET);
          for (i=0 ; i < ngames ; i++) {
               if (games[i].num > 0 || games[i].flags&GFDEL) {
                    fwrite(&games[i],sizeof(struct vpgame),1,datfp);
               }
          }
     }
     fclose(datfp);
     fclose(tmpfp);
}

VOID EXPORT
cs_xdone(VOID)
{
     shocst("got an xferdone","");
}

VOID EXPORT
cs_abort(VOID)
{
     shocst("got an abort","");
}

VOID EXPORT
cs_read(INT direction,struct saunam *dpknam)
{
     CHAR *name;
     INT n;
     struct saunam sau;

     setmbk(vpmb);
     substt=usrptr->substt;
     set_pointer(usrnum);
     sprintf(expdat,"cs_read Usernum: %d Name: %s",usrnum,usaptr->userid);
     log_error(expdat);
     if (sameas(dpknam->usrid,usaptr->userid) && direction == 0) {
          *namtmp=*dpknam;
          name=cnvs2d(namtmp);
          sprintf(expdat,"cs_read N:|%s|",name);
          log_error(expdat);
          if (sameas(name,"sau:enter")) {
               if (chk_reg() < 0) {
                    prfmsg(BADCOD);
                    cs_send_info(usrnum,"sau:exit");
               }
               else if (hasmkey(VPENTKY)) {
                    memset(pl,0,sizeof(struct vpuser));
                    if (ngames <= 0) {
                         if (hasmkey(VPHLPKY)) {
                              memset(gp,0,sizeof(struct vpgame));
                              cs_send_command(usrnum,"sau:newgame");
                         }
                         else {
                              prfmsg(NOGAMES);
                              cs_send_info(usrnum,"sau:exit");
                         }
                    }
                    else if ((pl->game=find_race()) != 0) {
                         load_game(pl->game-1,0);
                         pl->race=get_racenum(0);
                         update_date();
                         cs_send_player(usrnum,"sau:player");
                         cs_send_game(usrnum,"sau:game");
                    }
               }
               else {
                    prfmsg(NOENT);
                    cs_send_info(usrnum,"sau:exit");
               }
          }
          else if (sameas(name,"sau:count")) {
               n=count_player(gp,RFOPEN);
               cs_send_int(usrnum,"sau:count",n);
          }
     }
     rejectreq();
}

VOID EXPORT
cs_write(struct saunam *dpknam,USHORT length,VOID *value)
{
     if (sameas(dpknam->usrid,usaptr->userid)) {
          *namtmp=*dpknam;
          cnvs2d(namtmp);
     }
     rejectreq();
}

VOID EXPORT
cs_send_game(INT chan,CHAR *name)
{
     INT i;
     struct saunam sau;
     struct dpkgame g;

     g.num=gp->num;
     c2bcpy(g.gameop,gp->gameop,UIDSIZ);
     c2bcpy(g.datpath,gp->datpath,PATHSIZ);
     c2bcpy(g.exepath,gp->exepath,PATHSIZ);
     c2bcpy(g.desc,gp->desc,DESCSIZ);
     for (i=0 ; i < 3 ; i++) {
          g.limits[i]=(&gp->maxgam)[i];
     }
     for (i=0 ; i < RACES ; i++) {
          c2bcpy(g.userid[i],gp->userid[i],UIDSIZ);
          c2bcpy(g.rname[i],gp->rname[i],20);
          g.played[i]=gp->played[i];
          g.rflags[i]=gp->rflags[i];
          g.lastrn[i]=gp->lastrn[i];
          c2bcpy(g.lasdat[i],ncdate(gp->lasdat[i]),9);
     }
     g.turn=gp->turn;
     g.flags=gp->flags;
     cnvd2s(name,&sau);
     senddpk(chan,"TSGVGAPI",3,&sau,sizeof(struct dpkgame),&g,NULL);
}

VOID EXPORT
cs_send_player(INT chan,CHAR *name)
{
     struct saunam sau;

     cnvd2s(name,&sau);
     senddpk(chan,"TSGVGAPI",3,&sau,sizeof(struct vpuser),pl,NULL);
}

VOID EXPORT
cs_send_int(INT chan,CHAR *name,INT value)
{
     INT n;
     struct saunam sau;

     n=value;
     cnvd2s(name,&sau);
     senddpk(chan,"TSGVGAPI",3,&sau,sizeof(INT),&n,NULL);
}

VOID EXPORT
cs_send_info(INT chan,CHAR *name)   /* send the text in the prf buffer */
{
     struct saunam sau;

     stpans(prfbuf);
     cnvd2s(name,&sau);
     senddpk(chan,"TSGVGAPI",3,&sau,-1,prfbuf,NULL);
     clrprf();
}

VOID EXPORT
cs_send_command(INT chan,CHAR *name)
{
     struct saunam sau;

     cnvd2s(name,&sau);
     senddpk(chan,"TSGVGAPI",3,&sau,0,NULL,NULL);
     clrprf();
}

VOID
log_error(CHAR *text)
{
     shocst("TSGVGAPI Error Log","%s:%s",nctime(now()),text);
}

CHAR *
cut_text(CHAR *text,INT start,INT length)
{
     CHAR *copy;
     INT i,n;

     copy=alczer(length+1);
     for (n=0,i=start ; i < start+length ; i++,n++) {
          copy[n]=text[i];
     }
     copy[n]='\0';
     return(copy);
}

INT
count_active(VOID)                  /* games that are not deleted */
{
     INT i,n;

     i=0;
     n=0;
     while (i < ngames) {
          if (games[i].num > 0 && !(games[i].flags&GFDEL)) {
               n++;
          }
          i++;
     }
     return(n);
}
