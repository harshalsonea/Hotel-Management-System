/* Real portable function tests: compile without Win32 and link only tested routines. */
#define VAJ_CORE_ONLY
#include "../main_gui.c"
#include <assert.h>
int main(void){
 char b[40];int x,y;
 assert(valid_range("2028-02-28","2028-03-01",&x,&y)&&y-x==2);
 assert(!valid_range("2026-12-22","2026-12-22",&x,&y));
 assert(!parse_date("2026-02-29",&x));
 assert(valid_range("2026-12-22","2026-12-25",&x,&y));
 NightArray a;night_init(&a,x,y);assert(night_available(&a));assert(night_mark(&a,x+1));assert(!night_available(&a));assert(!night_mark(&a,y));
 DraftStack st={0};Draft d={0},out;strcpy(d.room,"101");assert(draft_push(&st,&d));strcpy(d.room,"201");assert(draft_push(&st,&d));assert(draft_pop(&st,&out)&&!strcmp(out.room,"201"));assert(draft_pop(&st,&out)&&!strcmp(out.room,"101"));assert(!draft_pop(&st,&out));
 for(int i=0;i<32;i++)assert(draft_push(&st,&d));
 assert(!draft_push(&st,&d));
 ChargeNode *h=NULL;long long total;assert(ledger_append(&h,50000));assert(ledger_append(&h,25000));assert(ledger_append(&h,-25000));assert(ledger_total(h,&total)&&total==50000);ledger_free(h);
 CleaningQueue q={0};char id[24];assert(queue_push(&q,"11"));assert(queue_push(&q,"12"));assert(queue_pop(&q,id)&&!strcmp(id,"11"));assert(queue_pop(&q,id)&&!strcmp(id,"12"));assert(!queue_pop(&q,id)&&!q.tail);
 assert(rupees("1200.50",1000000000,b)&&!strcmp(b,"120050"));
 assert(rupees("1.5",1000000000,b)&&!strcmp(b,"150"));
 assert(rupees("0",1000000000,b)&&!strcmp(b,"0"));
 assert(!rupees("1.234",1000000000,b));assert(!rupees("-20",1000000000,b));assert(!rupees("100000000000000000000",1000000000,b));
 assert(!rupees("10000000.01",1000000000,b));assert(!rupees("25abc",1000000000,b));
 assert(food_ok("BOTH")&&!food_ok("INVALID"));
 assert(yesno("YES")&&yesno("NO")&&!yesno("MAYBE"));
 money(100050,b,sizeof b);assert(!strcmp(b,"Rs 1000.50"));
 puts("PASS: dates, availability, stack, ledger, queue, rupees, amenity validation.");
 return 0;
}
