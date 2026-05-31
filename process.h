#ifndef PROCESS_H
#define PROCESS_H

#include "cJSON.h"

const char* get_cf_rank_title(int rating);

void process_user_info(
    cJSON *infoRoot,
    cJSON *outputRoot
);

void process_rating(
    cJSON *ratingRoot,
    cJSON *outputRoot
);

void process_submissions(
    cJSON *statusRoot,
    cJSON *outputRoot
);

void process_contest_details(
    cJSON *ratingRoot,
    cJSON *statusRoot,
    cJSON *outputRoot
);

void process_standings(
    cJSON *standingsRoot,
    const char *handle,
    cJSON *outputRoot
);
#endif