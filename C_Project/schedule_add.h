#ifndef SCHEDULE_ADD_H
#define SCHEDULE_ADD_H

#include "common.h"

// 여행 일정 추가
int add_schedule(
    Schedule schedules[],       // 일정들이 저장될 배열
    int* count,
    int schedule_id,
    const char* date,
    const char* time,
    const char* place,
    const char* activity,
    int estimated_cost
);

#endif