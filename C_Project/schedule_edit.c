/*
파일명: schedule_edit.c
역할: 기존 여행 일정 수정
*/

#include <string.h>
#include "schedule_edit.h"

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
)
{
    int i;

    // 잘못된 포인터 확인
    if (schedules == NULL || date == NULL || time == NULL ||
        place == NULL || activity == NULL)
        return 0;

    // 일정 개수 확인
    if (count <= 0 || count > MAX_SCHEDULES)
        return 0;

    // 입력값 확인
    if (schedule_id <= 0 || estimated_cost < 0)
        return 0;

    // 문자열 길이 확인
    if (strlen(date) != 10 || strlen(time) != 5 ||
        strlen(place) == 0 ||
        strlen(place) >= sizeof(schedules[0].place) ||
        strlen(activity) >= sizeof(schedules[0].activity))
        return 0;

    // 수정할 일정 찾기
    for (i = 0; i < count; i++)
    {
        if (schedules[i].schedule_id == schedule_id)
        {
            // 일정 정보 수정
            strcpy_s(schedules[i].date, sizeof(schedules[i].date), date);
            strcpy_s(schedules[i].time, sizeof(schedules[i].time), time);
            strcpy_s(schedules[i].place, sizeof(schedules[i].place), place);
            strcpy_s(schedules[i].activity, sizeof(schedules[i].activity), activity);

            schedules[i].estimated_cost = estimated_cost;

            return 1;
        }
    }

    // 해당 일정 번호가 없는 경우
    return 0;
}