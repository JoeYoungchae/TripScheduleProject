/*
파일명: file_io.c
역할: 여행 일정 파일 저장 및 불러오기
*/

#include <stdio.h>
#include <string.h>
#include "file_io.h"

// 여행 일정 파일 저장
int save_schedules(const char* filename, Schedule schedules[], int count)
{
    FILE* fp;

    // 잘못된 입력 확인
    if (filename == NULL || schedules == NULL)
        return 0;

    if (count < 0 || count > MAX_SCHEDULES)
        return 0;

    // 파일 열기
    if (fopen_s(&fp, filename, "wb") != 0)
        return 0;

    // 일정 개수 저장
    if (fwrite(&count, sizeof(int), 1, fp) != 1)
    {
        fclose(fp);
        return 0;
    }

    // 일정 데이터 저장
    if (count > 0)
    {
        if (fwrite(schedules, sizeof(Schedule), count, fp) != (size_t)count)
        {
            fclose(fp);
            return 0;
        }
    }

    // 파일 닫기
    if (fclose(fp) != 0)
        return 0;

    return 1;
}


// 여행 일정 파일 불러오기
int load_schedules(const char* filename, Schedule schedules[], int* count)
{
    FILE* fp;
    int loaded_count;
    Schedule temp[MAX_SCHEDULES];

    // 잘못된 입력 확인
    if (filename == NULL || schedules == NULL || count == NULL)
        return 0;

    // 파일 열기
    if (fopen_s(&fp, filename, "rb") != 0)
        return 0;

    // 저장된 일정 개수 읽기
    if (fread(&loaded_count, sizeof(int), 1, fp) != 1)
    {
        fclose(fp);
        return 0;
    }

    // 일정 개수 확인
    if (loaded_count < 0 || loaded_count > MAX_SCHEDULES)
    {
        fclose(fp);
        return 0;
    }

    // 일정 데이터 읽기
    if (loaded_count > 0)
    {
        if (fread(temp, sizeof(Schedule), loaded_count, fp) != (size_t)loaded_count)
        {
            fclose(fp);
            return 0;
        }
    }

    // 파일 닫기
    if (fclose(fp) != 0)
        return 0;

    // 읽어온 데이터 복사
    if (loaded_count > 0)
    {
        memcpy(schedules, temp, sizeof(Schedule) * loaded_count);
    }

    // 일정 개수 갱신
    *count = loaded_count;

    return 1;
}