#ifndef SCHEDULE_EDIT_H
#define SCHEDULE_EDIT_H

#include "common.h"

// 여행 일정 수정
int edit_schedule(
    Schedule schedules[],
    int count,
    int schedule_id,
    const char* date,
    const char* time,
    const char* place,
    const char* activity,
    int estimated_cost
);

#endif