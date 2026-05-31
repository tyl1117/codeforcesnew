#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"

#include "fetch.h"
#include "process.h"
#include "save.h"

int main(int argc, char *argv[])
{
    char handle[64];

    if(argc >= 2)
    {
        strcpy(handle, argv[1]);
    }
    else
    {
        printf("Please enter your Codeforces username: ");
        scanf("%63s", handle);
    }

    printf("Start crawling user %s...\n", handle);

    char *infoData = fetch_user_info(handle);
    char *ratingData = fetch_user_rating(handle);
    char *statusData = fetch_user_status(handle);

    if(!infoData || !ratingData || !statusData){
        printf("Fetch failed\n");
        system("pause");
        return 1;
    }
    cJSON *infoRoot = cJSON_Parse(infoData);
    cJSON *ratingRoot = cJSON_Parse(ratingData);
    cJSON *statusRoot = cJSON_Parse(statusData);

    if(!infoRoot || !ratingRoot || !statusRoot)
    {
        printf("JSON parse failed\n");
        system("pause");
        return 1;
    }

    cJSON *outputRoot = cJSON_CreateObject();

    process_user_info(infoRoot, outputRoot);
    process_rating(ratingRoot, outputRoot);
    process_submissions(statusRoot, outputRoot);
    process_contest_details(ratingRoot, statusRoot, outputRoot);

    cJSON *ratingResult = cJSON_GetObjectItem(ratingRoot, "result");
    if(ratingResult)
    {
        int contestCount = cJSON_GetArraySize(ratingResult);

        cJSON *standingsList = cJSON_CreateArray();

        for(int i = 0; i < contestCount; ++i)
        {
            cJSON *contest = cJSON_GetArrayItem(ratingResult, i);
            if(!contest) continue;

            cJSON *contestId = cJSON_GetObjectItem(contest, "contestId");
            if(!contestId) continue;

            int id = contestId->valueint;

            char *standingsData = fetch_user_standings(id);
            if(!standingsData) continue;

            cJSON *standingsRoot = cJSON_Parse(standingsData);
            free(standingsData);

            if(!standingsRoot)
            {
                printf("Warning: Failed to parse standings for contest %d\n", id);
                continue;
            }

            cJSON *contestStandings = cJSON_CreateObject();
            cJSON_AddNumberToObject(contestStandings, "contestId", id);

            cJSON *contestName = cJSON_GetObjectItem(contest, "contestName");
            if(contestName)
            {
                cJSON_AddStringToObject(contestStandings, "contestName", contestName->valuestring);
            }

            process_standings(standingsRoot, handle, contestStandings);

            cJSON_AddItemToArray(standingsList, contestStandings);

            cJSON_Delete(standingsRoot);
        }

        cJSON_AddItemToObject(outputRoot, "standings", standingsList);
    }

    save_json_to_file(outputRoot, "user_full.json");

    printf("Generate user_full.json success\n");

    cJSON_Delete(infoRoot);
    cJSON_Delete(ratingRoot);
    cJSON_Delete(statusRoot);
    cJSON_Delete(outputRoot);

    free(infoData);
    free(ratingData);
    free(statusData);

    printf("Press any key to exit...\n");
    system("pause");

    return 0;
}