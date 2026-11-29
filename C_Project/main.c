/*
파일명: main.c
역할: C 여행 일정 관리 기능 통합 및 테스트
*/
#pragma warning(disable:4996)
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "common.h"
#include "schedule_add.h"
#include "schedule_view.h"
#include "schedule_search.h"
#include "schedule_edit.h"
#include "schedule_delete.h"
#include "cost.h"
#include "file_io.h"

#define SAVE_FILE "data/travel_schedules.dat"

// 문자열 입력
void input_string(const char* message, char* buffer, int size)
{
    int ch;

    printf("%s", message);

    if (fgets(buffer, size, stdin) != NULL)
    {
        // 입력 문자열에 개행이 있는지 확인
        if (strchr(buffer, '\n') != NULL)
        {
            buffer[strcspn(buffer, "\n")] = '\0';
        }
        else
        {
            // 버퍼에 개행이 포함되지 않았으면 남은 입력 제거
            while ((ch = getchar()) != '\n' && ch != EOF);
        }
    }
}

// 다음 일정 번호 생성
int get_next_schedule_id(Schedule schedules[], int count)
{
    int max_id = 0;
    int i;

    for (i = 0; i < count; i++)
    {
        if (schedules[i].schedule_id > max_id)
            max_id = schedules[i].schedule_id;
    }

    return max_id + 1;
}

// 메뉴 출력
int show_menu(void)
{
    int choice;

    printf("\n========== 여행 일정 관리 ==========\n");
    printf("1. 일정 추가\n");
    printf("2. 일정 조회\n");
    printf("3. 일정 검색\n");
    printf("4. 일정 수정\n");
    printf("5. 일정 삭제\n");
    printf("6. 경비 계산\n");
    printf("7. 일정 저장\n");
    printf("8. 일정 불러오기\n");
    printf("0. 종료\n");
    printf("=================================\n");
    printf("선택: ");

    if (scanf("%d", &choice) != 1)
    {
        while (getchar() != '\n');
        return -1;
    }

    // 입력 뒤 남은 줄 제거
    while (getchar() != '\n');

    return choice;
}

int main(void)
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    Schedule schedules[MAX_SCHEDULES] = { 0 };
    int count = 0;
    int choice;

    CostInfo cost = { 0 };

    while (1)
    {
        choice = show_menu();

        switch (choice)
        {
        case 1:
        {
            int id;
            char date[11];
            char time[6];
            char place[100];
            char activity[200];
            int estimated_cost;

            id = get_next_schedule_id(schedules, count);

            input_string("날짜 (YYYY-MM-DD): ", date, sizeof(date));
            input_string("시간 (HH:MM): ", time, sizeof(time));
            input_string("장소: ", place, sizeof(place));
            input_string("활동: ", activity, sizeof(activity));

            printf("예상 비용: ");
            scanf("%d", &estimated_cost);
            while (getchar() != '\n');

            if (add_schedule(
                schedules, &count, id,
                date, time, place, activity, estimated_cost))
            {
                printf("일정 추가 성공!\n");
            }
            else
            {
                printf("일정 추가 실패!\n");
            }

            break;
        }

        case 2:
            view_schedules(schedules, count);
            break;

        case 3:
            search_schedule(schedules, count);
            break;

        case 4:
        {
            int id;
            char date[11];
            char time[6];
            char place[100];
            char activity[200];
            int estimated_cost;

            printf("수정할 일정 번호: ");
            scanf("%d", &id);
            while (getchar() != '\n');

            input_string("새 날짜 (YYYY-MM-DD): ", date, sizeof(date));
            input_string("새 시간 (HH:MM): ", time, sizeof(time));
            input_string("새 장소: ", place, sizeof(place));
            input_string("새 활동: ", activity, sizeof(activity));

            printf("새 예상 비용: ");
            scanf("%d", &estimated_cost);
            while (getchar() != '\n');

            if (edit_schedule(
                schedules, count, id,
                date, time, place, activity, estimated_cost))
            {
                printf("일정 수정 성공!\n");
            }
            else
            {
                printf("일정 수정 실패!\n");
            }

            break;
        }

        case 5:
        {
            int id;

            printf("삭제할 일정 번호: ");
            scanf("%d", &id);
            while (getchar() != '\n');

            if (delete_schedule(schedules, &count, id))
            {
                printf("일정 삭제 성공!\n");
            }
            else
            {
                printf("일정 삭제 실패!\n");
            }

            break;
        }

        case 6:
        {
            int budget;
            int result;

            printf("항공권 비용: ");
            scanf("%d", &cost.flight_cost);

            printf("숙박 비용: ");
            scanf("%d", &cost.lodging_cost);

            printf("식비: ");
            scanf("%d", &cost.food_cost);

            printf("교통비: ");
            scanf("%d", &cost.transport_cost);

            printf("기타 비용: ");
            scanf("%d", &cost.other_cost);

            printf("여행 예산: ");
            scanf("%d", &budget);

            while (getchar() != '\n');

            if (calculate_total_cost(&cost))
            {
                printf("\n총 여행 경비: %d원\n", cost.total_cost);

                result = check_budget(&cost, budget);

                if (result == 1)
                    printf("예산 범위 내입니다.\n");
                else if (result == 0)
                    printf("예산을 초과했습니다.\n");
                else
                    printf("예산 확인 오류!\n");
            }
            else
            {
                printf("경비 계산 실패! 입력값을 확인하세요.\n");
            }

            break;
        }

        case 7:
            if (save_schedules(SAVE_FILE, schedules, count))
                printf("일정 저장 성공!\n");
            else
                printf("일정 저장 실패!\n");
            break;

        case 8:
            if (load_schedules(SAVE_FILE, schedules, &count))
                printf("일정 불러오기 성공! (%d개)\n", count);
            else
                printf("일정 불러오기 실패!\n");
            break;

        case 0:
            printf("프로그램을 종료합니다.\n");
            return 0;

        default:
            printf("잘못된 메뉴 선택입니다.\n");
            break;
        }
    }

    return 0;
}