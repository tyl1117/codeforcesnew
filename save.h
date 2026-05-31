#ifndef SAVE_H
#define SAVE_H

#include "cJSON.h"

void save_json_to_file(cJSON *root, const char *filename);

#endif