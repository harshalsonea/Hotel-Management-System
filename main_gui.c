/* HOTEL VAJ - Duo 02
 * Standalone C / Win32 / MySQL 8.4 source.
 * Build main_gui.c as the only production translation unit.
 * New schema: hotel_vaj; run sql/01_schema.sql and 02_seed.sql.
 * Test with fictional data. Do not run the console and GUI writers together.
 * Windows build and live MySQL operation tests are still required.
 */
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#ifndef VAJ_CORE_ONLY
#include <windows.h>
#include <commctrl.h>
#endif
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>


/* ========== shared/util.h ========== */
#define MAX_NIGHTS 366
#define ERR_LEN 512
int parse_date(const char *s, int *day);
void format_date(int day, char out[11]);
int valid_range(const char *a,const char *b,int *start,int *end);
int parse_number(const char *s,long long low,long long high,long long *out);
int id_ok(const char *s);
int valid_text(const char *s,size_t max);
void money(long long p,char *out,size_t n);


/* ========== shared/db.h ========== */
typedef struct {MYSQL *conn; char error[ERR_LEN]; unsigned long long last_id, affected;} DB;
typedef struct {size_t count,cols;char ***rows;char **names;} Result;
int db_open(DB *db,const char *host,const char *user,const char *pw,unsigned int port);
void db_close(DB *db);
int db_exec(DB *db,const char *sql,int n,const char *const *args);
int db_rows(DB *db,Result *r,const char *sql,int n,const char *const *args);
void result_free(Result *r);
int db_begin(DB *db);
int db_commit(DB *db);
int db_abort(DB *db,const char *why);
int db_fail(DB *db,const char *why);
int db_audit(DB *db,const char *stay,const char *action,const char *detail);


/* ========== src/a/stay.h ========== */
typedef struct {unsigned char cell[MAX_NIGHTS];int start,end;} NightArray;
typedef struct {char room[24],arrival[11],departure[11],stay_id[24],party[8];} Draft;
typedef struct {Draft items[32];size_t count;} DraftStack;
void night_init(NightArray *a,int start,int end);
int night_mark(NightArray *a,int day);
int night_available(const NightArray *a);
int draft_push(DraftStack *s,const Draft *d);
int draft_pop(DraftStack *s,Draft *d);
int stay_rate(DB *d,const char *type,const char *effective,const char *paise);
int stay_search(DB *d,const char *arrival,const char *departure,const char *party,Result *out);
int stay_reserve(DB *d,const char *code,const char *guest,const char *arrival,const char *departure,const char *party,char id[24]);
int stay_move(DB *d,const char *id,const char *code,const char *arrival,const char *departure,const char *party);
int stay_cancel(DB *d,const char *id);
int stay_get_room(DB *d,const char *code,Result *r);
int stay_load_nights(DB *d,const char *room,const char *a,const char *b,const char *ignore,NightArray *grid);
int stay_rate_on(DB *d,const char *type,const char *date,char out[32]);
int stay_list(DB *d,const char *filter,Result *r);


/* ========== src/b/guest.h ========== */
typedef struct ChargeNode {long long amount;struct ChargeNode *next;} ChargeNode;
typedef struct QueueNode {char id[24];struct QueueNode *next;} QueueNode;
typedef struct {QueueNode *head,*tail;} CleaningQueue;
int ledger_append(ChargeNode **head,long long amount);
int ledger_total(ChargeNode *head,long long *out);
void ledger_free(ChargeNode *head);
int queue_push(CleaningQueue *q,const char *id);
int queue_pop(CleaningQueue *q,char id[24]);
void queue_free(CleaningQueue *q);
int guest_checkin(DB *d,const char *id);
int guest_reverse(DB *d,const char *id,const char *charge);
int guest_payment(DB *d,const char *id,const char *receipt,const char *amount);
int guest_bill(DB *d,const char *id,long long *night,long long *extras,long long *paid,long long *balance);
int guest_settle(DB *d,const char *id);
int guest_inspect(DB *d,const char *cleaning_id,const char *decision);
int guest_reopen(DB *d,const char *room);
int guest_recover_cleaning(DB *d,unsigned long long *count);
int guest_queue(DB *d,CleaningQueue *q);
int guest_list(DB *d,const char *filter,Result *r);


/* ========== shared/ui.h ========== */
#define FIELD_COUNT 9
#define FIELD_SIZE 128
typedef struct {const char *name;const char *labels[FIELD_COUNT];} Action;
typedef struct {Result table;char message[512];int has_table;} View;
typedef struct {char (*fields)[FIELD_SIZE];View *view;} Form;
extern const Action stay_actions[];
extern const size_t stay_action_count;
extern const Action guest_actions[];
extern const size_t guest_action_count;
extern const Action report_actions[];
extern const size_t report_action_count;
int stay_action(DB *d,int action,Form *f);
int guest_action(DB *d,int action,Form *f);
int report_action(DB *d,int action,Form *f);
int view_query(DB *d,View *v,const char *sql,int n,const char *const *args);


/* ========== shared/util.c ========== */
static int leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int dim(int y,int m){static const int ds[]={31,28,31,30,31,30,31,31,30,31,30,31};return ds[m-1]+(m==2&&leap(y));}
int parse_date(const char *s,int *day){
 int y,m,d,n=0,i;
 if(!s||strlen(s)!=10||s[4]!='-'||s[7]!='-')return 0;
 for(i=0;i<10;i++)if(i!=4&&i!=7&&!isdigit((unsigned char)s[i]))return 0;
 if(sscanf(s,"%4d-%2d-%2d",&y,&m,&d)!=3||y<1900||y>9999||m<1||m>12||d<1||d>dim(y,m))return 0;
 for(i=1900;i<y;i++)n+=365+leap(i);
 for(i=1;i<m;i++)n+=dim(y,i);
 *day=n+d-1;return 1;
}
void format_date(int day,char out[11]){
 int y=1900,m=1,d;
 while(day>=365+leap(y)){day-=365+leap(y);y++;}
 while(day>=dim(y,m)){day-=dim(y,m);m++;}
 d=day+1;
 if(y>9999||day<0){memcpy(out,"0000-00-00",11);return;}
 out[0]=(char)('0'+y/1000);out[1]=(char)('0'+y/100%10);out[2]=(char)('0'+y/10%10);out[3]=(char)('0'+y%10);
 out[4]='-';out[5]=(char)('0'+m/10);out[6]=(char)('0'+m%10);
 out[7]='-';out[8]=(char)('0'+d/10);out[9]=(char)('0'+d%10);out[10]=0;
}
int valid_range(const char *a,const char *b,int *start,int *end){return parse_date(a,start)&&parse_date(b,end)&&*end>*start&&*end-*start<=MAX_NIGHTS;}
int parse_number(const char *s,long long low,long long high,long long *out){char *end;long long x;if(!s||!*s||isspace((unsigned char)*s))return 0;errno=0;x=strtoll(s,&end,10);if(errno||*end||x<low||x>high)return 0;*out=x;return 1;}
int valid_text(const char *s,size_t max){if(!s||!*s||strlen(s)>max)return 0;for(;*s;s++)if(iscntrl((unsigned char)*s))return 0;return 1;}
void money(long long p,char *out,size_t n){unsigned long long a=p<0?0ULL-(unsigned long long)p:(unsigned long long)p;snprintf(out,n,"%sRs %llu.%02llu",p<0?"-":"",a/100,a%100);}

int id_ok(const char *s){long long n;return parse_number(s,1,2147483647,&n);}


/* ========== shared/db.c ========== */
typedef struct {MYSQL_STMT *st;MYSQL_BIND *b;unsigned long *len;} Prep;
static char *copy_text(const char *s){size_t n=strlen(s)+1;char *v=malloc(n);if(v)memcpy(v,s,n);return v;}
int db_fail(DB *d,const char *why){snprintf(d->error,sizeof d->error,"%s",why);return 0;}
int db_open(DB *d,const char *host,const char *user,const char *pw,unsigned int port){
 memset(d,0,sizeof *d);
 d->conn=mysql_init(NULL);if(!d->conn)return db_fail(d,"MySQL initialization failed.");
 if(!mysql_real_connect(d->conn,host,user,pw,"hotel_vaj",port,NULL,0)){
  db_fail(d,mysql_error(d->conn));db_close(d);return 0;
 }
 if(mysql_set_character_set(d->conn,"utf8mb4")){db_fail(d,mysql_error(d->conn));db_close(d);return 0;}
 return 1;
}
void db_close(DB *d){if(d->conn)mysql_close(d->conn);d->conn=NULL;}
static void prep_free(Prep *p){if(p->st)mysql_stmt_close(p->st);free(p->b);free(p->len);memset(p,0,sizeof *p);}
static int prep(DB *d,Prep *p,const char *sql,int n,const char *const *args){
 int i;memset(p,0,sizeof *p);p->st=mysql_stmt_init(d->conn);if(!p->st)return db_fail(d,"Statement allocation failed");
 if(mysql_stmt_prepare(p->st,sql,(unsigned long)strlen(sql)))goto fail;
 if(mysql_stmt_param_count(p->st)!=(unsigned long)n){prep_free(p);return db_fail(d,"Parameter count mismatch");}
 if(n){
  p->b=calloc((size_t)n,sizeof *p->b);p->len=calloc((size_t)n,sizeof *p->len);
  if(!p->b||!p->len){prep_free(p);return db_fail(d,"Out of memory");}
  for(i=0;i<n;i++){p->b[i].buffer_type=args[i]?MYSQL_TYPE_STRING:MYSQL_TYPE_NULL;p->b[i].buffer=(void*)args[i];p->len[i]=args[i]?(unsigned long)strlen(args[i]):0;p->b[i].buffer_length=p->len[i];p->b[i].length=&p->len[i];}
  if(mysql_stmt_bind_param(p->st,p->b))goto fail;
 }
 if(mysql_stmt_execute(p->st))goto fail;
 d->last_id=mysql_stmt_insert_id(p->st);d->affected=mysql_stmt_affected_rows(p->st);return 1;
fail:{
 char message[ERR_LEN];
 snprintf(message,sizeof message,"MySQL %u: %.350s [%.90s]",
          mysql_stmt_errno(p->st),mysql_stmt_error(p->st),sql);
 db_fail(d,message);prep_free(p);return 0;
}
}
int db_exec(DB *d,const char *sql,int n,const char *const *args){Prep p;if(!prep(d,&p,sql,n,args))return 0;prep_free(&p);return 1;}
void result_free(Result *r){size_t i,j;for(i=0;i<r->count;i++){for(j=0;j<r->cols;j++)free(r->rows[i][j]);free(r->rows[i]);}free(r->rows);if(r->names){for(j=0;j<r->cols;j++)free(r->names[j]);free(r->names);}memset(r,0,sizeof *r);}
int db_rows(DB *d,Result *r,const char *sql,int n,const char *const *args){
 Prep p;MYSQL_RES *meta=NULL;MYSQL_FIELD *fields;MYSQL_BIND *b=NULL;unsigned long *len=NULL;char (*buf)[1024]=NULL;size_t j;int rc,ok=0;
 memset(r,0,sizeof *r);if(!prep(d,&p,sql,n,args))return 0;
 meta=mysql_stmt_result_metadata(p.st);if(!meta){db_fail(d,"Expected a result set");goto done;}
 r->cols=mysql_num_fields(meta);fields=mysql_fetch_fields(meta);
 b=calloc(r->cols,sizeof *b);len=calloc(r->cols,sizeof *len);buf=calloc(r->cols,sizeof *buf);r->names=calloc(r->cols,sizeof *r->names);
 if(!b||!len||!buf||!r->names)goto oom;
 for(j=0;j<r->cols;j++){r->names[j]=copy_text(fields[j].name);if(!r->names[j])goto oom;b[j].buffer_type=MYSQL_TYPE_STRING;b[j].buffer=buf[j];b[j].buffer_length=sizeof buf[j];b[j].length=&len[j];}
 if(mysql_stmt_bind_result(p.st,b)||mysql_stmt_store_result(p.st))goto sqlfail;
 for(;;){
  memset(buf,0,r->cols*sizeof *buf);memset(len,0,r->cols*sizeof *len);rc=mysql_stmt_fetch(p.st);
  if(rc==MYSQL_NO_DATA)break;
  if(rc==MYSQL_DATA_TRUNCATED){db_fail(d,"Result field exceeds 1023 characters");goto done;}
  if(rc)goto sqlfail;
  for(j=0;j<r->cols;j++){if(len[j]>=sizeof buf[j]){db_fail(d,"Result field too large");goto done;}buf[j][len[j]]=0;}
  char ***grown=realloc(r->rows,(r->count+1)*sizeof *grown);if(!grown)goto oom;r->rows=grown;
  r->rows[r->count]=calloc(r->cols,sizeof(char*));if(!r->rows[r->count])goto oom;
  r->count++;
  for(j=0;j<r->cols;j++){r->rows[r->count-1][j]=copy_text(buf[j]);if(!r->rows[r->count-1][j])goto oom;}
 }
 ok=1;goto done;
 oom:db_fail(d,"Out of memory");goto done;
 sqlfail:db_fail(d,mysql_stmt_error(p.st));
 done:free(b);free(len);free(buf);if(meta)mysql_free_result(meta);prep_free(&p);if(!ok)result_free(r);return ok;
}
int db_begin(DB *d){
 Result r;
 /* Transaction control must use the normal MySQL command protocol.
    Keep prepared statements for SQL containing user-provided values. */
 if(mysql_query(d->conn,"START TRANSACTION"))
  return db_fail(d,mysql_error(d->conn));
 if(!db_rows(d,&r,"SELECT id FROM operation_guard WHERE id=1 FOR UPDATE",0,NULL))return db_abort(d,NULL);
 if(r.count!=1){result_free(&r);return db_abort(d,"Operation guard missing. Run the schema script.");}
 result_free(&r);return 1;
}
int db_abort(DB *d,const char *why){char tmp[ERR_LEN];snprintf(tmp,sizeof tmp,"%s",why?why:d->error);mysql_rollback(d->conn);return db_fail(d,tmp);}
int db_commit(DB *d){if(mysql_commit(d->conn))return db_abort(d,mysql_error(d->conn));return 1;}
/* New isolated schema uses explicit audit inserts, not triggers. */
int db_audit(DB *d,const char *stay,const char *action,const char *detail){
 return db_exec(d,"INSERT INTO audit_log(stay_id,action,details) VALUES(?,?,?)",3,(const char*[]){stay,action,detail});
}

/* Parse exact decimal rupees, without floating-point rounding. */
static int rupees(const char *s,long long max_p,char out[32]){
 unsigned long long whole=0,frac=0;int digits=0;
 if(!s||!isdigit((unsigned char)*s))return 0;
 while(isdigit((unsigned char)*s)){if(whole>(unsigned long long)max_p/100)return 0;whole=whole*10+(*s++-'0');}
 if(*s=='.'){s++;while(isdigit((unsigned char)*s)&&digits<2){frac=frac*10+(*s++-'0');digits++;}if(!digits)return 0;if(digits==1)frac*=10;}
 if(*s||whole>(unsigned long long)max_p/100||whole*100+frac>(unsigned long long)max_p)return 0;
 snprintf(out,32,"%llu",whole*100+frac);return 1;
}
static int yesno(const char *s){return !strcmp(s,"YES")||!strcmp(s,"NO");}
static int food_ok(const char *s){return !strcmp(s,"NONE")||!strcmp(s,"VEG")||!strcmp(s,"NONVEG")||!strcmp(s,"BOTH");}
static const char *flag(const char *s){return !strcmp(s,"YES")?"1":"0";}
/* ========== src/a/stay_ds.c ========== */
void night_init(NightArray *a,int start,int end){memset(a,0,sizeof *a);a->start=start;a->end=end;}
int night_mark(NightArray *a,int day){if(day<a->start||day>=a->end||day-a->start>=MAX_NIGHTS)return 0;a->cell[day-a->start]=1;return 1;}
int night_available(const NightArray *a){int i;if(a->end<=a->start||a->end-a->start>MAX_NIGHTS)return 0;for(i=0;i<a->end-a->start;i++)if(a->cell[i])return 0;return 1;}
int draft_push(DraftStack *s,const Draft *d){if(s->count>=32)return 0;s->items[s->count++]=*d;return 1;}
int draft_pop(DraftStack *s,Draft *d){if(!s->count)return 0;*d=s->items[--s->count];return 1;}


/* ========== src/a/stay_db.c ========== */
int stay_get_room(DB *d,const char *code,Result *r){return db_rows(d,r,"SELECT r.id,r.code,t.name AS type,t.capacity,r.status FROM rooms r JOIN room_types t ON t.id=r.type_id WHERE r.code=?",1,(const char*[]){code});}
int stay_load_nights(DB *d,const char *room,const char *a,const char *b,const char *ignore,NightArray *grid){
 Result r;int x,y,day;size_t i;
 if(!valid_range(a,b,&x,&y))return db_fail(d,"Invalid dates: use YYYY-MM-DD; 1 to 366 nights.");
 night_init(grid,x,y);
 if(!db_rows(d,&r,"SELECT day_on FROM nights WHERE active=1 AND room_id=? AND day_on>=? AND day_on<? AND stay_id<>?",4,(const char*[]){room,a,b,ignore}))return 0;
 for(i=0;i<r.count;i++){if(!parse_date(r.rows[i][0],&day)||!night_mark(grid,day)){result_free(&r);return db_fail(d,"Invalid stored night");}}
 result_free(&r);return 1;
}
int stay_rate_on(DB *d,const char *type,const char *date,char out[32]){
 Result r;if(!db_rows(d,&r,"SELECT rr.price_p FROM room_rates rr JOIN room_types t ON t.id=rr.type_id WHERE t.name=? AND rr.effective_date<=? ORDER BY rr.effective_date DESC LIMIT 1",2,(const char*[]){type,date}))return 0;
 if(!r.count){result_free(&r);return db_fail(d,"No effective room rate for one or more nights.");}
 snprintf(out,32,"%s",r.rows[0][0]);result_free(&r);return 1;
}
int stay_list(DB *d,const char *filter,Result *r){
 return db_rows(d,r,"SELECT s.id AS stay_id,r.code,s.guest_ref,s.arrival,s.departure,s.state,s.party_size AS party FROM stays s JOIN rooms r ON r.id=s.room_id WHERE CONCAT(s.id,' ',r.code,' ',s.guest_ref,' ',s.state) LIKE CONCAT('%',?,'%') ORDER BY s.id DESC",1,(const char*[]){filter});
}


/* ========== src/a/stay_core.c ========== */
#define ARGS(...) (const char*[]){__VA_ARGS__}
static int room_register_or_update(DB *d,char (*a)[FIELD_SIZE],int update){
 long long floor;Result r;
 if(!valid_text(a[0],20)||!parse_number(a[1],1,99,&floor)||!valid_text(a[2],50)||
    !yesno(a[3])||!yesno(a[4])||!food_ok(a[5])||!yesno(a[6]))
  return db_fail(d,"Enter code, floor 1-99, room type, YES/NO flags and NONE/VEG/NONVEG/BOTH food.");
 if(!db_begin(d))return 0;
 if(!db_rows(d,&r,"SELECT f.type_id FROM floors f JOIN room_types t ON t.id=f.type_id WHERE f.floor_no=? AND t.name=?",2,ARGS(a[1],a[2])))return db_abort(d,NULL);
 if(r.count!=1){result_free(&r);return db_abort(d,"This floor is reserved for a different room category. Use Floor management.");}
 char type_id[24];snprintf(type_id,sizeof type_id,"%s",r.rows[0][0]);result_free(&r);
 if(update){
  if(!db_rows(d,&r,"SELECT id FROM rooms WHERE code=? AND status='AVAILABLE' AND NOT EXISTS(SELECT 1 FROM stays WHERE room_id=rooms.id AND state IN('CONFIRMED','CHECKED_IN'))",1,ARGS(a[0])))return db_abort(d,NULL);
  if(r.count!=1){result_free(&r);return db_abort(d,"Room must be available and have no active reservations to edit.");}
  result_free(&r);
  if(!db_exec(d,"UPDATE rooms SET floor_no=?,type_id=?,couple_friendly=?,bathtub=?,food=?,extra_bed=? WHERE code=?",7,ARGS(a[1],type_id,flag(a[3]),flag(a[4]),a[5],flag(a[6]),a[0])))return db_abort(d,NULL);
 }else if(!db_exec(d,"INSERT INTO rooms(code,floor_no,type_id,couple_friendly,bathtub,food,extra_bed) VALUES(?,?,?,?,?,?,?)",7,ARGS(a[0],a[1],type_id,flag(a[3]),flag(a[4]),a[5],flag(a[6]))))return db_abort(d,NULL);
 if(!db_audit(d,NULL,update?"ROOM_UPDATE":"ROOM_REGISTER",a[0]))return db_abort(d,NULL);
 return db_commit(d);
}
int stay_rate(DB *d,const char *type,const char *effective,const char *paise){
 int day;long long p;if(!valid_text(type,50)||!parse_date(effective,&day)||!parse_number(paise,0,1000000000LL,&p))return db_fail(d,"Enter type, effective date and 0-1000000000 paise.");
 if(!db_begin(d))return 0;
 if(!db_exec(d,"INSERT INTO room_rates(type_id,effective_date,price_p) VALUES((SELECT id FROM room_types WHERE name=?),?,?)",3,ARGS(type,effective,paise))||!db_audit(d,NULL,"RATE_REGISTER",type))return db_abort(d,NULL);
 return db_commit(d);
}
int stay_search(DB *d,const char *a,const char *b,const char *party,Result *out){
 int x,y;long long p;size_t i,j=0,k;NightArray grid;
 memset(out,0,sizeof *out);
 if(!valid_range(a,b,&x,&y)||!parse_number(party,1,100,&p))return db_fail(d,"Enter valid dates (1-366 nights) and party size 1-100.");
 if(!db_rows(d,out,"SELECT r.id,r.code,t.name AS type,t.capacity,r.status FROM rooms r JOIN room_types t ON t.id=r.type_id WHERE r.status='AVAILABLE' AND t.capacity>=? ORDER BY r.code",1,ARGS(party)))return 0;
 for(i=0;i<out->count;i++){
  if(!stay_load_nights(d,out->rows[i][0],a,b,"0",&grid))goto fail;
  if(night_available(&grid)){
   if(j!=i){char **tmp=out->rows[j];out->rows[j]=out->rows[i];out->rows[i]=tmp;}
   j++;
  }
 }
 for(i=j;i<out->count;i++){for(k=0;k<out->cols;k++)free(out->rows[i][k]);free(out->rows[i]);}
 out->count=j;return 1;
 fail:result_free(out);return 0;
}
static int arrival_ok(DB *d,const char *a){
 Result r;int ok;
 if(!db_rows(d,&r,"SELECT CAST(? AS DATE)>=CURRENT_DATE()",1,ARGS(a)))return 0;
 ok=r.count==1&&!strcmp(r.rows[0][0],"1");result_free(&r);
 return ok?1:db_fail(d,"Arrival cannot be earlier than today.");
}
static int room_ready(DB *d,const char *code,long long p,Result *r){
 if(!stay_get_room(d,code,r))return 0;
 if(r->count!=1||atoll(r->rows[0][3])<p||strcmp(r->rows[0][4],"AVAILABLE")!=0){result_free(r);return db_fail(d,"Room not found, insufficient capacity or not inspected/available.");}
 return 1;
}
static int allocate(DB *d,const char *id,const char *room,const char *type,int start,int end){
 int i;char day[11],price[32];Result r;
 for(i=start;i<end;i++){
  format_date(i,day);
  if(!db_rows(d,&r,"SELECT id FROM nights WHERE active=1 AND stay_id=? AND room_id=? AND day_on=?",3,ARGS(id,room,day)))return 0;
  if(r.count){result_free(&r);continue;}result_free(&r);
  if(!stay_rate_on(d,type,day,price)||!db_exec(d,"INSERT INTO nights(stay_id,room_id,day_on,price_p) VALUES(?,?,?,?)",4,ARGS(id,room,day,price)))return 0;
 }
 return 1;
}
int stay_reserve(DB *d,const char *code,const char *guest,const char *a,const char *b,const char *party,char id[24]){
 int x,y;long long p;Result room;NightArray grid;char detail[256];
 id[0]=0;
 if(!valid_range(a,b,&x,&y)||!parse_number(party,1,100,&p)||!valid_text(code,20)||!valid_text(guest,100))return db_fail(d,"Enter guest, room, valid dates and party size.");
 if(!arrival_ok(d,a))return 0;
 if(!db_begin(d))return 0;
 if(!room_ready(d,code,p,&room))return db_abort(d,NULL);
 const char *rid=room.rows[0][0],*type=room.rows[0][2];
 if(!stay_load_nights(d,rid,a,b,"0",&grid))goto fail;
 if(!night_available(&grid)){db_fail(d,"Rejected: overlapping reservation.");goto fail;}
 if(!db_exec(d,"INSERT INTO stays(room_id,guest_ref,party_size,arrival,departure,state) VALUES(?,?,?,?,?,'CONFIRMED')",5,ARGS(rid,guest,party,a,b)))goto fail;
 snprintf(id,24,"%llu",d->last_id);
 if(!allocate(d,id,rid,type,x,y))goto fail;
 snprintf(detail,sizeof detail,"%s %s to %s, party %s",code,a,b,party);
 if(!db_audit(d,id,"RESERVE",detail))goto fail;
 result_free(&room);if(db_commit(d))return 1;id[0]=0;return 0;
 fail:result_free(&room);id[0]=0;return db_abort(d,NULL);
}
int stay_move(DB *d,const char *id,const char *code,const char *a,const char *b,const char *party_text){
 int x,y;long long party;NightArray grid;Result old,room;char detail[256];
 if(!id_ok(id)||!valid_text(code,20)||!valid_range(a,b,&x,&y)||!parse_number(party_text,1,100,&party))return db_fail(d,"Enter booking ID, room code, valid dates and guest count.");
 if(!arrival_ok(d,a))return 0;
 if(!db_begin(d))return 0;
 if(!db_rows(d,&old,"SELECT s.room_id,s.arrival,s.departure,s.state,s.party_size,r.code FROM stays s JOIN rooms r ON r.id=s.room_id WHERE s.id=?",1,ARGS(id)))return db_abort(d,NULL);
 if(!old.count||strcmp(old.rows[0][3],"CONFIRMED")){result_free(&old);return db_abort(d,"Only a confirmed stay with a valid party can be moved.");}
 if(!room_ready(d,code,party,&room)){result_free(&old);return db_abort(d,NULL);}
 const char *rid=room.rows[0][0],*type=room.rows[0][2];
 if(!stay_load_nights(d,rid,a,b,id,&grid))goto fail;
 if(!night_available(&grid)){db_fail(d,"Replacement overlaps another stay. Original booking retained.");goto fail;}
 if(!allocate(d,id,rid,type,x,y))goto fail;
 if(!db_exec(d,"UPDATE nights SET active=0 WHERE active=1 AND stay_id=? AND (room_id<>? OR day_on<? OR day_on>=?)",4,ARGS(id,rid,a,b))||
 !db_exec(d,"UPDATE stays SET room_id=?,arrival=?,departure=?,party_size=? WHERE id=?",5,ARGS(rid,a,b,party_text,id)))goto fail;
 snprintf(detail,sizeof detail,"%s %s/%s => %s %s/%s",old.rows[0][5],old.rows[0][1],old.rows[0][2],code,a,b);
 if(!db_audit(d,id,"MOVE",detail))goto fail;
 result_free(&old);result_free(&room);return db_commit(d);
 fail:result_free(&old);result_free(&room);return db_abort(d,NULL);
}
int stay_cancel(DB *d,const char *id){
 Result r;char detail[256];if(!id_ok(id))return db_fail(d,"Invalid stay ID.");
 if(!db_begin(d))return 0;
 if(!db_rows(d,&r,"SELECT arrival,departure FROM stays WHERE id=? AND state='CONFIRMED' AND arrival>=CURRENT_DATE()",1,ARGS(id)))return db_abort(d,NULL);
 if(!r.count){result_free(&r);return db_abort(d,"Only confirmed reservations arriving today or later can be cancelled.");}
 snprintf(detail,sizeof detail,"Released %s to %s",r.rows[0][0],r.rows[0][1]);result_free(&r);
 if(!db_exec(d,"UPDATE nights SET active=0 WHERE stay_id=? AND active=1",1,ARGS(id))||!db_exec(d,"UPDATE stays SET state='CANCELLED' WHERE id=?",1,ARGS(id))||!db_audit(d,id,"CANCEL",detail))return db_abort(d,NULL);
 return db_commit(d);
}


/* ========== src/b/guest_ds.c ========== */
int ledger_append(ChargeNode **head,long long amount){
 ChargeNode *n=malloc(sizeof *n),**cur=head;if(!n)return 0;
 n->amount=amount;n->next=NULL;while(*cur)cur=&(*cur)->next;*cur=n;return 1;
}
int ledger_total(ChargeNode *h,long long *out){
 long long s=0;for(;h;h=h->next){if((h->amount>0&&s>LLONG_MAX-h->amount)||(h->amount<0&&s<LLONG_MIN-h->amount))return 0;s+=h->amount;}*out=s;return 1;
}
void ledger_free(ChargeNode *h){while(h){ChargeNode *n=h->next;free(h);h=n;}}
int queue_push(CleaningQueue *q,const char *id){
 QueueNode *n=malloc(sizeof *n);if(!n)return 0;snprintf(n->id,sizeof n->id,"%s",id);n->next=NULL;
 if(q->tail)q->tail->next=n;else q->head=n;q->tail=n;return 1;
}
int queue_pop(CleaningQueue *q,char id[24]){
 QueueNode *n=q->head;if(!n)return 0;memcpy(id,n->id,24);q->head=n->next;if(!q->head)q->tail=NULL;free(n);return 1;
}
void queue_free(CleaningQueue *q){char id[24];while(queue_pop(q,id)){}}


/* ========== src/b/guest_db.c ========== */
int guest_bill(DB *d,const char *id,long long *night,long long *extras,long long *paid,long long *balance){
 Result r;ChargeNode *h=NULL;size_t i;long long n,e,p,v,expected,actual;
 if(!db_rows(d,&r,"SELECT COALESCE((SELECT SUM(n.price_p) FROM nights n WHERE n.stay_id=s.id AND n.room_id=s.room_id AND n.day_on>=s.arrival AND n.day_on<s.departure AND n.id=(SELECT MAX(n2.id) FROM nights n2 WHERE n2.stay_id=n.stay_id AND n2.room_id=n.room_id AND n2.day_on=n.day_on)),0),COALESCE((SELECT SUM(amount_p) FROM payments WHERE stay_id=s.id),0),DATEDIFF(s.departure,s.arrival),(SELECT COUNT(*) FROM nights n WHERE n.stay_id=s.id AND n.room_id=s.room_id AND n.day_on>=s.arrival AND n.day_on<s.departure AND n.id=(SELECT MAX(n2.id) FROM nights n2 WHERE n2.stay_id=n.stay_id AND n2.room_id=n.room_id AND n2.day_on=n.day_on)) FROM stays s WHERE s.id=? AND s.state IN ('CONFIRMED','CHECKED_IN','CHECKED_OUT')",1,(const char*[]){id}))return 0;
 if(r.count!=1||!parse_number(r.rows[0][0],0,LLONG_MAX,&n)||!parse_number(r.rows[0][1],0,LLONG_MAX,&p)||!parse_number(r.rows[0][2],1,MAX_NIGHTS,&expected)||!parse_number(r.rows[0][3],1,MAX_NIGHTS,&actual)||expected!=actual){result_free(&r);return db_fail(d,"Stay not found, cancelled, or nightly snapshots incomplete.");}result_free(&r);
 if(!db_rows(d,&r,"SELECT amount_p FROM charges WHERE stay_id=? ORDER BY id",1,(const char*[]){id}))return 0;
 for(i=0;i<r.count;i++)if(!parse_number(r.rows[i][0],LLONG_MIN,LLONG_MAX,&v)||!ledger_append(&h,v)){result_free(&r);ledger_free(h);return db_fail(d,"Invalid or oversized charge ledger.");}
 result_free(&r);if(!ledger_total(h,&e)){ledger_free(h);return db_fail(d,"Charge overflow.");}ledger_free(h);
 if(e<0||n>LLONG_MAX-e)return db_fail(d,"Invalid combined total.");
 *night=n;*extras=e;*paid=p;*balance=n+e-p;return 1;
}
int guest_queue(DB *d,CleaningQueue *q){
 Result r;size_t i;memset(q,0,sizeof *q);
 if(!db_rows(d,&r,"SELECT c.id FROM cleaning c JOIN rooms r ON r.id=c.room_id WHERE c.state IN ('PENDING','CLEANING') AND r.status='CLEANING' ORDER BY c.id",0,NULL))return 0;
 for(i=0;i<r.count;i++)if(!queue_push(q,r.rows[i][0])){queue_free(q);result_free(&r);return db_fail(d,"Queue allocation failed.");}
 result_free(&r);return 1;
}
int guest_list(DB *d,const char *filter,Result *r){
 return db_rows(d,r,"SELECT s.id AS stay_id,r.code,s.guest_ref,s.state,s.arrival,s.departure FROM stays s JOIN rooms r ON r.id=s.room_id WHERE CONCAT(s.id,' ',r.code,' ',s.guest_ref,' ',s.state) LIKE CONCAT('%',?,'%') ORDER BY s.id DESC",1,(const char*[]){filter});
}


/* ========== src/b/guest_core.c ========== */

static int state(DB *d,const char *id,const char *expected,Result *r){
 if(!db_rows(d,r,"SELECT s.state,s.room_id,r.status,IF(s.arrival<=CURRENT_DATE() AND s.departure>CURRENT_DATE(),1,0) FROM stays s JOIN rooms r ON r.id=s.room_id WHERE s.id=? FOR UPDATE",1,ARGS(id)))return 0;
 if(r->count!=1||strcmp(r->rows[0][0],expected)){result_free(r);return db_fail(d,"Stay not found or status does not allow action.");}return 1;
}
static int checked(DB *d,const char *id){Result r;if(!state(d,id,"CHECKED_IN",&r))return 0;result_free(&r);return 1;}
int guest_checkin(DB *d,const char *id){
 Result r;if(!id_ok(id))return db_fail(d,"Invalid stay ID.");
 if(!db_begin(d))return 0;
 if(!state(d,id,"CONFIRMED",&r))return db_abort(d,NULL);
 if(strcmp(r.rows[0][3],"1")){result_free(&r);return db_abort(d,"Check-in requires arrival <= today < departure.");}
 if(strcmp(r.rows[0][2],"AVAILABLE")){result_free(&r);return db_abort(d,"Room is occupied, awaiting inspection or blocked for repair.");}
 if(!db_exec(d,"UPDATE rooms SET status='OCCUPIED' WHERE id=?",1,ARGS(r.rows[0][1]))||
 !db_exec(d,"UPDATE stays SET state='CHECKED_IN' WHERE id=?",1,ARGS(id))||!db_audit(d,id,"CHECK_IN","Confirmed and inspected room")){result_free(&r);return db_abort(d,NULL);}
 result_free(&r);return db_commit(d);
}
int guest_reverse(DB *d,const char *id,const char *charge){
 Result r;char v[40],kind[100];long long n,e,p,b,orig;
 if(!id_ok(id)||!id_ok(charge))return db_fail(d,"Enter stay ID and original charge ID.");
 if(!db_begin(d))return 0;
 if(!checked(d,id)||!guest_bill(d,id,&n,&e,&p,&b))return db_abort(d,NULL);
 if(!db_rows(d,&r,"SELECT c.amount_p FROM charges c LEFT JOIN charges x ON c.id=x.reversal_of WHERE c.id=? AND c.stay_id=? AND c.amount_p>0 AND x.id IS NULL",2,ARGS(charge,id)))return db_abort(d,NULL);
 if(r.count!=1||!parse_number(r.rows[0][0],1,100000000000LL,&orig)){result_free(&r);return db_abort(d,"Original charge not found or already reversed.");}result_free(&r);
 if(b<orig)return db_abort(d,"Reversal would create a credit balance; refund workflow not implemented.");
 snprintf(v,sizeof v,"%lld",-orig);snprintf(kind,sizeof kind,"Reversal of charge %s",charge);
 if(!db_exec(d,"INSERT INTO charges(stay_id,kind,amount_p,reversal_of) VALUES(?,?,?,?)",4,ARGS(id,kind,v,charge)))return db_abort(d,NULL);
 if(!db_audit(d,id,"REVERSE_EXTRA",kind))return db_abort(d,NULL);
 return db_commit(d);
}
int guest_payment(DB *d,const char *id,const char *receipt,const char *amount){
 long long v=0,n,e,p,b;char amount_text[32];Result r;
 if(!id_ok(id)||!valid_text(receipt,50)||(*amount&&!parse_number(amount,1,1000000000000LL,&v)))
  return db_fail(d,"Enter valid stay ID, unique receipt and positive amount (or leave blank to pay balance).");
 if(!db_begin(d))return 0;
 if(!db_rows(d,&r,"SELECT id FROM stays WHERE id=? AND state='CHECKED_IN' FOR UPDATE",1,ARGS(id)))return db_abort(d,NULL);
 if(r.count!=1){result_free(&r);return db_abort(d,"Check in the guest before recording payment.");}result_free(&r);
 if(!guest_bill(d,id,&n,&e,&p,&b))return db_abort(d,NULL);
 if(b<=0)return db_abort(d,"No outstanding balance.");
 if(!*amount)v=b;
 if(v>b)return db_abort(d,"Payment exceeds balance due. Leave amount blank to pay the exact balance.");
 snprintf(amount_text,sizeof amount_text,"%lld",v);
 if(!db_exec(d,"INSERT INTO payments(stay_id,ref,amount_p) VALUES(?,?,?)",3,ARGS(id,receipt,amount_text))||!db_audit(d,id,"PAYMENT",receipt))return db_abort(d,NULL);
 return db_commit(d);
}
int guest_settle(DB *d,const char *id){
 Result r;long long n,e,p,b;if(!id_ok(id))return db_fail(d,"Invalid stay ID.");
 if(!db_begin(d))return 0;
 if(!state(d,id,"CHECKED_IN",&r))return db_abort(d,NULL);
 if(strcmp(r.rows[0][2],"OCCUPIED")){result_free(&r);return db_abort(d,"Room must be occupied before checkout.");}
 if(!guest_bill(d,id,&n,&e,&p,&b)){result_free(&r);return db_abort(d,NULL);}
 if(b!=0){result_free(&r);return db_abort(d,"Checkout rejected: outstanding balance must be zero.");}
 if(!db_exec(d,"INSERT INTO cleaning(room_id,stay_id,state) VALUES(?,?,'PENDING')",2,ARGS(r.rows[0][1],id))){result_free(&r);return db_abort(d,NULL);}
 if(!db_exec(d,"UPDATE rooms SET status='CLEANING' WHERE id=?",1,ARGS(r.rows[0][1]))||
 !db_exec(d,"UPDATE stays SET state='CHECKED_OUT' WHERE id=?",1,ARGS(id))||
 !db_exec(d,"UPDATE nights SET active=0 WHERE stay_id=? AND day_on>=CURRENT_DATE() AND active=1",1,ARGS(id))||
 !db_audit(d,id,"CHECK_OUT","Cleaning queued exactly once")){result_free(&r);return db_abort(d,NULL);}
 result_free(&r);return db_commit(d);
}
int guest_inspect(DB *d,const char *cid,const char *decision){
 CleaningQueue q;char head[24];Result r;const char *room_status,*clean_status;
 if(!id_ok(cid)||(!decision|| (strcmp(decision,"PASS")&&strcmp(decision,"REPAIR"))))return db_fail(d,"Enter cleaning ID and PASS or REPAIR (uppercase).");
 room_status=!strcmp(decision,"PASS")?"AVAILABLE":"REPAIR";clean_status=!strcmp(decision,"PASS")?"INSPECTED":"REPAIR";
 if(!db_begin(d))return 0;
 if(!guest_queue(d,&q))return db_abort(d,NULL);
 int has=queue_pop(&q,head);queue_free(&q);
 if(!has||strcmp(head,cid))return db_abort(d,"Inspect the oldest pending cleaning ID first (FIFO).");
 if(!db_rows(d,&r,"SELECT c.room_id,c.stay_id FROM cleaning c JOIN rooms r ON r.id=c.room_id WHERE c.id=? AND c.state IN ('PENDING','CLEANING') AND r.status='CLEANING' FOR UPDATE",1,ARGS(cid)))return db_abort(d,NULL);
 if(r.count!=1){result_free(&r);return db_abort(d,"Cleaning entry no longer pending.");}
 if(!db_exec(d,"UPDATE cleaning SET state=?,inspected_at=CURRENT_TIMESTAMP WHERE id=?",2,ARGS(clean_status,cid))||
 !db_exec(d,"UPDATE rooms SET status=? WHERE id=?",2,ARGS(room_status,r.rows[0][0]))||
 !db_audit(d,r.rows[0][1],"INSPECT",decision)){result_free(&r);return db_abort(d,NULL);}
 result_free(&r);return db_commit(d);
}
int guest_reopen(DB *d,const char *room){
 if(!valid_text(room,20))return db_fail(d,"Enter room code.");
 if(!db_begin(d))return 0;
 if(!db_exec(d,"UPDATE rooms SET status='AVAILABLE' WHERE code=? AND status='REPAIR'",1,ARGS(room)))return db_abort(d,NULL);
 if(d->affected!=1)return db_abort(d,"No room awaiting repair.");
 if(!db_exec(d,"UPDATE cleaning c JOIN rooms r ON r.id=c.room_id SET c.state='INSPECTED',c.inspected_at=CURRENT_TIMESTAMP WHERE r.code=? AND c.state='REPAIR'",1,ARGS(room))||!db_audit(d,NULL,"REPAIR_COMPLETE",room))return db_abort(d,NULL);
 return db_commit(d);
}

/* Recovery for old console checkout records which did not queue cleaning. */
int guest_recover_cleaning(DB *d,unsigned long long *count){
 if(!db_begin(d))return 0;
 if(!db_exec(d,"INSERT INTO cleaning(room_id,stay_id,state) SELECT r.id,s.id,'PENDING' FROM rooms r JOIN stays s ON s.id=(SELECT MAX(s2.id) FROM stays s2 WHERE s2.room_id=r.id AND s2.state='CHECKED_OUT') WHERE r.status='CLEANING' AND NOT EXISTS (SELECT 1 FROM cleaning c WHERE c.stay_id=s.id) AND NOT EXISTS (SELECT 1 FROM cleaning c2 WHERE c2.room_id=r.id AND c2.state IN ('PENDING','CLEANING'))",0,NULL))return db_abort(d,NULL);
 *count=d->affected;
 return db_commit(d);
}


/* ========== shared/reports.c ========== */
int view_query(DB *d,View *v,const char *sql,int n,const char *const *args){
 v->has_table=db_rows(d,&v->table,sql,n,args);return v->has_table;
}
const Action report_actions[]={
 {"Night occupancy",{"From date YYYY-MM-DD","Until date YYYY-MM-DD (exclusive)"}},
 {"Unpaid stays",{"Room code / guest / stay ID filter"}},
 {"Cleaning delay",{"Minimum pending hours (0 or more)"}},
 {"All audit history",{"Stay ID (blank = all)"}}
};
const size_t report_action_count=sizeof report_actions/sizeof *report_actions;
int report_action(DB *d,int action,Form *f){
 char (*a)[FIELD_SIZE]=f->fields;View *v=f->view;int x,y;long long h;
 switch(action){
 case 0:if(!valid_range(a[0],a[1],&x,&y))return db_fail(d,"Invalid date range.");
 return view_query(d,v,"SELECT n.day_on,n.stay_id,r.code,s.state,n.price_p FROM nights n JOIN rooms r ON r.id=n.room_id JOIN stays s ON s.id=n.stay_id WHERE n.active=1 AND n.day_on>=? AND n.day_on<? ORDER BY n.day_on,r.code",2,ARGS(a[0],a[1]));
 case 1:return view_query(d,v,"SELECT * FROM (SELECT s.id AS stay_id,r.code,s.guest_ref,s.state,COALESCE((SELECT SUM(n.price_p) FROM nights n WHERE n.stay_id=s.id AND n.room_id=s.room_id AND n.day_on>=s.arrival AND n.day_on<s.departure AND n.id=(SELECT MAX(n2.id) FROM nights n2 WHERE n2.stay_id=n.stay_id AND n2.room_id=n.room_id AND n2.day_on=n.day_on)),0)+COALESCE((SELECT SUM(amount_p) FROM charges WHERE stay_id=s.id),0)-COALESCE((SELECT SUM(amount_p) FROM payments WHERE stay_id=s.id),0) AS balance_p FROM stays s JOIN rooms r ON r.id=s.room_id WHERE s.state IN ('CONFIRMED','CHECKED_IN','CHECKED_OUT')) AS u WHERE balance_p>0 AND CONCAT(stay_id,' ',code,' ',guest_ref) LIKE CONCAT('%',?,'%') ORDER BY stay_id",1,ARGS(a[0]));
 case 2:if(!parse_number(a[0],0,87600,&h))return db_fail(d,"Enter minimum pending hours (0-87600).");
 return view_query(d,v,"SELECT c.id AS cleaning_id,c.stay_id,r.code,c.created_at,TIMESTAMPDIFF(HOUR,c.created_at,CURRENT_TIMESTAMP) AS delay_hours FROM cleaning c JOIN rooms r ON r.id=c.room_id WHERE c.state IN ('PENDING','CLEANING') AND TIMESTAMPDIFF(HOUR,c.created_at,CURRENT_TIMESTAMP)>=? ORDER BY c.id",1,ARGS(a[0]));
 case 3:return view_query(d,v,"SELECT id,COALESCE(stay_id,0) AS stay_id,action,LEFT(COALESCE(details,''),500) AS details,created_at FROM audit_log WHERE (?='' OR stay_id=?) ORDER BY id DESC",2,ARGS(a[0],a[0]));
 default:return db_fail(d,"Unknown report");
 }
}


/* ========== Hotel VAJ floor and service extensions ========== */
#define ROOM_COLS "r.id,r.code,t.name AS category,r.floor_no AS floor,t.capacity,IF(r.couple_friendly,'YES','NO') AS couple_friendly,IF(r.bathtub,'YES','NO') AS bathtub,r.food,IF(r.extra_bed,'YES','NO') AS extra_bed,COALESCE(CAST((SELECT rr.price_p/100.00 FROM room_rates rr WHERE rr.type_id=t.id AND rr.effective_date<=CURRENT_DATE() ORDER BY rr.effective_date DESC LIMIT 1) AS CHAR),'No rate') AS nightly_rs,r.status"
static int catalog_rooms(DB *d,Result *r,const char *filter){
 return db_rows(d,r,"SELECT " ROOM_COLS " FROM rooms r JOIN room_types t ON t.id=r.type_id WHERE CONCAT(r.code,' ',t.name,' ',r.floor_no) LIKE CONCAT('%',?,'%') ORDER BY r.floor_no,r.code",1,ARGS(filter));
}
static int optional_flag(const char *x){return !*x||yesno(x);}
static int search_rooms(DB *d,char (*a)[FIELD_SIZE],Result *out){
 int start,end;long long guests,floor;size_t i,j=0,k;NightArray grid;
 if(!valid_range(a[0],a[1],&start,&end)||!parse_number(a[2],1,100,&guests)||(*a[4]&&!parse_number(a[4],1,99,&floor))||
 !optional_flag(a[5])||!optional_flag(a[6])||(*a[7]&&!food_ok(a[7]))||!optional_flag(a[8]))
 return db_fail(d,"Enter dates, party size; optional floor, YES/NO flags and NONE/VEG/NONVEG/BOTH food.");
 if(!arrival_ok(d,a[0]))return 0;
 if(!db_rows(d,out,"SELECT " ROOM_COLS " FROM rooms r JOIN room_types t ON t.id=r.type_id WHERE r.status='AVAILABLE' AND t.capacity>=? AND (?='' OR t.name=?) AND (?='' OR r.floor_no=?) AND (?='' OR r.couple_friendly=?) AND (?='' OR r.bathtub=?) AND (?='' OR r.food=? OR (r.food='BOTH' AND ? IN ('VEG','NONVEG'))) AND (?='' OR r.extra_bed=?) ORDER BY r.floor_no,r.code",14,
 ARGS(a[2],a[3],a[3],a[4],a[4],a[5],flag(a[5]),a[6],flag(a[6]),a[7],a[7],a[7],a[8],flag(a[8]))))return 0;
 for(i=0;i<out->count;i++){
  if(!stay_load_nights(d,out->rows[i][0],a[0],a[1],"0",&grid)){result_free(out);return 0;}
  if(night_available(&grid)){if(i!=j){char **temp=out->rows[i];out->rows[i]=out->rows[j];out->rows[j]=temp;}j++;}
 }
 for(i=j;i<out->count;i++){for(k=0;k<out->cols;k++)free(out->rows[i][k]);free(out->rows[i]);}out->count=j;return 1;
}
static int floor_set(DB *d,char (*a)[FIELD_SIZE]){
 long long floor,cap;Result r;
 if(!parse_number(a[0],1,99,&floor)||!valid_text(a[1],60)||!valid_text(a[2],50)||!parse_number(a[3],1,100,&cap))
  return db_fail(d,"Enter floor 1-99, name, category and capacity 1-100.");
 if(!db_begin(d))return 0;
 if(!db_rows(d,&r,"SELECT f.floor_no FROM floors f JOIN rooms r ON r.floor_no=f.floor_no JOIN room_types t ON t.id=r.type_id WHERE f.floor_no=? AND t.name<>? LIMIT 1",2,ARGS(a[0],a[2])))return db_abort(d,NULL);
 if(r.count){result_free(&r);return db_abort(d,"Cannot change the category of a floor that already contains rooms.");}result_free(&r);
 if(!db_rows(d,&r,"SELECT capacity FROM room_types WHERE name=?",1,ARGS(a[2])))return db_abort(d,NULL);
 if(r.count&&atoll(r.rows[0][0])!=cap){result_free(&r);return db_abort(d,"This room category already has a different capacity.");}
 if(!r.count&&!db_exec(d,"INSERT INTO room_types(name,capacity) VALUES(?,?)",2,ARGS(a[2],a[3]))){result_free(&r);return db_abort(d,NULL);}result_free(&r);
 /* The composite FK prevents reassigning a populated floor to another category. */
 if(!db_exec(d,"INSERT INTO floors(floor_no,label,type_id) VALUES(?,?,(SELECT id FROM room_types WHERE name=?)) ON DUPLICATE KEY UPDATE label=VALUES(label),type_id=VALUES(type_id)",3,ARGS(a[0],a[1],a[2]))||
 !db_audit(d,NULL,"FLOOR_SET",a[0]))return db_abort(d,NULL);
 return db_commit(d);
}
static int service_set(DB *d,char (*a)[FIELD_SIZE]){
 char price[32];
 if(!valid_text(a[0],20)||!valid_text(a[1],70)||(strcmp(a[2],"BED")&&strcmp(a[2],"VEG")&&strcmp(a[2],"NONVEG")&&strcmp(a[2],"OTHER"))||
 !rupees(a[3],1000000000LL,price)||!atoll(price)||!yesno(a[4]))return db_fail(d,"Enter service code, name, BED/VEG/NONVEG/OTHER, positive Rs price and YES/NO.");
 if(!db_begin(d))return 0;
 if(!db_exec(d,"INSERT INTO service_catalog(code,name,category,price_p,enabled) VALUES(?,?,?,?,?) ON DUPLICATE KEY UPDATE name=VALUES(name),category=VALUES(category),price_p=VALUES(price_p),enabled=VALUES(enabled)",5,ARGS(a[0],a[1],a[2],price,flag(a[4])))||
 !db_audit(d,NULL,"SERVICE_PRICE",a[0]))return db_abort(d,NULL);
 return db_commit(d);
}
static int add_fixed_charge(DB *d,const char *id,const char *code,const char *qty){
 long long q,unit;Result r;char total[32],price[32],kind[101];
 if(!id_ok(id)||!valid_text(code,20)||!parse_number(qty,1,100,&q))return db_fail(d,"Enter stay ID, catalogue service code and quantity 1-100.");
 if(!db_begin(d))return 0;
 if(!checked(d,id))return db_abort(d,NULL);
 if(!db_rows(d,&r,"SELECT c.name,c.category,c.price_p,r.food,r.extra_bed FROM service_catalog c JOIN stays s ON s.id=? JOIN rooms r ON r.id=s.room_id WHERE c.code=? AND c.enabled=1",2,ARGS(id,code)))return db_abort(d,NULL);
 if(r.count!=1||!parse_number(r.rows[0][2],1,1000000000LL,&unit)){result_free(&r);return db_abort(d,"Enabled service code not found.");}
 char **v=r.rows[0];int compatible=1;
 if(!strcmp(v[1],"BED")&&strcmp(v[4],"1"))compatible=0;
 if(!strcmp(v[1],"VEG")&&strcmp(v[3],"VEG")&&strcmp(v[3],"BOTH"))compatible=0;
 if(!strcmp(v[1],"NONVEG")&&strcmp(v[3],"NONVEG")&&strcmp(v[3],"BOTH"))compatible=0;
 if(!compatible){result_free(&r);return db_abort(d,"This room does not offer the selected extra bed or food service.");}
 snprintf(kind,sizeof kind,"%s x %lld",v[0],q);snprintf(total,sizeof total,"%lld",unit*q);snprintf(price,sizeof price,"%lld",unit);result_free(&r);
 if(!db_exec(d,"INSERT INTO charges(stay_id,kind,amount_p,service_code,quantity,unit_price_p) VALUES(?,?,?,?,?,?)",6,ARGS(id,kind,total,code,qty,price))||
 !db_audit(d,id,"EXTRA",kind))return db_abort(d,NULL);
 return db_commit(d);
}
static const Action floor_actions[]={
 {"Floor overview",{NULL}},
 {"Add / configure floor",{"Floor number","Floor name","Reserved room type","Category capacity"}}
};
static int floor_action(DB *d,int action,Form *f){
 if(action==0)return view_query(d,f->view,"SELECT f.floor_no AS floor,f.label,COALESCE(t.name,'Public area') AS reserved_for,COALESCE(t.capacity,0) AS capacity,COUNT(r.id) AS rooms,COALESCE(SUM(r.status='AVAILABLE'),0) AS available,COALESCE(SUM(r.status='OCCUPIED'),0) AS occupied FROM floors f LEFT JOIN room_types t ON t.id=f.type_id LEFT JOIN rooms r ON r.floor_no=f.floor_no GROUP BY f.floor_no,f.label,t.name,t.capacity ORDER BY f.floor_no",0,NULL);
 return floor_set(d,f->fields);
}
static const Action service_actions[]={
 {"Service price catalogue",{NULL}},
 {"Set fixed service price",{"Service code","Service name","Service category","Unit price in Rs","Enabled: YES / NO"}},
 {"Add fixed service to bill",{"Checked-in stay ID","Catalogue service code","Qty (bed-nights / meals / orders)"}}
};
static int service_action(DB *d,int action,Form *f){
 if(action==0)return view_query(d,f->view,"SELECT code,name,category,price_p/100.00 AS unit_rs,IF(enabled,'YES','NO') AS enabled FROM service_catalog ORDER BY category,code",0,NULL);
 if(action==1)return service_set(d,f->fields);
 return add_fixed_charge(d,f->fields[0],f->fields[1],f->fields[2]);
}
/* ========== src/a/stay_ui.c ========== */
const Action stay_actions[]={
 {"List / search rooms",{"Room code / type filter"}},
 {"Register room",{"Room code","Floor number","Room type","Couple friendly: YES / NO","Bathtub: YES / NO","Food: NONE / VEG / NONVEG / BOTH","Extra bed: YES / NO"}},
 {"Register nightly rate",{"Room type","Effective date YYYY-MM-DD","Rate in Rs"}},
 {"Search availability",{"Arrival YYYY-MM-DD","Departure YYYY-MM-DD","Party size"}},
 {"Reserve room",{"Room code","Fictional guest reference","Arrival YYYY-MM-DD","Departure YYYY-MM-DD","Party size"}},
 {"List / search bookings",{"Stay ID / room / guest / state"}},
 {"Modify reservation",{"Booking ID","New room code","Arrival YYYY-MM-DD","Departure YYYY-MM-DD","Guest count"}},
 {"Cancel confirmed reservation",{"Stay ID"}},
 {"Save modification draft (stack)",{"Booking ID","New room code","Arrival YYYY-MM-DD","Departure YYYY-MM-DD","Guest count"}},
 {"Restore latest draft (stack)",{NULL}},
 {"Nightly snapshots",{"Stay ID"}},
 {"Booking history",{"Booking ID (blank = all)"}},
 {"List nightly rates",{"Room type filter"}},
 {"Edit room / amenities",{"Room code","Floor number","Room type","Couple friendly: YES / NO","Bathtub: YES / NO","Food: NONE / VEG / NONVEG / BOTH","Extra bed: YES / NO"}},
 {"Find rooms (all filters)",{"Check-in YYYY-MM-DD","Check-out YYYY-MM-DD","Guests","Category (optional)","Floor (optional)","Couple YES/NO (optional)","Bathtub YES/NO (optional)","Food (optional)","Extra bed YES/NO (optional)"}}
};
const size_t stay_action_count=sizeof stay_actions/sizeof *stay_actions;
static DraftStack drafts;
int stay_action(DB *d,int action,Form *f){
 char (*a)[FIELD_SIZE]=f->fields;View *v=f->view;char id[24];int ok=0,x,y;Draft draft;
 switch(action){
 case 0:v->has_table=catalog_rooms(d,&v->table,a[0]);return v->has_table;
 case 1:return room_register_or_update(d,a,0);
 case 13:return room_register_or_update(d,a,1);
 case 14:v->has_table=search_rooms(d,a,&v->table);return v->has_table;
 case 2:{char price[32];if(!rupees(a[2],1000000000LL,price))return db_fail(d,"Invalid Rs nightly rate.");return stay_rate(d,a[0],a[1],price);}
 case 3:ok=stay_search(d,a[0],a[1],a[2],&v->table);v->has_table=ok;break;
 case 4:ok=stay_reserve(d,a[0],a[1],a[2],a[3],a[4],id);
 if(ok)snprintf(v->message,sizeof v->message,"Saved! New stay_id = %s",id);
 break;
 case 5:ok=stay_list(d,a[0],&v->table);v->has_table=ok;break;
 case 6:ok=stay_move(d,a[0],a[1],a[2],a[3],a[4]);break;
 case 7:ok=stay_cancel(d,a[0]);break;
 case 8:
 if(!valid_text(a[1],20)||!valid_range(a[2],a[3],&x,&y))return db_fail(d,"Enter room and valid dates before saving a draft.");
 long long draft_party;if(!id_ok(a[0])||!parse_number(a[4],1,100,&draft_party))return db_fail(d,"Enter valid booking ID and guest count before saving a draft.");
 snprintf(draft.party,sizeof draft.party,"%lld",draft_party);
 memcpy(draft.stay_id,a[0],strlen(a[0])+1);memcpy(draft.room,a[1],strlen(a[1])+1);memcpy(draft.arrival,a[2],11);memcpy(draft.departure,a[3],11);
 if(!draft_push(&drafts,&draft))return db_fail(d,"Draft stack full.");
 snprintf(v->message,sizeof v->message,"Draft saved in memory (%zu drafts). Database unchanged.",drafts.count);return 1;
 case 9:
 if(!draft_pop(&drafts,&draft))return db_fail(d,"Draft stack empty.");
 snprintf(a[0],FIELD_SIZE,"%s",draft.stay_id);snprintf(a[1],FIELD_SIZE,"%s",draft.room);snprintf(a[2],FIELD_SIZE,"%s",draft.arrival);snprintf(a[3],FIELD_SIZE,"%s",draft.departure);snprintf(a[4],FIELD_SIZE,"%s",draft.party);
 snprintf(v->message,sizeof v->message,"Draft restored to form; validate and use Move booking to save.");return 1;
 case 10:return view_query(d,v,"SELECT n.id,n.stay_id,r.code,n.day_on,n.price_p,n.active FROM nights n JOIN rooms r ON r.id=n.room_id WHERE n.stay_id=? ORDER BY n.day_on",1,ARGS(a[0]));
 case 12:return view_query(d,v,"SELECT rr.id,t.name AS type,rr.effective_date,rr.price_p/100.0 AS rate_rs FROM room_rates rr JOIN room_types t ON t.id=rr.type_id WHERE t.name LIKE CONCAT('%',?,'%') ORDER BY t.name,rr.effective_date",1,ARGS(a[0]));
 case 11:return view_query(d,v,"SELECT id,COALESCE(stay_id,0) AS stay_id,action,LEFT(COALESCE(details,''),500) AS details,created_at FROM audit_log WHERE (?='' OR stay_id=?) AND action IN ('RESERVE','MOVE','CANCEL','ROOM_REGISTER','RATE_REGISTER','BOOKING_CREATED','BOOKING_MODIFIED','CANCELLED') ORDER BY id DESC",2,ARGS(a[0],a[0]));
 }
 return ok;
}


/* ========== src/b/guest_ui.c ========== */
const Action guest_actions[]={
 {"List / search guests",{"Stay ID / room / guest / state"}},
 {"Check in",{"Confirmed stay ID"}},
 {"Add fixed service charge",{"Checked-in stay ID","Catalogue service code","Qty (bed-nights / meals / orders)"}},
 {"Reverse extra charge",{"Stay ID","Original charge ID"}},
 {"Review bill",{"Stay ID"}},
 {"Post payment",{"Checked-in stay ID","Unique receipt reference","Amount Rs (blank = pay balance)"}},
 {"Checkout and queue cleaning",{"Stay ID"}},
 {"Pending cleaning queue", {NULL}},
 {"Inspect room",{"Oldest cleaning ID","Decision: PASS or REPAIR"}},
 {"Reopen repaired room",{"Room code"}},
 {"Charge history",{"Stay ID (blank = all)"}},
 {"Payment history",{"Stay ID (blank = all)"}},
 {"Guest / cleaning history",{"Stay ID (blank = all)"}},
 {"Recover legacy missing cleaning tasks",{NULL}},
 {"All cleaning records",{"Room or status filter"}},
};
const size_t guest_action_count=sizeof guest_actions/sizeof *guest_actions;
int guest_action(DB *d,int action,Form *f){
 char (*a)[FIELD_SIZE]=f->fields;View *v=f->view;
 long long n,e,p,b;unsigned long long added;char mn[40],me[40],mp[40],mb[40],total[40];
 switch(action){
 case 0:v->has_table=guest_list(d,a[0],&v->table);return v->has_table;
 case 1:return guest_checkin(d,a[0]);
 case 2:if(!add_fixed_charge(d,a[0],a[1],a[2]))return 0;
  if(guest_action(d,4,f))return 1;
  snprintf(v->message,sizeof v->message,"Charge saved; Review bill could not load: %.350s",d->error);return 1;
 case 3:return guest_reverse(d,a[0],a[1]);
 case 4:
 if(!id_ok(a[0]))return db_fail(d,"Enter valid stay ID.");
 if(!guest_bill(d,a[0],&n,&e,&p,&b))return 0;
 money(n,mn,sizeof mn);money(e,me,sizeof me);money(p,mp,sizeof mp);money(b,mb,sizeof mb);money(n+e,total,sizeof total);
 /* Render individual catalogue charges and summary using integer paise. */
 Result detail={0};
 if(!db_rows(d,&detail,"SELECT kind,amount_p FROM charges WHERE stay_id=? ORDER BY id",1,ARGS(a[0])))return 0;
 Result *r=&v->table;memset(r,0,sizeof *r);r->cols=2;
 r->names=calloc(2,sizeof *r->names);if(!r->names)goto bill_oom;
 r->names[0]=copy_text("Item");r->names[1]=copy_text("Amount");if(!r->names[0]||!r->names[1])goto bill_oom;
 r->rows=calloc(detail.count+5,sizeof *r->rows);if(!r->rows)goto bill_oom;
 const char *items[]={"Room rent","Net extra services","Total bill","Paid","Balance due"};
 const char *amounts[]={mn,me,total,mp,mb};
 for(size_t i=0;i<detail.count+5;i++){
  char value[40];const char *name,*amount;
  if(i==0){name=items[0];amount=amounts[0];}
  else if(i<=detail.count){name=detail.rows[i-1][0];money(atoll(detail.rows[i-1][1]),value,sizeof value);amount=value;}
  else{name=items[i-detail.count];amount=amounts[i-detail.count];}
  r->rows[i]=calloc(2,sizeof(char*));if(!r->rows[i])goto bill_oom;r->count++;
  r->rows[i][0]=copy_text(name);r->rows[i][1]=copy_text(amount);if(!r->rows[i][0]||!r->rows[i][1])goto bill_oom;
 }
 result_free(&detail);v->has_table=1;
 snprintf(v->message,sizeof v->message,"Stay %s | Total %s | Paid %s | Balance %s",a[0],total,mp,mb);return 1;
 bill_oom:result_free(&detail);result_free(r);return db_fail(d,"Could not allocate bill display.");
 case 5:{char amount[32]="";if(*a[2]&&!rupees(a[2],1000000000000LL,amount))return db_fail(d,"Enter rupees, e.g. 1200 or 1200.50, or leave blank.");if(!guest_payment(d,a[0],a[1],amount))return 0;snprintf(v->message,sizeof v->message,"Payment recorded. Receipt: %s. See Payment history.",a[1]);if(!view_query(d,v,"SELECT id,stay_id,ref,amount_p/100.00 AS amount_rs,paid_at FROM payments WHERE stay_id=? ORDER BY id DESC",1,ARGS(a[0])))snprintf(v->message,sizeof v->message,"Payment saved; history could not load: %.350s",d->error);return 1;}
 case 6:return guest_settle(d,a[0]);
 case 7:return view_query(d,v,"SELECT c.id AS cleaning_id,c.stay_id,r.code,c.state,c.created_at AS queued_at FROM cleaning c JOIN rooms r ON r.id=c.room_id WHERE c.state IN ('PENDING','CLEANING') AND r.status='CLEANING' ORDER BY c.id",0,NULL);
 case 8:return guest_inspect(d,a[0],a[1]);
 case 9:return guest_reopen(d,a[0]);
 case 10:return view_query(d,v,"SELECT id,stay_id,kind,COALESCE(quantity,0) AS qty,COALESCE(unit_price_p,0)/100.0 AS unit_rs,amount_p/100.0 AS amount_rs,COALESCE(reversal_of,0) AS reversal_of FROM charges WHERE (?='' OR stay_id=?) ORDER BY id",2,ARGS(a[0],a[0]));
 case 11:return view_query(d,v,"SELECT id,stay_id,ref,amount_p/100.0 AS amount_rs,paid_at FROM payments WHERE (?='' OR stay_id=?) ORDER BY id",2,ARGS(a[0],a[0]));
 case 12:return view_query(d,v,"SELECT id,stay_id,action,LEFT(COALESCE(details,''),500) AS details,created_at FROM audit_log WHERE (?='' OR stay_id=?) AND action IN ('CHECK_IN','EXTRA','REVERSE_EXTRA','PAYMENT','CHECK_OUT','INSPECT','REPAIR_COMPLETE','CHECKED_IN','CHECKED_OUT','PAYMENT_RECEIVED','CLEANING_UPDATE') ORDER BY id DESC",2,ARGS(a[0],a[0]));
 case 13:
 if(!guest_recover_cleaning(d,&added))return 0;
 snprintf(v->message,sizeof v->message,"Recovered %llu missing task(s). Open the pending cleaning queue.",added);return 1;
 case 14:return view_query(d,v,"SELECT c.id AS cleaning_id,r.code,c.stay_id,c.state,c.created_at,COALESCE(CAST(c.inspected_at AS CHAR),'') AS inspected_at FROM cleaning c JOIN rooms r ON r.id=c.room_id WHERE CONCAT(r.code,' ',c.state) LIKE CONCAT('%',?,'%') ORDER BY c.id DESC",1,ARGS(a[0]));
 default:return db_fail(d,"Unknown guest action");
 }
}


/* ========== gui_shell.c ========== */
#ifndef VAJ_CORE_ONLY
/* Native Win32 GUI: one window, no separately opened record windows. */
#define NAV_BASE 100
#define ID_ACTION 200
#define ID_RUN 201
#define ID_HOME 202
#define ID_CLEAR 203
#define ID_EXIT 204
#define ID_PREV 205
#define ID_NEXT 206
#define ID_CARD 400
#define ID_FIELD 300
#define NAV_COUNT 10
#define CARD_COUNT 4
enum {P_DASH,P_EXPLORE,P_ROOMS,P_FLOORS,P_RES,P_GUEST,P_BILL,P_SERVICE,P_CLEAN,P_REPORT};
static const int explore_ops[]={0,14};
static const int room_ops[]={0,1,13,12,2,3};
static const int reservation_ops[]={5,4,6,7,8,9,10,11};
static const int guest_ops[]={0,1,6,12};
static const int bill_ops[]={4,5,2,3,10,11};
static const int floor_ops[]={0,1};
static const int service_ops[]={0,1,2};
static const int clean_ops[]={7,8,9,14,13};
static const int report_ops[]={3,0,1,2};

typedef int (*Execute)(DB *,int,Form *);
typedef struct {
 const char *title;
 const char *description;
 const int *ids;
 int count;
 const Action *actions;
 Execute execute;
} Page;
#define COUNT_OF(a) ((int)(sizeof(a)/sizeof((a)[0])))
static const Page pages[NAV_COUNT]={
 {"Overview","Your hotel at a glance",NULL,0,NULL,NULL},
 {"Explore rooms","Browse room cards or filter by dates, floor, category and amenities.",explore_ops,COUNT_OF(explore_ops),stay_actions,stay_action},
 {"Room management","Register rooms, change amenities and set date-effective rates.",room_ops,COUNT_OF(room_ops),stay_actions,stay_action},
 {"Floor management","See room categories reserved for each floor and floor occupancy.",floor_ops,COUNT_OF(floor_ops),floor_actions,floor_action},
 {"Reservations","Book, modify or cancel a stay. Departure date is excluded.",reservation_ops,COUNT_OF(reservation_ops),stay_actions,stay_action},
 {"Guest desk","Check guests in and check them out after full settlement.",guest_ops,COUNT_OF(guest_ops),guest_actions,guest_action},
 {"Billing & payments","Amounts entered in rupees. Blank payment amount pays full balance.",bill_ops,COUNT_OF(bill_ops),guest_actions,guest_action},
 {"Food & services","Manage fixed prices and post extra beds, food or other services.",service_ops,COUNT_OF(service_ops),service_actions,service_action},
 {"Housekeeping","Inspect the oldest pending task first. PASS or REPAIR.",clean_ops,COUNT_OF(clean_ops),guest_actions,guest_action},
 {"Reports & audit","Audit history, occupancy, unpaid stays and cleaning delays.",report_ops,COUNT_OF(report_ops),report_actions,report_action}
};

static DB database;
static HWND root,heading,subheading,combo,labels[FIELD_COUNT],edits[FIELD_COUNT],selects[FIELD_COUNT];
static int uses_select[FIELD_COUNT];
static HWND run,home,clear,table,status,side[NAV_COUNT],brand,subtitle,footer,exit_button;
static HFONT font,big,small,bold,brandfont;
static HBRUSH background,navbrush;
static HWND cards[CARD_COUNT],previous_card,next_card,card_page;
static Result card_result;
static char search_values[FIELD_COUNT][FIELD_SIZE];
static size_t card_offset;
static HBITMAP room_images[4];
static int page=-1,choice=0;

static HWND control(const char *cls,const char *txt,DWORD style,DWORD ex,int id){
 HWND h=CreateWindowExA(ex,cls,txt,WS_CHILD|WS_VISIBLE|style,0,0,1,1,
                        root,(HMENU)(INT_PTR)id,GetModuleHandleA(NULL),NULL);
 if(h)SendMessageA(h,WM_SETFONT,(WPARAM)font,TRUE);
 return h;
}

static void place(HWND h,int x,int y,int w,int ht){
 if(h)MoveWindow(h,x,y,w>0?w:1,ht>0?ht:1,TRUE);
}

static void set_status(const char *s){
 SetWindowTextA(status,s);
}

static void clear_table(void){
 ListView_DeleteAllItems(table);
 while(ListView_DeleteColumn(table,0)){}
}

static void display_table(const Result *r){
 clear_table();
 SendMessageA(table,WM_SETREDRAW,FALSE,0);
 for(size_t j=0;j<r->cols;j++){
  LVCOLUMNA col={0};
  col.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;
  col.pszText=r->names[j];col.cx=130;col.iSubItem=(int)j;
  ListView_InsertColumn(table,(int)j,&col);
 }
 for(size_t i=0;i<r->count;i++){
  LVITEMA row={0};row.mask=LVIF_TEXT;row.iItem=(int)i;row.pszText=r->rows[i][0];
  ListView_InsertItem(table,&row);
  for(size_t j=1;j<r->cols;j++)ListView_SetItemText(table,(int)i,(int)j,r->rows[i][j]);
 }
 for(size_t j=0;j<r->cols;j++){
  int a,b,w;
  ListView_SetColumnWidth(table,(int)j,LVSCW_AUTOSIZE);
  a=ListView_GetColumnWidth(table,(int)j);
  ListView_SetColumnWidth(table,(int)j,LVSCW_AUTOSIZE_USEHEADER);
  b=ListView_GetColumnWidth(table,(int)j);
  w=a>b?a:b;if(w<100)w=100;if(w>390)w=390;
  ListView_SetColumnWidth(table,(int)j,w);
 }
 SendMessageA(table,WM_SETREDRAW,TRUE,0);
 InvalidateRect(table,NULL,TRUE);
}

static int form_fields(void){
 if(page<0)return 4;
 if(page==P_DASH)return 0;
 const Action *a=&pages[page].actions[pages[page].ids[choice]];int n=0;
 for(int i=0;i<FIELD_COUNT;i++)if(a->labels[i])n=i+1;
 return n;
}
static void card_controls(void){
 char line[64];int visible=page==P_EXPLORE;
 for(int i=0;i<CARD_COUNT;i++){
  ShowWindow(cards[i],visible&&card_offset+(size_t)i<card_result.count?SW_SHOW:SW_HIDE);
  if(visible)InvalidateRect(cards[i],NULL,TRUE);
 }
 ShowWindow(previous_card,visible?SW_SHOW:SW_HIDE);ShowWindow(next_card,visible?SW_SHOW:SW_HIDE);ShowWindow(card_page,visible?SW_SHOW:SW_HIDE);
 EnableWindow(previous_card,card_offset>0);EnableWindow(next_card,card_offset+CARD_COUNT<card_result.count);
 if(card_result.count)snprintf(line,sizeof line,"%zu-%zu of %zu rooms",card_offset+1,card_offset+CARD_COUNT<card_result.count?card_offset+CARD_COUNT:card_result.count,card_result.count);
 else snprintf(line,sizeof line,"No matching rooms");
 SetWindowTextA(card_page,line);
}
static void take_cards(Result *r){
 result_free(&card_result);card_result=*r;memset(r,0,sizeof *r);card_offset=0;card_controls();
}
static void layout(void){
 RECT rc;GetClientRect(root,&rc);
 int w=rc.right,h=rc.bottom,x=238,content=w-x-22,cols=3,n=form_fields(),rows=(n+cols-1)/cols;
 int fieldw=(content-24)/cols,fy=135,button_y=fy+rows*52+10,top=button_y+50;
 place(brand,18,20,190,40);place(subtitle,18,65,190,24);
 for(int i=0;i<NAV_COUNT;i++)place(side[i],12,101+i*39,200,35);
 place(exit_button,12,h-105,200,35);
 place(footer,18,h-60,190,48);
 place(heading,x,18,content-108,40);place(subheading,x,60,content,34);
 place(home,w-110,22,90,32);place(combo,x,96,content-132,240);place(clear,w-128,96,108,30);
 for(int i=0;i<FIELD_COUNT;i++){
  int xx=x+(i%cols)*(fieldw+12),yy=fy+(i/cols)*52;
  place(labels[i],xx,yy,fieldw,20);place(edits[i],xx,yy+20,fieldw,28);place(selects[i],xx,yy+20,fieldw,220);
 }
 place(run,x,button_y,content,36);
 if(page==P_DASH)top=108;
 place(table,x,top,content,h-top-84);
 if(page==P_EXPLORE){
  int cardw=(content-14)/2,cardh=(h-top-132)/2;
  if(cardh<110)cardh=110;
  for(int i=0;i<CARD_COUNT;i++)place(cards[i],x+(i%2)*(cardw+14),top+(i/2)*(cardh+9),cardw,cardh);
  place(previous_card,x,h-118,88,29);place(next_card,x+98,h-118,88,29);place(card_page,x+200,h-114,content-200,24);
 }
 place(status,x,h-77,content,72);
}
static void solid(HDC dc,RECT r,COLORREF c){
 HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);
}
static void card_text(HDC dc,RECT r,const char *txt,HFONT f,COLORREF c,UINT flags){
 HGDIOBJ old=SelectObject(dc,f);SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);
 DrawTextA(dc,txt,-1,&r,flags);SelectObject(dc,old);
}
static int category_image(const char *s){
 if(!strcmp(s,"Deluxe"))return 1;
 if(!strcmp(s,"Suite"))return 2;
 if(!strcmp(s,"Family Suite"))return 3;
 return 0;
}
/* Original stylized room artwork. Optional matching BMPs replace the illustration. */
static void room_picture(HDC dc,RECT r,int theme){
 if(room_images[theme]){
  BITMAP b;GetObject(room_images[theme],sizeof b,&b);HDC mem=CreateCompatibleDC(dc);
  HGDIOBJ old=SelectObject(mem,room_images[theme]);SetStretchBltMode(dc,HALFTONE);
  StretchBlt(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,mem,0,0,b.bmWidth,b.bmHeight,SRCCOPY);
  SelectObject(mem,old);DeleteDC(mem);return;
 }
 int x=r.left,y=r.top,w=r.right-x,h=r.bottom-y;
 COLORREF wall[]={RGB(237,216,199),RGB(214,227,224),RGB(220,208,187),RGB(221,213,232)};
 COLORREF head[]={RGB(130,83,67),RGB(42,105,109),RGB(123,95,47),RGB(93,64,120)};
 solid(dc,r,wall[theme]);
 solid(dc,(RECT){x,y+h*72/100,x+w,y+h},RGB(162,117,87));
 solid(dc,(RECT){x+w/10,y+h/12,x+w*44/100,y+h*45/100},RGB(253,248,226));
 solid(dc,(RECT){x+w/10+5,y+h/12+5,x+w*44/100-5,y+h*45/100-5},RGB(145,197,216));
 solid(dc,(RECT){x+w*26/100,y+h/12,x+w*28/100,y+h*45/100},RGB(253,248,226));
 solid(dc,(RECT){x+w*48/100,y+h*26/100,x+w*90/100,y+h*66/100},head[theme]);
 solid(dc,(RECT){x+w*42/100,y+h*54/100,x+w*94/100,y+h*84/100},RGB(245,239,230));
 solid(dc,(RECT){x+w*48/100,y+h*46/100,x+w*65/100,y+h*59/100},RGB(255,255,255));
 solid(dc,(RECT){x+w*69/100,y+h*46/100,x+w*86/100,y+h*59/100},RGB(255,255,255));
 solid(dc,(RECT){x+w*42/100,y+h*68/100,x+w*94/100,y+h*83/100},head[theme]);
 solid(dc,(RECT){x+w*22/100,y+h*57/100,x+w*36/100,y+h*83/100},RGB(106,73,57));
 solid(dc,(RECT){x+w*25/100,y+h*38/100,x+w*33/100,y+h*55/100},RGB(253,237,167));
}
static void draw_card(DRAWITEMSTRUCT *di,int slot){
 RECT r=di->rcItem;size_t idx=card_offset+(size_t)slot;solid(di->hDC,r,RGB(255,255,255));
 if(idx>=card_result.count||card_result.cols<11)return;
 char **v=card_result.rows[idx],line[220];int w=r.right-r.left,h=r.bottom-r.top,imgw=w/3;
 RECT photo={r.left+1,r.top+1,r.left+imgw,r.bottom-1};
 room_picture(di->hDC,photo,category_image(v[2]));
 int x=r.left+imgw+11,right=r.right-8,available=!strcmp(v[10],"AVAILABLE");
 snprintf(line,sizeof line,"%s  |  Room %s",v[2],v[1]);
 card_text(di->hDC,(RECT){x,r.top+5,right,r.top+29},line,bold,RGB(56,31,31),DT_SINGLELINE|DT_END_ELLIPSIS);
 snprintf(line,sizeof line,"Floor %s  |  Up to %s guests",v[3],v[4]);
 card_text(di->hDC,(RECT){x,r.top+30,right,r.top+50},line,small,RGB(104,81,77),DT_SINGLELINE|DT_END_ELLIPSIS);
 snprintf(line,sizeof line,"Couple %s  |  Tub %s",v[5],v[6]);
 card_text(di->hDC,(RECT){x,r.top+49,right,r.top+69},line,small,RGB(84,67,64),DT_SINGLELINE|DT_END_ELLIPSIS);
 snprintf(line,sizeof line,"Food %s  |  Extra bed %s",v[7],v[8]);
 card_text(di->hDC,(RECT){x,r.top+68,right,r.top+88},line,small,RGB(84,67,64),DT_SINGLELINE|DT_END_ELLIPSIS);
 snprintf(line,sizeof line,"Rs %s/night today",v[9]);
 card_text(di->hDC,(RECT){x,r.bottom-45,right,r.bottom-24},line,bold,RGB(153,42,49),DT_SINGLELINE|DT_END_ELLIPSIS);
 snprintf(line,sizeof line,"%s%s",v[10],available?" - select to reserve":"");
 card_text(di->hDC,(RECT){x,r.bottom-24,right,r.bottom-3},line,small,available?RGB(24,111,79):RGB(136,85,47),DT_SINGLELINE|DT_END_ELLIPSIS);
 if(di->itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(di->hDC,&r);}
}
static void dashboard(void){
 Result r,counts;char line[512];
 if(!db_rows(&database,&r,"SELECT " ROOM_COLS " FROM rooms r JOIN room_types t ON t.id=r.type_id ORDER BY r.floor_no,r.code",0,NULL)){
  set_status(database.error);return;
 }
 display_table(&r);result_free(&r);
 if(!db_rows(&database,&counts,"SELECT COUNT(*),COALESCE(SUM(status='AVAILABLE'),0),COALESCE(SUM(status='OCCUPIED'),0),COALESCE(SUM(status='CLEANING'),0),COALESCE(SUM(status='REPAIR'),0) FROM rooms",0,NULL)){
  set_status(database.error);return;
 }
 if(counts.count)snprintf(line,sizeof line,"TOTAL %s   |   AVAILABLE %s   |   OCCUPIED %s   |   CLEANING %s   |   REPAIR %s",
 counts.rows[0][0],counts.rows[0][1],counts.rows[0][2],counts.rows[0][3],counts.rows[0][4]);
 else snprintf(line,sizeof line,"No rooms found.");
 result_free(&counts);
 SetWindowTextA(subheading,line);
 set_status("Hotel VAJ | Open Explore rooms to browse and search date availability.");
}

static void select_values(int field,const char *const *values,int n,int optional){
 HWND h=selects[field];uses_select[field]=1;SendMessageA(h,CB_RESETCONTENT,0,0);
 if(optional)SendMessageA(h,CB_ADDSTRING,0,(LPARAM)"");
 for(int i=0;i<n;i++)SendMessageA(h,CB_ADDSTRING,0,(LPARAM)values[i]);
 SendMessageA(h,CB_SETCURSEL,0,0);ShowWindow(edits[field],SW_HIDE);ShowWindow(h,SW_SHOW);
}
static void select_query(int field,const char *sql,int optional){
 Result r={0};
 if(!db_rows(&database,&r,sql,0,NULL)){set_status(database.error);return;}
 HWND h=selects[field];uses_select[field]=1;SendMessageA(h,CB_RESETCONTENT,0,0);
 if(optional)SendMessageA(h,CB_ADDSTRING,0,(LPARAM)"");
 for(size_t i=0;i<r.count;i++)SendMessageA(h,CB_ADDSTRING,0,(LPARAM)r.rows[i][0]);
 SendMessageA(h,CB_SETCURSEL,0,0);ShowWindow(edits[field],SW_HIDE);ShowWindow(h,SW_SHOW);result_free(&r);
}
static void show_form(void){
 const Page *p=&pages[page];int action=p->ids[choice];
 const Action *a=&p->actions[action];
 const char *yn[]={"NO","YES"},*food[]={"NONE","VEG","NONVEG","BOTH"},*categories[]={"BED","VEG","NONVEG","OTHER"};
 SendMessageA(edits[3],EM_SETPASSWORDCHAR,0,0);
 for(int i=0;i<FIELD_COUNT;i++){
  uses_select[i]=0;ShowWindow(selects[i],SW_HIDE);SetWindowTextA(edits[i],"");
  ShowWindow(labels[i],a->labels[i]?SW_SHOW:SW_HIDE);
  ShowWindow(edits[i],a->labels[i]?SW_SHOW:SW_HIDE);
  if(a->labels[i])SetWindowTextA(labels[i],a->labels[i]);
 }
 SetWindowTextA(run,a->name);
 if(page==P_EXPLORE&&action==14){
  SYSTEMTIME st;char date[11],tomorrow[11];int day;
  GetLocalTime(&st);snprintf(date,sizeof date,"%04u-%02u-%02u",(unsigned)st.wYear,(unsigned)st.wMonth,(unsigned)st.wDay);
  if(parse_date(date,&day)){format_date(day+1,tomorrow);SetWindowTextA(edits[0],date);SetWindowTextA(edits[1],tomorrow);}
  SetWindowTextA(edits[2],"2");
  select_query(3,"SELECT name FROM room_types ORDER BY name",1);
  select_query(4,"SELECT floor_no FROM floors WHERE floor_no>0 ORDER BY floor_no",1);
  select_values(5,yn,2,1);select_values(6,yn,2,1);select_values(7,food,4,1);select_values(8,yn,2,1);
 }
 if(page==P_ROOMS&&(action==1||action==13)){
  select_query(1,"SELECT floor_no FROM floors WHERE floor_no>0 ORDER BY floor_no",0);
  select_query(2,"SELECT name FROM room_types ORDER BY name",0);
  select_values(3,yn,2,0);select_values(4,yn,2,0);select_values(5,food,4,0);select_values(6,yn,2,0);
 }
 if(page==P_SERVICE&&action==1){select_values(2,categories,4,0);select_values(4,yn,2,0);}
 if((page==P_BILL&&action==2)||(page==P_SERVICE&&action==2)){
  select_query(1,"SELECT code FROM service_catalog WHERE enabled=1 ORDER BY code",0);
  SetWindowTextA(edits[2],"1");
 }
 if(page==P_CLEAN&&action==8){const char *decisions[]={"PASS","REPAIR"};select_values(1,decisions,2,0);}
 layout();
}

static void show_login(void){
 page=-1;
 SetWindowTextA(heading,"Connect to MySQL");
 SetWindowTextA(subheading,"Enter your local MySQL password. Database: hotel_vaj.");
 ShowWindow(combo,SW_HIDE);ShowWindow(clear,SW_HIDE);
 ShowWindow(home,SW_HIDE);ShowWindow(table,SW_HIDE);card_controls();
 ShowWindow(run,SW_SHOW);
 for(int i=0;i<NAV_COUNT;i++)EnableWindow(side[i],FALSE);
 const char *names[]={"Host","Port","MySQL username","MySQL password"};
 const char *defaults[]={getenv("HOTEL_DB_HOST"),getenv("HOTEL_DB_PORT"),getenv("HOTEL_DB_USER"),getenv("HOTEL_DB_PASSWORD")};
 const char *fallback[]={"127.0.0.1","3306","root",""};
 for(int i=0;i<FIELD_COUNT;i++){
  uses_select[i]=0;ShowWindow(selects[i],SW_HIDE);
  ShowWindow(labels[i],i<4?SW_SHOW:SW_HIDE);
  ShowWindow(edits[i],i<4?SW_SHOW:SW_HIDE);
  if(i<4){SetWindowTextA(labels[i],names[i]);SetWindowTextA(edits[i],defaults[i]?defaults[i]:fallback[i]);}
 }
 SendMessageA(edits[3],EM_SETPASSWORDCHAR,'*',0);
 InvalidateRect(edits[3],NULL,TRUE);
 SetWindowTextA(run,"Connect");
 SetWindowTextA(footer,"MySQL connection required");
 set_status("Your password is not stored in the source code.");
 layout();SetFocus(edits[3]);
}

/* Read-only default list shown whenever a page is selected. */
static void load_default(void){
 const Page *p=&pages[page];char fields[FIELD_COUNT][FIELD_SIZE]={{0}};View v={0};Form form={fields,&v};
 // Billing opens a list of existing payments instead of an empty bill form.
 int action=page==P_BILL?11:p->ids[0];
 if(p->execute(&database,action,&form)){
  if(v.has_table){if(page==P_EXPLORE)take_cards(&v.table);else display_table(&v.table);result_free(&v.table);}
 }else set_status(database.error);
}

static void navigate(int dest){
 if(!database.conn)return;
 page=dest;choice=0;
 SetWindowTextA(heading,pages[page].title);
 SetWindowTextA(subheading,pages[page].description);
 for(int i=0;i<NAV_COUNT;i++){EnableWindow(side[i],TRUE);InvalidateRect(side[i],NULL,TRUE);}
 SetWindowTextA(footer,"MySQL connected\r\nLocal demo records only");
 ShowWindow(table,page==P_EXPLORE?SW_HIDE:SW_SHOW);card_controls();
 if(page==P_EXPLORE){memset(search_values,0,sizeof search_values);result_free(&card_result);card_offset=0;card_controls();}
 ShowWindow(combo,page?SW_SHOW:SW_HIDE);ShowWindow(clear,page?SW_SHOW:SW_HIDE);
 ShowWindow(run,page?SW_SHOW:SW_HIDE);ShowWindow(home,page?SW_SHOW:SW_HIDE);
 clear_table();
 if(!page){
  for(int i=0;i<FIELD_COUNT;i++){ShowWindow(labels[i],SW_HIDE);ShowWindow(edits[i],SW_HIDE);ShowWindow(selects[i],SW_HIDE);}
  dashboard();
 }else{
  const Page *p=&pages[page];
  SendMessageA(combo,CB_RESETCONTENT,0,0);
  for(int i=0;i<p->count;i++)SendMessageA(combo,CB_ADDSTRING,0,(LPARAM)p->actions[p->ids[i]].name);
  SendMessageA(combo,CB_SETCURSEL,0,0);
  show_form();
  set_status("Select an operation, complete its fields, and click the red action button.");
  load_default();
 }
 layout();
}

static void connect_now(void){
 char host[FIELD_SIZE],user[FIELD_SIZE],pw[FIELD_SIZE],port_text[FIELD_SIZE];
 long long port;
 GetWindowTextA(edits[0],host,sizeof host);GetWindowTextA(edits[1],port_text,sizeof port_text);
 GetWindowTextA(edits[2],user,sizeof user);GetWindowTextA(edits[3],pw,sizeof pw);
 if(!valid_text(host,127)||!valid_text(user,127)||!parse_number(port_text,1,65535,&port)){
  SecureZeroMemory(pw,sizeof pw);set_status("Enter valid host, username and port.");return;
 }
 int success=db_open(&database,host,user,pw,(unsigned int)port);
 SecureZeroMemory(pw,sizeof pw);SetWindowTextA(edits[3],"");
 if(!success){set_status(database.error);SetFocus(edits[3]);return;}
 SendMessageA(edits[3],EM_SETPASSWORDCHAR,0,0);
 navigate(P_EXPLORE);
}

static void execute_action(void){
 const Page *p=&pages[page];
 char values[FIELD_COUNT][FIELD_SIZE]={{0}};
 View v={0};Form f={values,&v};int action=p->ids[choice];
 for(int i=0;i<FIELD_COUNT;i++)GetWindowTextA(uses_select[i]?selects[i]:edits[i],values[i],FIELD_SIZE);
 // Confirmation is used only for meaningful state changes; closing it cancels.
 if((page==P_RES&&action==7)||(page==P_GUEST&&action==6)){
  if(MessageBoxA(root,"Confirm this operation?","Confirm",
     MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
 }
 if(!p->execute(&database,action,&f)){
  set_status(database.error);return;
 }
 if(page==P_RES&&action==9){
  for(int j=0;j<p->count;j++)if(p->ids[j]==6){choice=j;break;}
  SendMessageA(combo,CB_SETCURSEL,choice,0);show_form();
  for(int i=0;i<FIELD_COUNT;i++)SetWindowTextA(edits[i],values[i]);
 }
 if(v.has_table){
  if(!v.message[0])snprintf(v.message,sizeof v.message,"%zu record(s) found.",v.table.count);
  if(page==P_EXPLORE){memset(search_values,0,sizeof search_values);if(action==14)memcpy(search_values,values,sizeof search_values);take_cards(&v.table);}else display_table(&v.table);
  result_free(&v.table);
 }else if(!(page==P_BILL&&action==4)){
  if(!v.message[0])snprintf(v.message,sizeof v.message,"Saved successfully.");
  load_default();
 }
 set_status(v.message);
}

static void book_card(int slot){
 size_t idx=card_offset+(size_t)slot;char code[FIELD_SIZE],dates[3][FIELD_SIZE];
 if(page!=P_EXPLORE||idx>=card_result.count)return;
 char **v=card_result.rows[idx];
 if(strcmp(v[10],"AVAILABLE")){set_status("This room is not currently available.");return;}
 snprintf(code,sizeof code,"%s",v[1]);memcpy(dates,search_values,sizeof dates);
 navigate(P_RES);
 const Page *p=&pages[P_RES];
 for(int i=0;i<p->count;i++)if(p->ids[i]==4){choice=i;break;}
 SendMessageA(combo,CB_SETCURSEL,choice,0);show_form();
 SetWindowTextA(edits[0],code);SetWindowTextA(edits[2],dates[0]);SetWindowTextA(edits[3],dates[1]);SetWindowTextA(edits[4],dates[2]);
 set_status("Room selected. Enter fictional guest reference and dates, then Reserve room. Availability is checked again.");
}
static void load_images(void){
 char path[MAX_PATH],*tail;GetModuleFileNameA(NULL,path,sizeof path);tail=strrchr(path,'\\');if(tail)*tail=0;
 const char *names[]={"standard.bmp","deluxe.bmp","suite.bmp","family.bmp"};
 for(int i=0;i<4;i++){
  char file[MAX_PATH];snprintf(file,sizeof file,"%s\\assets\\%s",path,names[i]);room_images[i]=(HBITMAP)LoadImageA(NULL,file,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
 }
}
static LRESULT CALLBACK window_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CREATE:{
  root=w;
  font=CreateFontA(-16,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
  big=CreateFontA(-28,0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
  bold=CreateFontA(-17,0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
  small=CreateFontA(-14,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
  background=CreateSolidBrush(RGB(248,245,242));navbrush=CreateSolidBrush(RGB(58,25,31));
  brandfont=CreateFontA(-30,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
  brand=control("STATIC","HOTEL VAJ",SS_LEFT,0,0);SendMessageA(brand,WM_SETFONT,(WPARAM)brandfont,TRUE);
  subtitle=control("STATIC","RESERVATIONS & STAYS",SS_LEFT,0,0);SendMessageA(subtitle,WM_SETFONT,(WPARAM)small,TRUE);
  footer=control("STATIC","",SS_LEFT,0,0);SendMessageA(footer,WM_SETFONT,(WPARAM)small,TRUE);
  for(int i=0;i<NAV_COUNT;i++)side[i]=control("BUTTON",pages[i].title,BS_OWNERDRAW|WS_TABSTOP,0,NAV_BASE+i);
  exit_button=control("BUTTON","Exit application",BS_OWNERDRAW|WS_TABSTOP,0,ID_EXIT);
  heading=control("STATIC","",SS_LEFT,0,0);SendMessageA(heading,WM_SETFONT,(WPARAM)big,TRUE);
  subheading=control("STATIC","",SS_LEFT,0,0);
  combo=control("COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,0,ID_ACTION);
  home=control("BUTTON","Overview",BS_PUSHBUTTON|WS_TABSTOP,0,ID_HOME);
  clear=control("BUTTON","Clear form",BS_PUSHBUTTON|WS_TABSTOP,0,ID_CLEAR);
  for(int i=0;i<FIELD_COUNT;i++){
   labels[i]=control("STATIC","",SS_LEFT,0,0);
   edits[i]=control("EDIT","",ES_AUTOHSCROLL|WS_TABSTOP,WS_EX_CLIENTEDGE,ID_FIELD+i);
   SendMessageA(edits[i],EM_SETLIMITTEXT,FIELD_SIZE-1,0);
   selects[i]=control("COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,0,500+i);ShowWindow(selects[i],SW_HIDE);
  }
  run=control("BUTTON","Connect",BS_OWNERDRAW|WS_TABSTOP,0,ID_RUN);
  table=control(WC_LISTVIEWA,"",LVS_REPORT|LVS_SINGLESEL|WS_TABSTOP|WS_BORDER,0,0);
  if(!table||!run)return -1;
  ListView_SetExtendedListViewStyle(table,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES|LVS_EX_DOUBLEBUFFER);
  ListView_SetBkColor(table,RGB(255,255,255));ListView_SetTextBkColor(table,RGB(255,255,255));
  status=control("STATIC","",SS_LEFT,0,0);SendMessageA(status,WM_SETFONT,(WPARAM)bold,TRUE);
  for(int i=0;i<CARD_COUNT;i++)cards[i]=control("BUTTON","Room card",BS_OWNERDRAW|WS_TABSTOP,0,ID_CARD+i);
  previous_card=control("BUTTON","Previous",BS_PUSHBUTTON|WS_TABSTOP,0,ID_PREV);
  next_card=control("BUTTON","Next",BS_PUSHBUTTON|WS_TABSTOP,0,ID_NEXT);
  card_page=control("STATIC","",SS_LEFT,0,0);
  load_images();
  show_login();return 0;
 }
 case WM_DRAWITEM:{
  DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)lp;int id=(int)d->CtlID;char name[128];
  if(id>=ID_CARD&&id<ID_CARD+CARD_COUNT){draw_card(d,id-ID_CARD);return TRUE;}
  COLORREF color=id==ID_RUN?RGB(175,45,54):id==ID_EXIT?RGB(92,52,55):id-NAV_BASE==page?RGB(143,46,55):RGB(58,25,31);
  if(d->itemState&ODS_SELECTED)color=RGB(135,40,48);
  HBRUSH brush=CreateSolidBrush(color);FillRect(d->hDC,&d->rcItem,brush);DeleteObject(brush);
  GetWindowTextA(d->hwndItem,name,sizeof name);
  SetBkMode(d->hDC,TRANSPARENT);
  SetTextColor(d->hDC,d->itemState&ODS_DISABLED?RGB(160,123,128):RGB(255,255,255));
  HGDIOBJ old=SelectObject(d->hDC,bold);
  RECT rect=d->rcItem;rect.left+=12;rect.right-=8;
  DrawTextA(d->hDC,name,-1,&rect,DT_SINGLELINE|DT_VCENTER|(id==ID_RUN?DT_CENTER:DT_LEFT)|DT_END_ELLIPSIS);
  SelectObject(d->hDC,old);
  if(d->itemState&ODS_FOCUS){RECT r=d->rcItem;InflateRect(&r,-3,-3);DrawFocusRect(d->hDC,&r);}
  return TRUE;
 }
 case WM_CTLCOLORSTATIC:{
  HDC dc=(HDC)wp;HWND child=(HWND)lp;
  SetBkMode(dc,TRANSPARENT);
  if(child==brand||child==subtitle||child==footer){SetTextColor(dc,RGB(255,238,232));return (INT_PTR)navbrush;}
  SetTextColor(dc,RGB(61,36,36));return (INT_PTR)background;
 }
 case WM_ERASEBKGND:{
  RECT r;GetClientRect(w,&r);
  if(background)FillRect((HDC)wp,&r,background);
  r.right=224;if(navbrush)FillRect((HDC)wp,&r,navbrush);
  return 1;
 }
 case WM_GETMINMAXINFO:{
  MINMAXINFO *mi=(MINMAXINFO*)lp;mi->ptMinTrackSize.x=1100;mi->ptMinTrackSize.y=850;return 0;
 }
 case WM_SIZE:if(table&&status)layout();return 0;
 case WM_COMMAND:{
  int id=LOWORD(wp);
  if(id==ID_EXIT&&HIWORD(wp)==BN_CLICKED){DestroyWindow(w);return 0;}
  if(id==ID_RUN&&HIWORD(wp)==BN_CLICKED){
   if(page==-1)connect_now();else if(page>0)execute_action();
   return 0;
  }
  if(page<0)break;
  if(id>=NAV_BASE&&id<NAV_BASE+NAV_COUNT&&HIWORD(wp)==BN_CLICKED){navigate(id-NAV_BASE);return 0;}
  if(page==P_EXPLORE&&HIWORD(wp)==BN_CLICKED){
   if(id>=ID_CARD&&id<ID_CARD+CARD_COUNT){book_card(id-ID_CARD);return 0;}
   if(id==ID_PREV&&card_offset>=CARD_COUNT){card_offset-=CARD_COUNT;card_controls();return 0;}
   if(id==ID_NEXT&&card_offset+CARD_COUNT<card_result.count){card_offset+=CARD_COUNT;card_controls();return 0;}
  }
  if(id==ID_HOME&&HIWORD(wp)==BN_CLICKED){navigate(0);return 0;}
  if(id==ID_ACTION&&HIWORD(wp)==CBN_SELCHANGE&&page>0){
   int index=(int)SendMessageA(combo,CB_GETCURSEL,0,0);
   if(index>=0&&index<pages[page].count){choice=index;show_form();set_status("Enter the requested values and click the action button.");}
   return 0;
  }
  if(id==ID_CLEAR&&page>0&&HIWORD(wp)==BN_CLICKED){show_form();set_status("Form cleared.");return 0;}
  break;
 }
 case WM_CLOSE:DestroyWindow(w);return 0;
 case WM_DESTROY:
  result_free(&card_result);for(int i=0;i<4;i++)if(room_images[i])DeleteObject(room_images[i]);
  db_close(&database);
  DeleteObject(font);DeleteObject(big);DeleteObject(bold);DeleteObject(small);DeleteObject(brandfont);
  DeleteObject(background);DeleteObject(navbrush);PostQuitMessage(0);return 0;
 }
 return DefWindowProcA(w,msg,wp,lp);
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR cmd,int show){
 (void)previous;(void)cmd;
 WNDCLASSA wc={0};MSG msg={0};INITCOMMONCONTROLSEX controls={sizeof controls,ICC_LISTVIEW_CLASSES};
 InitCommonControlsEx(&controls);
 wc.lpfnWndProc=window_proc;wc.hInstance=instance;
 wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hIcon=LoadIcon(NULL,IDI_APPLICATION);
 wc.lpszClassName="HotelVAJDuo02";
 wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
 if(!RegisterClassA(&wc))return 1;
 HWND window=CreateWindowExA(0,wc.lpszClassName,"Hotel VAJ | Booking & Management",
  WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1250,870,NULL,NULL,instance,NULL);
 if(!window)return 1;
 ShowWindow(window,show);UpdateWindow(window);
 BOOL rc;
 while((rc=GetMessageA(&msg,NULL,0,0))>0){
  if(!IsDialogMessageA(window,&msg)){TranslateMessage(&msg);DispatchMessageA(&msg);}
 }
 return rc==-1?1:(int)msg.wParam;
}

#endif /* VAJ_CORE_ONLY */
