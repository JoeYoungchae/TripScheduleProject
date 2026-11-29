/*
파일명: schedule_delete.c
역할: 여행 일정 삭제
*/

#include <stddef.h>
#include "schedule_delete.h"

// 여행 일정 삭제
int delete_schedule(
    Schedule schedules[],
    int* count,
    int schedule_id
)
{
    int i, j;

    // 잘못된 포인터 확인
    if (schedules == NULL || count == NULL)
        return 0;

    // 일정 개수 확인
    if (*count <= 0 || *count > MAX_SCHEDULES)
        return 0;

    // 일정 번호 확인
    if (schedule_id <= 0)
        return 0;

    // 삭제할 일정 찾기
    for (i = 0; i < *count; i++)
    {
        if (schedules[i].schedule_id == schedule_id)
        {
            // 삭제된 자리 뒤의 일정들을 앞으로 이동
            for (j = i; j < *count - 1; j++)
            {
                schedules[j] = schedules[j + 1];
            }

            // 일정 개수 감소
            (*count)--;

            return 1;
        }
    }

    // 해당 일정 번호가 없는 경우
    return 0;
}