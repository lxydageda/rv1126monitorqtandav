#ifndef MUXER_H
#define MUXER_H
#include "common.h"
extern "C" {
    #include <string.h>      // strrchr, strcmp, strcpy
    #include <dirent.h>      // opendir, readdir, closedir
    #include <sys/stat.h>    // stat, struct stat
    #include <sys/types.h>   // time_t, DIR
}
int get_sd_usage_percent();
int delete_oldest_files(int count);

void muxer_set();
#endif // !MUXER_H

