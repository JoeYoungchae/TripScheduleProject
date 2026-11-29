/*
파일명: cost.c
역할: 여행 경비 계산 및 예산 확인
*/

#include <stddef.h>
#include "cost.h"

// 여행 총 경비 계산
int calculate_total_cost(CostInfo* cost)
{
    // 잘못된 포인터 확인
    if (cost == NULL)
        return 0;

    // 각 경비 항목 확인
    if (cost->flight_cost < 0 ||
        cost->lodging_cost < 0 ||
        cost->food_cost < 0 ||
        cost->transport_cost < 0 ||
        cost->other_cost < 0)
        return 0;

    // 총 경비 계산
    cost->total_cost =
        cost->flight_cost +
        cost->lodging_cost +
        cost->food_cost +
        cost->transport_cost +
        cost->other_cost;

    return 1;
}

// 예산 초과 여부 확인
int check_budget(CostInfo* cost, int budget)
{
    // 잘못된 포인터 확인
    if (cost == NULL)
        return -1;

    // 예산 확인
    if (budget < 0 || cost->total_cost < 0)
        return -1;

    // 예산 이내인 경우
    if (cost->total_cost <= budget)
        return 1;

    // 예산 초과인 경우
    return 0;
}