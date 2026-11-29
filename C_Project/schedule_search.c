#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "common.h"

// 여행 일정 검색
void search_schedule(Schedule schedules[], int count)
{
    char place_name[100];
    int found = 0;

    printf("검색할 장소명: ");
    scanf(" %99[^\n]", place_name);

    for (int i = 0; i < count; i++)
    {
        if (strstr(schedules[i].place, place_name) != NULL)
        {
            printf("\n===== 검색 결과 =====\n");
            printf("일정 번호: %d\n", schedules[i].schedule_id);
            printf("날짜: %s\n", schedules[i].date);
            printf("시간: %s\n", schedules[i].time);
            printf("장소: %s\n", schedules[i].place);
            printf("활동: %s\n", schedules[i].activity);
            printf("예상 비용: %d원\n", schedules[i].estimated_cost);

            found = 1;
        }
    }

    if (found == 0)
    {
        printf("검색 결과가 없습니다.\n");
    }
}