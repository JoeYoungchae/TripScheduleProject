
/*
파일명: schedule_add.c
역할: 여행 일정 추가
*/

#include <string.h>
#include "schedule_add.h"

// 일정 추가
int add_schedule(
    Schedule schedules[],
    int* count,
    int schedule_id,
    const char* date,
    const char* time,
    const char* place,
    const char* activity,
    int estimated_cost
)
{
    // 잘못된 포인터 확인
    if (schedules == NULL || count == NULL || date == NULL || time == NULL || place == NULL || activity == NULL)
        return 0;

    // 일정 개수 확인
    if (*count >= MAX_SCHEDULES)
        return 0;

    // 입력값 확인
    if (schedule_id <= 0 || estimated_cost < 0)
        return 0;

    // 문자열 길이 확인
    if (strlen(date) != 10 || strlen(time) != 5 || strlen(place) == 0 ||
        strlen(place) >= sizeof(schedules[0].place) || strlen(activity) >= sizeof(schedules[0].activity))
        return 0;

    // 일정 저장
    schedules[*count].schedule_id = schedule_id;

    strcpy_s(schedules[*count].date, sizeof(schedules[*count].date), date);
    strcpy_s(schedules[*count].time, sizeof(schedules[*count].time), time);
    strcpy_s(schedules[*count].place, sizeof(schedules[*count].place), place);
    strcpy_s(schedules[*count].activity, sizeof(schedules[*count].activity), activity);

    schedules[*count].estimated_cost = estimated_cost;

    // 등록된 일정 개수 증가
    (*count)++;

    return 1;
}
