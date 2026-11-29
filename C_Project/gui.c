/*
파일명: gui.c
역할: 콘솔 메뉴 출력 및 사용자 선택 처리
*/

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "gui.h"

// 메인 메뉴 출력 및 사용자 선택
int show_main_menu(void)
{
    char input[100];
    char* end;
    long choice;

    printf("\n====================================\n");
    printf("       여행 일정 관리 프로그램\n");
    printf("====================================\n");
    printf("1. 여행 일정 추가\n");
    printf("2. 여행 일정 조회\n");
    printf("3. 여행 일정 검색\n");
    printf("4. 여행 일정 수정\n");
    printf("5. 여행 일정 삭제\n");
    printf("6. 여행 경비 계산\n");
    printf("7. 여행 일정 저장\n");
    printf("8. 여행 일정 불러오기\n");
    printf("0. 프로그램 종료\n");
    printf("------------------------------------\n");
    printf("메뉴 선택: ");

    // 사용자 입력 받기
    if (fgets(input, sizeof(input), stdin) == NULL)
        return -1;

    // 숫자로 변환
    choice = strtol(input, &end, 10);

    // 숫자가 입력되지 않은 경우
    if (end == input)
        return -1;

    // 숫자 뒤에 불필요한 문자가 있는지 확인
    while (*end != '\0' && isspace((unsigned char)*end))
        end++;

    if (*end != '\0')
        return -1;

    // 메뉴 범위 확인
    if (choice < 0 || choice > 8)
        return -1;

    return (int)choice;
}