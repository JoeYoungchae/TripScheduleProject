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

/* --------------------------------------------------
   JSON 파일 읽기
-------------------------------------------------- */

char* read_json_file(const char* filename)
{
    FILE* fp = NULL;
    long file_size;
    char* buffer;

    if (fopen_s(&fp, filename, "rb") != 0 || fp == NULL)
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

    if (fread(buffer, 1, (size_t)file_size, fp) != (size_t)file_size)
    {
        free(buffer);
        fclose(fp);
        return NULL;
    }

    buffer[file_size] = '\0';

    fclose(fp);
    return buffer;
}

/* --------------------------------------------------
   JSON 파일 저장
-------------------------------------------------- */

int write_json_file(const char* filename, cJSON* json)
{
    FILE* fp = NULL;
    char* output;

    if (json == NULL)
        return 0;

    output = cJSON_PrintUnformatted(json);

    if (output == NULL)
        return 0;

    if (fopen_s(&fp, filename, "w") != 0 || fp == NULL)
    {
        free(output);
        return 0;
    }

    if (fputs(output, fp) < 0)
    {
        fclose(fp);
        free(output);
        return 0;
    }

    fclose(fp);
    free(output);

    return 1;
}

/* --------------------------------------------------
   JSON 문자열 가져오기
-------------------------------------------------- */

int get_json_string(
    cJSON* object,
    const char* key,
    char* output,
    size_t output_size
)
{
    cJSON* item;

    if (object == NULL || key == NULL || output == NULL)
        return 0;

    item = cJSON_GetObjectItemCaseSensitive(object, key);

    if (!cJSON_IsString(item) || item->valuestring == NULL)
        return 0;

    if (strlen(item->valuestring) >= output_size)
        return 0;

    strcpy_s(output, output_size, item->valuestring);

    return 1;
}

/* --------------------------------------------------
   JSON 정수 가져오기
-------------------------------------------------- */

int get_json_integer(
    cJSON* object,
    const char* key,
    int* output
)
{
    cJSON* item;
    double value;

    if (object == NULL || key == NULL || output == NULL)
        return 0;

    item = cJSON_GetObjectItemCaseSensitive(object, key);

    if (!cJSON_IsNumber(item))
        return 0;

    value = item->valuedouble;

    if (value < 0 || value > INT_MAX)
        return 0;

    if (value != (double)(int)value)
        return 0;

    *output = (int)value;

    return 1;
}

/* --------------------------------------------------
   다음 일정 ID 계산
-------------------------------------------------- */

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

/* --------------------------------------------------
   일정 배열을 JSON으로 변환
-------------------------------------------------- */

void add_schedules_to_json(
    cJSON* root,
    Schedule schedules[],
    int count
)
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
        {
            cJSON_Delete(array);
            return;
        }

        cJSON_AddNumberToObject(
            item, "id", schedules[i].schedule_id
        );

        cJSON_AddStringToObject(
            item, "date", schedules[i].date
        );

        cJSON_AddStringToObject(
            item, "time", schedules[i].time
        );

        cJSON_AddStringToObject(
            item, "place", schedules[i].place
        );

        cJSON_AddStringToObject(
            item, "activity", schedules[i].activity
        );

        cJSON_AddNumberToObject(
            item, "estimated_cost", schedules[i].estimated_cost
        );

        cJSON_AddItemToArray(array, item);
    }

    cJSON_AddItemToObject(root, "schedules", array);
}

/* --------------------------------------------------
   응답 JSON 작성
-------------------------------------------------- */

int write_response(
    const char* filename,
    int success,
    const char* message,
    Schedule schedules[],
    int count
)
{
    cJSON* root;

    root = cJSON_CreateObject();

    if (root == NULL)
        return 0;

    cJSON_AddBoolToObject(root, "success", success);

    cJSON_AddStringToObject(
        root,
        "message",
        message != NULL ? message : ""
    );

    if (!success)
    {
        cJSON_AddStringToObject(
            root,
            "error",
            message != NULL ? message : "처리 실패"
        );
    }

    add_schedules_to_json(root, schedules, count);

    if (!write_json_file(filename, root))
    {
        cJSON_Delete(root);
        return 0;
    }

    cJSON_Delete(root);

    return 1;
}

/* --------------------------------------------------
   일정 데이터 가져오기
-------------------------------------------------- */

int get_schedule_fields(
    cJSON* object,
    char* date,
    char* time,
    char* place,
    char* activity,
    int* estimated_cost
)
{
    if (!get_json_string(object, "date", date, 11))
        return 0;

    if (!get_json_string(object, "time", time, 6))
        return 0;

    if (!get_json_string(object, "place", place, 100))
        return 0;

    if (!get_json_string(object, "activity", activity, 200))
        return 0;

    if (!get_json_integer(object, "estimated_cost", estimated_cost))
        return 0;

    return 1;
}

/* --------------------------------------------------
   AI 일정 가져오기
-------------------------------------------------- */

int import_ai_schedules(
    cJSON* root,
    Schedule schedules[],
    int* count
)
{
    cJSON* array;
    cJSON* item;

    char date[11];
    char time[6];
    char place[100];
    char activity[200];

    int estimated_cost;
    int next_id;
    int i;
    int array_size;

    if (cJSON_IsArray(root))
    {
        array = root;
    }
    else
    {
        array = cJSON_GetObjectItemCaseSensitive(root, "schedules");
    }

    if (!cJSON_IsArray(array))
        return 0;

    array_size = cJSON_GetArraySize(array);
    next_id = get_next_id(schedules, *count);

    for (i = 0; i < array_size; i++)
    {
        item = cJSON_GetArrayItem(array, i);

        if (!get_schedule_fields(
            item,
            date,
            time,
            place,
            activity,
            &estimated_cost
        ))
        {
            return 0;
        }

        if (!add_schedule(
            schedules,
            count,
            next_id,
            date,
            time,
            place,
            activity,
            estimated_cost
        ))
        {
            return 0;
        }

        next_id++;
    }

    return 1;
}

/* --------------------------------------------------
   직접 일정 추가
-------------------------------------------------- */

int add_manual_schedule(
    cJSON* root,
    Schedule schedules[],
    int* count
)
{
    cJSON* schedule;

    char date[11];
    char time[6];
    char place[100];
    char activity[200];

    int estimated_cost;
    int next_id;

    schedule = cJSON_GetObjectItemCaseSensitive(root, "schedule");

    if (!get_schedule_fields(
        schedule,
        date,
        time,
        place,
        activity,
        &estimated_cost
    ))
    {
        return 0;
    }

    next_id = get_next_id(schedules, *count);

    return add_schedule(
        schedules,
        count,
        next_id,
        date,
        time,
        place,
        activity,
        estimated_cost
    );
}

/* --------------------------------------------------
   일정 수정
-------------------------------------------------- */

int update_schedule(
    cJSON* root,
    Schedule schedules[],
    int count
)
{
    cJSON* schedule;

    char date[11];
    char time[6];
    char place[100];
    char activity[200];

    int estimated_cost;
    int schedule_id;
    int i;

    Schedule temp[1];
    int temp_count = 0;

    if (!get_json_integer(root, "schedule_id", &schedule_id))
        return 0;

    if (schedule_id <= 0)
        return 0;

    schedule = cJSON_GetObjectItemCaseSensitive(root, "schedule");

    if (!get_schedule_fields(
        schedule,
        date,
        time,
        place,
        activity,
        &estimated_cost
    ))
    {
        return 0;
    }

    /* 새 일정 추가 함수를 이용해 입력값 검증 */
    if (!add_schedule(
        temp,
        &temp_count,
        schedule_id,
        date,
        time,
        place,
        activity,
        estimated_cost
    ))
    {
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        if (schedules[i].schedule_id == schedule_id)
        {
            schedules[i] = temp[0];
            return 1;
        }
    }

    return 0;
}

/* --------------------------------------------------
   일정 삭제
-------------------------------------------------- */

int delete_schedule(
    cJSON* root,
    Schedule schedules[],
    int* count
)
{
    int schedule_id;
    int i;
    int j;

    if (!get_json_integer(root, "schedule_id", &schedule_id))
        return 0;

    if (schedule_id <= 0)
        return 0;

    for (i = 0; i < *count; i++)
    {
        if (schedules[i].schedule_id == schedule_id)
        {
            for (j = i; j < *count - 1; j++)
            {
                schedules[j] = schedules[j + 1];
            }

            (*count)--;

            return 1;
        }
    }

    return 0;
}

/* --------------------------------------------------
   메인 함수
-------------------------------------------------- */

int main(int argc, char* argv[])
{
    char input_path[MAX_PATH_LENGTH] = "";
    char output_path[MAX_PATH_LENGTH] = "";

    char* json_text = NULL;
    char action[50] = "";

    char message[200] = "";

    cJSON* root = NULL;
    cJSON* action_item;

    Schedule schedules[MAX_SCHEDULES];
    Schedule backup[MAX_SCHEDULES];

    int count = 0;
    int backup_count = 0;

    int i;
    int success = 0;
    int save_required = 0;

    FILE* fp = NULL;

    /* ------------------------------------------
       실행 인자 확인
    ------------------------------------------ */

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--input") == 0 && i + 1 < argc)
        {
            strcpy_s(input_path, sizeof(input_path), argv[++i]);
        }
        else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc)
        {
            strcpy_s(output_path, sizeof(output_path), argv[++i]);
        }
    }

    if (strlen(input_path) == 0 || strlen(output_path) == 0)
    {
        printf("입력 또는 출력 파일 경로가 없습니다.\n");
        return 1;
    }

    /* ------------------------------------------
       기존 일정 불러오기
    ------------------------------------------ */

    memset(schedules, 0, sizeof(schedules));

    if (fopen_s(&fp, SAVE_FILE, "rb") == 0 && fp != NULL)
    {
        fclose(fp);
        fp = NULL;

        if (!load_schedules(SAVE_FILE, schedules, &count))
        {
            strcpy_s(message, sizeof(message),
                "기존 일정 파일을 불러오지 못했습니다.");

            write_response(
                output_path, 0, message, schedules, count
            );

            return 0;
        }
    }

    /* 원본 데이터 백업 */
    memcpy(backup, schedules, sizeof(schedules));
    backup_count = count;

    /* ------------------------------------------
       요청 JSON 읽기
    ------------------------------------------ */

    json_text = read_json_file(input_path);

    if (json_text == NULL)
    {
        strcpy_s(message, sizeof(message),
            "요청 파일을 읽을 수 없습니다.");

        write_response(
            output_path, 0, message, schedules, count
        );

        return 0;
    }

    root = cJSON_Parse(json_text);
    free(json_text);

    if (root == NULL)
    {
        strcpy_s(message, sizeof(message),
            "JSON 형식이 올바르지 않습니다.");

        write_response(
            output_path, 0, message, schedules, count
        );

        return 0;
    }

    /* ------------------------------------------
       요청 action 확인
    ------------------------------------------ */

    action_item = cJSON_GetObjectItemCaseSensitive(root, "action");

    if (cJSON_IsString(action_item) && action_item->valuestring != NULL)
    {
        strcpy_s(action, sizeof(action), action_item->valuestring);
    }
    else
    {
        /* 이전 버전 요청과의 호환 */
        strcpy_s(action, sizeof(action), "import_ai_schedule");
    }

    /* ------------------------------------------
       요청 종류에 따라 실행
    ------------------------------------------ */

    if (strcmp(action, "list_schedules") == 0)
    {
        success = 1;
        save_required = 0;

        strcpy_s(message, sizeof(message),
            "저장된 일정을 불러왔습니다.");
    }
    else if (strcmp(action, "add_schedule") == 0)
    {
        success = add_manual_schedule(root, schedules, &count);
        save_required = success;

        strcpy_s(message, sizeof(message),
            success ? "일정을 추가했습니다." :
            "일정 추가에 실패했습니다.");
    }
    else if (strcmp(action, "update_schedule") == 0)
    {
        success = update_schedule(root, schedules, count);
        save_required = success;

        strcpy_s(message, sizeof(message),
            success ? "일정을 수정했습니다." :
            "일정 수정에 실패했습니다.");
    }
    else if (strcmp(action, "delete_schedule") == 0)
    {
        success = delete_schedule(root, schedules, &count);
        save_required = success;

        strcpy_s(message, sizeof(message),
            success ? "일정을 삭제했습니다." :
            "일정 삭제에 실패했습니다.");
    }
    else if (strcmp(action, "import_ai_schedule") == 0)
    {
        success = import_ai_schedules(root, schedules, &count);
        save_required = success;

        strcpy_s(message, sizeof(message),
            success ? "AI 일정을 저장했습니다." :
            "AI 일정 저장에 실패했습니다.");
    }
    else
    {
        success = 0;

        strcpy_s(message, sizeof(message),
            "지원하지 않는 요청입니다.");
    }

    /* ------------------------------------------
       실패한 경우 원래 데이터 복구
    ------------------------------------------ */

    if (!success)
    {
        memcpy(schedules, backup, sizeof(schedules));
        count = backup_count;
    }

    /* ------------------------------------------
       변경된 일정 저장
    ------------------------------------------ */

    if (success && save_required)
    {
        if (!save_schedules(SAVE_FILE, schedules, count))
        {
            memcpy(schedules, backup, sizeof(schedules));
            count = backup_count;

            success = 0;

            strcpy_s(message, sizeof(message),
                "일정 파일 저장에 실패했습니다.");
        }
    }

    /* ------------------------------------------
       응답 JSON 작성
    ------------------------------------------ */

    if (!write_response(
        output_path,
        success,
        message,
        schedules,
        count
    ))
    {
        printf("응답 파일 작성에 실패했습니다.\n");
        cJSON_Delete(root);
        return 1;
    }

    printf("%s\n", message);

    cJSON_Delete(root);

    return 0;
}