/* Test-only declarations: NOT a MySQL connector. Never include this in a production build. */
#ifndef TEST_MYSQL_SHIM_H
#define TEST_MYSQL_SHIM_H
typedef struct MYSQL MYSQL;
typedef struct MYSQL_STMT MYSQL_STMT;
typedef struct MYSQL_RES MYSQL_RES;
typedef struct {char *name;} MYSQL_FIELD;
typedef struct {int buffer_type;void *buffer;unsigned long buffer_length;unsigned long *length;} MYSQL_BIND;
enum {MYSQL_TYPE_STRING=254,MYSQL_TYPE_NULL=6,MYSQL_NO_DATA=100,MYSQL_DATA_TRUNCATED=101};
MYSQL *mysql_init(MYSQL *);
MYSQL *mysql_real_connect(MYSQL *,const char *,const char *,const char *,const char *,unsigned int,const char *,unsigned long);
const char *mysql_error(MYSQL *);
int mysql_set_character_set(MYSQL *,const char *);
void mysql_close(MYSQL *);
int mysql_query(MYSQL *,const char *);
int mysql_commit(MYSQL *);
int mysql_rollback(MYSQL *);
MYSQL_STMT *mysql_stmt_init(MYSQL *);
int mysql_stmt_prepare(MYSQL_STMT *,const char *,unsigned long);
unsigned long mysql_stmt_param_count(MYSQL_STMT *);
int mysql_stmt_bind_param(MYSQL_STMT *,MYSQL_BIND *);
int mysql_stmt_execute(MYSQL_STMT *);
unsigned long long mysql_stmt_insert_id(MYSQL_STMT *);
unsigned long long mysql_stmt_affected_rows(MYSQL_STMT *);
unsigned int mysql_stmt_errno(MYSQL_STMT *);
const char *mysql_stmt_error(MYSQL_STMT *);
int mysql_stmt_close(MYSQL_STMT *);
MYSQL_RES *mysql_stmt_result_metadata(MYSQL_STMT *);
unsigned int mysql_num_fields(MYSQL_RES *);
MYSQL_FIELD *mysql_fetch_fields(MYSQL_RES *);
int mysql_stmt_bind_result(MYSQL_STMT *,MYSQL_BIND *);
int mysql_stmt_store_result(MYSQL_STMT *);
int mysql_stmt_fetch(MYSQL_STMT *);
void mysql_free_result(MYSQL_RES *);
#endif
