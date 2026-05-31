#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "process.h"

const char* get_cf_rank_title(int rating){
    if(rating < 1200)
        return "Newbie";
    if(rating < 1400)
        return "Pupil";
    if(rating < 1600)
        return "Specialist";
    if(rating < 1900)
        return "Expert";
    if(rating < 2100)
        return "Candidate Master";
    if(rating < 2300)
        return "Master";
    if(rating < 2400)
        return "International Master";
    if(rating < 2600)
        return "Grandmaster";
    if(rating < 3000)
        return "International Grandmaster";
    return "Legendary Grandmaster";
}

void process_user_info(cJSON *infoRoot, cJSON *outputRoot){
    cJSON *result = cJSON_GetObjectItem(infoRoot, "result");
    if(!result) return;

    cJSON *user = cJSON_GetArrayItem(result,0);
    if(!user) return;

    cJSON *handle = cJSON_GetObjectItem(user, "handle");
    cJSON *rank = cJSON_GetObjectItem(user, "rank");
    cJSON *rating = cJSON_GetObjectItem(user, "rating");
    cJSON *maxRating = cJSON_GetObjectItem(user, "maxRating");
    cJSON *avatar = cJSON_GetObjectItem(user, "avatar");

    if(handle) cJSON_AddStringToObject(outputRoot, "handle", handle->valuestring);
    if(rank) cJSON_AddStringToObject(outputRoot, "rank", rank->valuestring);

    if(rating){
        cJSON_AddNumberToObject(outputRoot, "currentRating", rating->valueint);
        cJSON_AddStringToObject(outputRoot, "rankTitle", get_cf_rank_title(rating->valueint));
    }

    if(maxRating) cJSON_AddNumberToObject(outputRoot, "maxRating", maxRating->valueint);
    if(avatar) cJSON_AddStringToObject(outputRoot, "avatar", avatar->valuestring);
}

void process_rating(cJSON *ratingRoot, cJSON *outputRoot)
{
    cJSON *result = cJSON_GetObjectItem(ratingRoot, "result");
    if(!result) return;

    cJSON *ratingArray = cJSON_CreateArray();
    int size = cJSON_GetArraySize(result);
    int recent180Count = 0;
    int max180Rating = 0;
    time_t now = time(NULL);

    for(int i = size - 1; i >= 0; --i)
    {
        cJSON *contest = cJSON_GetArrayItem(result, i);
        if(!contest) continue;

        cJSON *obj = cJSON_CreateObject();

        cJSON *contestName = cJSON_GetObjectItem(contest, "contestName");
        cJSON *rank = cJSON_GetObjectItem(contest, "rank");
        cJSON *oldRating = cJSON_GetObjectItem(contest, "oldRating");
        cJSON *newRating = cJSON_GetObjectItem(contest, "newRating");
        cJSON *contestId = cJSON_GetObjectItem(contest, "contestId");
        cJSON *contestTime = cJSON_GetObjectItem(contest, "ratingUpdateTimeSeconds");

        if(contestName) cJSON_AddStringToObject(obj, "contestName", contestName->valuestring);
        if(rank) cJSON_AddNumberToObject(obj, "rank", rank->valueint);
        if(oldRating) cJSON_AddNumberToObject(obj, "oldRating", oldRating->valueint);
        if(newRating) cJSON_AddNumberToObject(obj, "newRating", newRating->valueint);
        if(contestId) cJSON_AddNumberToObject(obj, "contestId", contestId->valueint);

        if(contestTime)
        {
            cJSON_AddNumberToObject(obj, "contestTime", contestTime->valuedouble);
            long diff = now - contestTime->valuedouble;
            if(diff <= 180 * 24 * 3600)
            {
                recent180Count++;
                if(newRating && newRating->valueint > max180Rating)
                    max180Rating = newRating->valueint;
            }
        }

        cJSON_AddItemToArray(ratingArray, obj);
    }

    cJSON_AddNumberToObject(outputRoot, "contestCount", size);
    cJSON_AddNumberToObject(outputRoot, "recent180Count", recent180Count);
    cJSON_AddNumberToObject(outputRoot, "max180Rating", max180Rating);
    cJSON_AddItemToObject(outputRoot, "ratingHistory", ratingArray);
}

void process_submissions(cJSON *statusRoot, cJSON *outputRoot)
{
    cJSON *result = cJSON_GetObjectItem(statusRoot, "result");
    if(!result) return;

    cJSON *allStats = cJSON_CreateObject();
    cJSON *yearStats = cJSON_CreateObject();
    cJSON *halfStats = cJSON_CreateObject();
    cJSON *monthStats = cJSON_CreateObject();

    time_t now = time(NULL);
    int size = cJSON_GetArraySize(result);

    char solvedMap[10000][64];
    int solvedCount = 0;

    for(int i = 0; i < size; ++i){
        cJSON *sub = cJSON_GetArrayItem(result, i);
        if(!sub) continue;

        cJSON *verdict = cJSON_GetObjectItem(sub, "verdict");
        if(!verdict) continue;
        if(strcmp(verdict->valuestring, "OK") != 0) continue;

        cJSON *problem = cJSON_GetObjectItem(sub, "problem");
        if(!problem) continue;

        cJSON *contestId = cJSON_GetObjectItem(sub, "contestId");
        cJSON *index = cJSON_GetObjectItem(problem, "index");
        if(!contestId || !index) continue;

        char uniqueKey[64];
        sprintf(uniqueKey, "%d_%s", contestId->valueint, index->valuestring);

        int alreadySolved = 0;
        for(int k = 0; k < solvedCount; ++k)
        {
            if(strcmp(solvedMap[k], uniqueKey) == 0){ alreadySolved = 1; break; }
        }
        if(alreadySolved) continue;

        strcpy(solvedMap[solvedCount], uniqueKey);
        solvedCount++;

        cJSON *rating = cJSON_GetObjectItem(problem, "rating");
        if(!rating) continue;

        int r = rating->valueint;
        char key[32];
        sprintf(key, "%d", r);

        cJSON *all = cJSON_GetObjectItem(allStats, key);
        if(all) cJSON_SetNumberValue(all, all->valuedouble + 1);
        else cJSON_AddNumberToObject(allStats, key, 1);

        cJSON *createTime = cJSON_GetObjectItem(sub, "creationTimeSeconds");
        if(!createTime) continue;

        long diff = now - createTime->valuedouble;

        if(diff <= 365 * 24 * 3600)
        {
            cJSON *t = cJSON_GetObjectItem(yearStats, key);
            if(t) cJSON_SetNumberValue(t, t->valuedouble + 1);
            else cJSON_AddNumberToObject(yearStats, key, 1);
        }

        if(diff <= 180 * 24 * 3600)
        {
            cJSON *t = cJSON_GetObjectItem(halfStats, key);
            if(t) cJSON_SetNumberValue(t, t->valuedouble + 1);
            else cJSON_AddNumberToObject(halfStats, key, 1);
        }

        if(diff <= 30 * 24 * 3600)
        {
            cJSON *t = cJSON_GetObjectItem(monthStats, key);
            if(t) cJSON_SetNumberValue(t, t->valuedouble + 1);
            else cJSON_AddNumberToObject(monthStats, key, 1);
        }
    }

    cJSON_AddItemToObject(outputRoot, "allProblemStats", allStats);
    cJSON_AddItemToObject(outputRoot, "yearProblemStats", yearStats);
    cJSON_AddItemToObject(outputRoot, "halfYearProblemStats", halfStats);
    cJSON_AddItemToObject(outputRoot, "monthProblemStats", monthStats);
}

void process_contest_details(cJSON *ratingRoot, cJSON *statusRoot, cJSON *outputRoot)
{
    cJSON *ratingResult = cJSON_GetObjectItem(ratingRoot, "result");
    cJSON *statusResult = cJSON_GetObjectItem(statusRoot, "result");
    if(!ratingResult || !statusResult) return;

    cJSON *contestArray = cJSON_CreateArray();
    int ratingSize = cJSON_GetArraySize(ratingResult);

    for(int i = ratingSize - 1; i >= 0; --i)
    {
        cJSON *contest = cJSON_GetArrayItem(ratingResult, i);
        if(!contest) continue;

        cJSON *contestName = cJSON_GetObjectItem(contest, "contestName");
        if(!contestName) continue;

        cJSON *contestId = cJSON_GetObjectItem(contest, "contestId");
        if(!contestId) continue;
        int cid = contestId->valueint;

        cJSON *contestObj = cJSON_CreateObject();
        cJSON_AddStringToObject(contestObj, "contestName", contestName->valuestring);
        cJSON_AddNumberToObject(contestObj, "contestId", cid);

        cJSON *rank = cJSON_GetObjectItem(contest, "rank");
        cJSON *oldRating = cJSON_GetObjectItem(contest, "oldRating");
        cJSON *newRating = cJSON_GetObjectItem(contest, "newRating");
        cJSON *contestTime = cJSON_GetObjectItem(contest, "ratingUpdateTimeSeconds");

        if(rank) cJSON_AddNumberToObject(contestObj, "rank", rank->valueint);
        if(oldRating) cJSON_AddNumberToObject(contestObj, "oldRating", oldRating->valueint);
        if(newRating) cJSON_AddNumberToObject(contestObj, "newRating", newRating->valueint);
        if(contestTime) cJSON_AddNumberToObject(contestObj, "contestTime", contestTime->valuedouble);

        
        cJSON *problemArray = cJSON_CreateArray();
        int solvedDuringContest = 0;
        int upsolveCount = 0;

        char solvedProblems[256][16];
        int solvedProblemCount = 0;
        int statusSize = cJSON_GetArraySize(statusResult);

        for(int j = 0; j < statusSize; ++j)
        {
            cJSON *sub = cJSON_GetArrayItem(statusResult, j);
            if(!sub) continue;

            cJSON *subContestId = cJSON_GetObjectItem(sub, "contestId");
            if(!subContestId) continue;
            if(subContestId->valueint != cid) continue;

            cJSON *verdict = cJSON_GetObjectItem(sub, "verdict");
            if(!verdict) continue;
            if(strcmp(verdict->valuestring, "OK") != 0) continue;

            cJSON *problem = cJSON_GetObjectItem(sub, "problem");
            if(!problem) continue;

            cJSON *index = cJSON_GetObjectItem(problem, "index");
            if(!index) continue;

            int alreadySolved = 0;
            for(int k = 0; k < solvedProblemCount; ++k)
            {
                if(strcmp(solvedProblems[k], index->valuestring) == 0){ alreadySolved = 1; break; }
            }
            if(alreadySolved) continue;

            strcpy(solvedProblems[solvedProblemCount], index->valuestring);
            solvedProblemCount++;

            cJSON *rating = cJSON_GetObjectItem(problem, "rating");
            cJSON *createTime = cJSON_GetObjectItem(sub, "creationTimeSeconds");
            if(!createTime) continue;

            int isUpsolve = 0;
            if(contestTime && createTime->valuedouble > contestTime->valuedouble)
                isUpsolve = 1;

            cJSON *problemObj = cJSON_CreateObject();
            cJSON_AddStringToObject(problemObj, "index", index->valuestring);
            if(rating) cJSON_AddNumberToObject(problemObj, "rating", rating->valueint);
            cJSON_AddNumberToObject(problemObj, "upsolve", isUpsolve);
            cJSON_AddNumberToObject(problemObj, "submitTime", createTime->valuedouble);

            if(isUpsolve) upsolveCount++; else solvedDuringContest++;
            cJSON_AddItemToArray(problemArray, problemObj);
        }

        cJSON_AddNumberToObject(contestObj, "solvedCount", solvedDuringContest);
        cJSON_AddNumberToObject(contestObj, "upsolveCount", upsolveCount);
        cJSON_AddNumberToObject(contestObj, "totalSolved", solvedDuringContest + upsolveCount);
        cJSON_AddItemToObject(contestObj, "problems", problemArray);
        cJSON_AddItemToArray(contestArray, contestObj);
    }

    cJSON_AddItemToObject(outputRoot, "contestDetails", contestArray);
}

void process_standings(cJSON *standingsRoot,const char *handle,cJSON*outputRoot){
    if(!standingsRoot||!handle||!outputRoot) return;

    cJSON *result=cJSON_GetObjectItem(standingsRoot,"result");
    if(!result) return;

    cJSON *rows=cJSON_GetObjectItem(result,"rows");
    cJSON *problems=cJSON_GetObjectItem(result,"problems");
    if(!rows||!problems) return;

    int rowSize=cJSON_GetArraySize(rows);

    for(int i=0;i<rowSize;++i){
        cJSON *row=cJSON_GetArrayItem(rows,i);
        if(!row) continue;

        cJSON *party=cJSON_GetObjectItem(row,"party");
        if(!party) continue;

        cJSON *members=cJSON_GetObjectItem(party,"members");
        if(!members||cJSON_GetArraySize(members)==0) continue;
        cJSON *memberHandle=cJSON_GetObjectItem(cJSON_GetArrayItem(members,0),"handle");
        if(!memberHandle||strcmp(memberHandle->valuestring,handle)!=0) continue;

        cJSON *rand=cJSON_GetObjectItem(row,"rank");
        if(rand) cJSON_AddNumberToObject(outputRoot,"contestRank",rand->valueint);

        cJSON *points=cJSON_GetObjectItem(row,"points");
        if(points) cJSON_AddNumberToObject(outputRoot,"contestPoints",points->valuedouble);

        cJSON *penalty=cJSON_GetObjectItem(row,"penalty");
        if(penalty) cJSON_AddNumberToObject(outputRoot,"contestPenalty",penalty->valueint);

        cJSON *problemResults=cJSON_GetObjectItem(row,"problemResults");
        if(problemResults){
            cJSON *problemScores=cJSON_CreateArray();
            int n=cJSON_GetArraySize(problemResults);

            for(int j=0;j<n;++j){
                cJSON *probResult=cJSON_GetArrayItem(problemResults,j);
                cJSON *prob=cJSON_GetArrayItem(problems,j);
                if(!probResult) continue;

                cJSON *scoreObj=cJSON_CreateObject();

                if(prob){
                    cJSON *index=cJSON_GetObjectItem(prob,"index");
                    if(index){
                        cJSON_AddStringToObject(scoreObj,"index",index->valuestring);
                    }
                }

                cJSON *probpoints=cJSON_GetObjectItem(probResult,"points");
                if(probpoints){
                    cJSON_AddNumberToObject(scoreObj,"points",probpoints->valuedouble);
                }

                cJSON *rejected=cJSON_GetObjectItem(probResult,"rejectedAttemptCount");
                if(rejected){
                    cJSON_AddNumberToObject(scoreObj,"rejectedAttemptCount",rejected->valueint);
                }

                cJSON *submitTime=cJSON_GetObjectItem(probResult,"bestSubmissionTimeSeconds");
                if(submitTime&&submitTime->valueint>=0){
                    cJSON_AddNumberToObject(scoreObj,"bestSubmissionTimeSeconds",submitTime->valueint);
                }

                cJSON_AddItemToArray(problemScores,scoreObj);
                
            }
            cJSON_AddItemToObject(outputRoot,"problemScores",problemScores);
            
        }
      break; 
    }

}