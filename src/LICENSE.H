/* LICENSE.H: the vendor's activation check, included by TSGVGAPI.C.
 * Private: do not publish or commit this file. */
#define LETTER    'A'
#define RC_START  10
#define RC_ADD    -7
#define DEMDAYS   30

INT EXPORT
chk_reg(VOID)                       /* 0: registered, > 0: demo, < 0: no valid code */
{
     INT key,month,day,rc;
     CHAR want[8];
     CHAR *code;
     CHAR num[6];
     INT i;

     setmbk(vpmb);
     code=stgopt(ACTCOD);
     key=(code[1]-LETTER)/2;
     month=code[0]-LETTER-key;
     if (month <= 12) {
          day=code[9]-LETTER;
     }
     else {
          day=0;
     }
     for (i=0 ; i < 8 ; i++) {
          rc=bturno[i]+key+month+(RC_START-i)-day+RC_ADD;
          want[i]=rc%10+'0';
     }
     rc=0;
     for (i=0 ; i < 8 ; i++) {
          if (day == 0) {
               if (want[i] != code[i+2]) {
                    rc=1;
               }
          }
          else {
               if (i < 7) {
                    if (want[i+1] != code[i+2]) {
                         rc=1;
                    }
               }
          }
     }
     if (rc == 0) {
          if (day > 0) {
               i=(today()>>5)&15;
               if (month == i) {
                    i=day-(today()&31);
                    if (i == 0) {
                         rc=-1;
                    }
                    else {
                         rc=i;
                    }
               }
               else {
                    switch (month) {
                    case 1:
                         if (i > 1 && i < 11) {
                              rc=-1;
                         }
                         break;
                    case 2:
                         if (i > 2 && i < 12) {
                              rc=-1;
                         }
                         break;
                    case 3:
                         if (i > 3) {
                              rc=-1;
                         }
                         break;
                    case 12:
                         if (i < 10) {
                              rc=-1;
                         }
                         break;
                    default:
                         if (i > month || i < month-2) {
                              rc=-1;
                         }
                         break;
                    }
                    if (rc != -1) {
                         rc=DEMDAYS;
                    }
               }
               if (rc == 1) {
                    rc=-1;
               }
          }
          else {
               rc=0;
          }
     }
     else {
          rc=-1;
     }
     if (rc > 0) {
          memset(expdat,0,100);
          itoa(month,num,10);
          strcpy(expdat,num);
          expdat[strlen(expdat)]='/';
          expdat[strlen(expdat)]='\0';
          itoa(day,num,10);
          strcat(expdat,num);
     }
     return(rc);
}
