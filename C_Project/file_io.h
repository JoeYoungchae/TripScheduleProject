#ifndef FILE_IO_H
#define FILE_IO_H

#include "common.h"

// 여행 일정 파일 저장
int save_schedules(const char* filename, Schedule schedules[], int count);

// 여행 일정 파일 불러오기
int load_schedules(const char* filename, Schedule schedules[], int* count);

#endif