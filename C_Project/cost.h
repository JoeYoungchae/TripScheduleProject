#ifndef COST_H
#define COST_H

#include "common.h"

// 여행 총 경비 계산
int calculate_total_cost(CostInfo* cost);

// 예산 초과 여부 확인
int check_budget(CostInfo* cost, int budget);

#endif