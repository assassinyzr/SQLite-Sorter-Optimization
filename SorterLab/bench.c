#include "sqlite3.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <windows.h>
static sqlite3 *db;
static void check(int rc){
  if(rc){fprintf(stderr,"%d %s\n",rc,sqlite3_errmsg(db)); exit(1);}
}
static void sql(const char *s){check(sqlite3_exec(db,s,0,0,0));}
static void run(const char *name, const char *query, int dump){
  sqlite3_stmt *st;
  LARGE_INTEGER t,u,f;
  int rc,n=0;
  uint64_t h=0;
  check(sqlite3_prepare_v2(db,query,-1,&st,0));
  QueryPerformanceFrequency(&f);
  QueryPerformanceCounter(&t);
  while((rc=sqlite3_step(st))==SQLITE_ROW){
    int id=sqlite3_column_int(st,0);
    if(dump) printf("%d ",id);
    h=h*1000003+id;
    n++;
  }
  QueryPerformanceCounter(&u);
  if(rc!=SQLITE_DONE) check(rc);
  if(!sqlite3_stmt_status(st,SQLITE_STMTSTATUS_SORT,0)) exit(2);
  printf("%s %d %llu %.3f\n",name,n,(unsigned long long)h,
         1000.0*(u.QuadPart-t.QuadPart)/f.QuadPart);
  check(sqlite3_finalize(st));
}
int main(void){
  check(sqlite3_open(":memory:",&db));
  sql("pragma temp_store=memory;create table t(x);"
      "insert into t values(9007199254740993),(9007199254740992.0),"
      "(9007199254740992),(-9007199254740992.0),(-9007199254740993),"
      "(9223372036854775807),(9223372036854775808.0),"
      "(-9223372036854775808),(-9223372036854775808.0),"
      "(1e999),(-1e999),(0),(-0.0),(1),(5e-324),(-3),(128),(70000),"
      "(10000000),(100000000000),(0.5);");
  run("asc","select rowid from t order by x,rowid desc",1);
  run("desc","select rowid from t order by x desc,rowid",1);
  sql("create table d(i,r,m); begin");
  sqlite3_stmt *st;
  check(sqlite3_prepare_v2(db,"insert into d values(?,?,?)",-1,&st,0));
  uint64_t z=42;
  for(int j=0;j<400000;j++){
    z=z*6364136223846793005ULL+1;
    sqlite3_int64 i=(sqlite3_int64)(z>>10)-(1LL<<53);
    double r=(double)i+0.25;
    check(sqlite3_bind_int64(st,1,i));
    check(sqlite3_bind_double(st,2,r));
    check(j%2?sqlite3_bind_double(st,3,r):sqlite3_bind_int64(st,3,i));
    if(sqlite3_step(st)!=SQLITE_DONE) exit(3);
    check(sqlite3_reset(st));
  }
  check(sqlite3_finalize(st));
  sql("commit");
  run("mixed","select rowid from d order by m",0);
  run("real","select rowid from d order by r",0);
  run("integer","select rowid from d order by i",0);
  sql("pragma temp_store=file;pragma cache_size=-512");
  run("file","select rowid from d order by m desc,rowid",0);
  return sqlite3_close(db);
}
