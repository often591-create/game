#pragma once
#include <cstdio>
#include <cstdlib>
enum{ANDROID_LOG_INFO=4,ANDROID_LOG_WARN=5,ANDROID_LOG_ERROR=6};
#define __android_log_print(l,t,...) do{if((l)>=5||getenv("NLOG")){fprintf(stderr,__VA_ARGS__);fputc('\n',stderr);}}while(0)
