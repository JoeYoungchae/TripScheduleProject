
/*
파일명: bridge.c
역할:
- Python에서 전달한 request.json 읽기
- AI가 생성한 여행 일정을 C Schedule 구조체로 변환
- 기존 C 일정 추가 및 파일 저장 함수 사용
- 처리 결과를 response.json으로 반환
*/

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "common.h"
#include "schedule_add.h"
#include "file_io.h"
#include "cJSON.h"

#define SAVE_FILE "data/travel_schedules.dat"

#define MAX_PATH_LENGTH 260

/* JSON 파일 읽기 */
char* read_json_file(const char* filename)
{
    FILE* fp;
    long file_size;
    char* buffer;

    fp = fopen(filename, "rb");

    if (fp == NULL)
        return NULL;

    fseek(fp, 0, SEEK_END);
    file_size = ftell(fp);
    rewind(fp);

    if (file_size < 0)
    {
        fclose(fp);
        return NULL;
    }

    buffer = (char*)malloc((size_t)file_size + 1);

    if (buffer == NULL)
    {
        fclose(fp);
        return NULL;
    }

    fread(buffer, 1, (size_t)file_size, fp);
    buffer[file_size] = '\0';

    fclose(fp);

    return buffer;
}

/* JSON 파일 저장 */
int write_json_file(const char* filename, cJSON* json)
{
    FILE* fp;
    char* text;

    if (filename == NULL || json == NULL)
        return 0;

    text = cJSON_Print(json);

    if (text == NULL)
        return 0;

    fp = fopen(filename, "w");

    if (fp == NULL)
    {
        free(text);
        return 0;
    }

    fprintf(fp, "%s", text);

    fclose(fp);
    free(text);

    return 1;
}

/* JSON 문자열 가져오기 */
const char* get_json_string(cJSON* object, const char* key)
{
    cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);

    if (!cJSON_IsString(item) || item->valuestring == NULL)
        return NULL;

    return item->valuestring;
}

/* JSON 숫자 가져오기 */
int get_json_integer(cJSON* object, const char* key, int* result)
{
    cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);
    double value;

    if (!cJSON_IsNumber(item))
        return 0;

    value = item->valuedouble;

    if (value < 0 || value > INT_MAX)
        return 0;

    *result = (int)(value + 0.5);

    return 1;
}

/* 현재 일정 중 가장 큰 ID 찾기 */
int get_next_id(Schedule schedules[], int count)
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

/* 기존 일정 목록을 JSON에 추가 */
void add_schedules_to_json(cJSON* response,
    Schedule schedules[], int count)
{
    cJSON* array;
    cJSON* item;
    int i;

    array = cJSON_CreateArray();

    if (array == NULL)
        return;

    for (i = 0; i < count; i++)
    {
        item = cJSON_CreateObject();

        if (item == NULL)
            continue;

        cJSON_AddNumberToObject(
            item, "id", schedules[i].schedule_id);

        cJSON_AddStringToObject(
            item, "date", schedules[i].date);

        cJSON_AddStringToObject(
            item, "time", schedules[i].time);

        cJSON_AddStringToObject(
            item, "place", schedules[i].place);

        cJSON_AddStringToObject(
            item, "activity", schedules[i].activity);

        cJSON_AddNumberToObject(
            item, "estimated_cost", schedules[i].estimated_cost);

        cJSON_AddItemToArray(array, item);
    }

    cJSON_AddItemToObject(response, "schedules", array);
}

/* 응답 JSON 생성 */
void write_response(
    const char* filename,
    int success,
    const char* message,
    Schedule schedules[],
    int count)
{
    cJSON* response;

    response = cJSON_CreateObject();

    if (response == NULL)
        return;

    cJSON_AddBoolToObject(response, "success", success);
    cJSON_AddStringToObject(response, "message", message);

    add_schedules_to_json(response, schedules, count);

    write_json_file(filename, response);

    cJSON_Delete(response);
}

/* AI 일정 JSON을 C 일정으로 변환하고 저장 */
int import_ai_schedules(
    cJSON* root,
    Schedule schedules[],
    int* count)
{
    cJSON* schedule_array;
    cJSON* item;

    const char* date;
    const char* time;
    const char* place;
    const char* activity;

    int estimated_cost;
    int next_id;
    int i;

    /* JSON이 배열인지 객체인지 확인 */
    if (cJSON_IsArray(root))
    {
        schedule_array = root;
    }
    else
    {
        schedule_array =
            cJSON_GetObjectItemCaseSensitive(root, "schedules");
    }

    if (!cJSON_IsArray(schedule_array))
        return 0;

    next_id = get_next_id(schedules, *count);

    if (next_id <= 0)
        return 0;

    cJSON_ArrayForEach(item, schedule_array)
    {
        date = get_json_string(item, "date");
        time = get_json_string(item, "time");
        place = get_json_string(item, "place");
        activity = get_json_string(item, "activity");

        if (date == NULL ||
            time == NULL ||
            place == NULL ||
            activity == NULL)
        {
            return 0;
        }

        if (!get_json_integer(item, "estimated_cost",
            &estimated_cost))
        {
            return 0;
        }

        if (*count >= MAX_SCHEDULES)
            return 0;

        if (next_id > INT_MAX)
            return 0;

        if (!add_schedule(
            schedules,
            count,
            next_id,
            date,
            time,
            place,
            activity,
            estimated_cost))
        {
            return 0;
        }

        next_id++;
    }

    return 1;
}

/* 프로그램 실행 */
int main(int argc, char* argv[])
{
    char input_path[MAX_PATH_LENGTH];
    char output_path[MAX_PATH_LENGTH];

    char* json_text;
    cJSON* root;

    Schedule schedules[MAX_SCHEDULES];
    int count = 0;

    FILE* fp;

    /* 기본 파일 경로 */
    strcpy(input_path, "data/request.json");
    strcpy(output_path, "data/response.json");

    /* 실행 인자 확인 */
    if (argc == 5 &&
        strcmp(argv[1], "--input") == 0 &&
        strcmp(argv[3], "--output") == 0)
    {
        if (strlen(argv[2]) >= MAX_PATH_LENGTH ||
            strlen(argv[4]) >= MAX_PATH_LENGTH)
        {
            return 1;
        }

        strcpy(input_path, argv[2]);
        strcpy(output_path, argv[4]);
    }
    else if (argc != 1)
    {
        printf("사용법: bridge.exe --input request.json --output response.json\n");
        return 1;
    }

    /* 기존 일정 불러오기 */
    fp = fopen(SAVE_FILE, "rb");

    if (fp != NULL)
    {
        fclose(fp);

        if (!load_schedules(SAVE_FILE, schedules, &count))
        {
            printf("기존 일정 불러오기에 실패했습니다.\n");
            return 1;
        }
    }

    /* Python JSON 파일 읽기 */
    json_text = read_json_file(input_path);

    if (json_text == NULL)
    {
        write_response(
            output_path, 0,
            "request.json 파일을 읽을 수 없습니다.",
            schedules, count);

        return 1;
    }

    /* JSON 해석 */
    root = cJSON_Parse(json_text);
    free(json_text);

    if (root == NULL)
    {
        write_response(
            output_path, 0,
            "JSON 형식이 올바르지 않습니다.",
            schedules, count);

        return 1;
    }

    /* AI 일정 추가 */
    if (!import_ai_schedules(root, schedules, &count))
    {
        cJSON_Delete(root);

        write_response(
            output_path, 0,
            "여행 일정 변환에 실패했습니다.",
            schedules, count);

        return 1;
    }

    cJSON_Delete(root);

    /* C 일정 파일에 저장 */
    if (!save_schedules(SAVE_FILE, schedules, count))
    {
        write_response(
            output_path, 0,
            "일정 파일 저장에 실패했습니다.",
            schedules, count);

        return 1;
    }

    /* Python으로 결과 반환 */
    write_response(
        output_path, 1,
        "AI 여행 일정이 성공적으로 저장되었습니다.",
        schedules, count);

    printf("AI 여행 일정 저장 완료!\n");
    printf("전체 일정 개수: %d\n", count);

    return 0;
}
