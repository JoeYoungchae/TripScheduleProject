#pragma warning(disable:4996)
#include <stdio.h>
#include <string.h>
#include "schedule.h"

//여행 일정 추가
void add_schedule(Schedule schedules[], int* count)
{
    if (*count >= MAX_SCHEDULE)
    {
        printf("더 이상 일정을 추가할 수 없습니다.\n");
        return;
    }
    int schedule_id = 1;

    for (int i = 0; i < *count; i++)
    {
        if (schedule_id <= schedules[i].schedule_id)
        {
            schedule_id = schedules[i].schedule_id + 1;
        }
    }
    schedules[*count].schedule_id = schedule_id;

    printf("날짜(YYYY-MM-DD): ");
    scanf("%10s", schedules[*count].date);

    printf("시간(HH:MM): ");
    scanf("%5s", schedules[*count].time);

    printf("장소명: ");
    scanf(" %99[^\n]", schedules[*count].place);

    printf("활동 내용: ");
    scanf(" %199[^\n]", schedules[*count].activity);

    printf("예상 비용: ");
    scanf("%d", &schedules[*count].estimated_cost);

    (*count)++;

    printf("일정이 추가되었습니다.\n");
}

//여행 일정 전체 조회
void view_schedule(Schedule schedules[], int count)
{
    if (count == 0)
    {
        printf("등록된 일정이 없습니다.\n");
        return;
    }
    for (int i = 0; i < count; i++)
    {
        printf("\n===== 일정 %d =====\n",
            schedules[i].schedule_id);

        printf("날짜: %s\n", schedules[i].date);
        printf("시간: %s\n", schedules[i].time);
        printf("장소: %s\n", schedules[i].place);
        printf("활동: %s\n", schedules[i].activity);
        printf("예상 비용: %d원\n", schedules[i].estimated_cost);
    }
}

//여행 일정 수정
void edit_schedule(Schedule schedules[], int count)
{
    int schedule_id;

    printf("수정할 일정 번호: ");
    scanf("%d", &schedule_id);

    for (int i = 0; i < count; i++)
    {
        if (schedules[i].schedule_id == schedule_id)
        {
            printf("새 날짜(YYYY-MM-DD)): ");
            scanf("%10s", schedules[i].date);

            printf("새 시간:(HH:MM): ");
            scanf("%5s", schedules[i].time);

            printf("새 장소명: ");
            scanf(" %99[^\n]", schedules[i].place);

            printf("새 활동 내용: ");
            scanf(" %199[^\n]", schedules[i].activity);

            printf("새 예상 비용: ");
            scanf("%d", &schedules[i].estimated_cost);

            printf("일정이 수정되었습니다.\n");
            return;
        }
    }
    printf("해당 일정이 없습니다.\n");
}

//여행 일정 삭제
void delete_schedule(Schedule schedules[], int* count)
{
    int schedule_id;

    printf("삭제할 일정 번호: ");
    scanf("%d", &schedule_id);

    for (int i = 0; i < *count; i++)
    {
        if (schedules[i].schedule_id == schedule_id)
        {
            for (int j = i; j < *count - 1; j++)
            {
                schedules[j] = schedules[j + 1];
            }

            (*count)--;

            printf("일정이 삭제되었습니다. \n");
            return;
        }
    }
    printf("해당 일정이 없습니다.\n");
}

//여행 일정 검색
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
            printf("\n 일정 번호: %d\n", schedules[i].schedule_id);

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