#include "save.h"
#include <stdio.h>
#include <stdlib.h>
void save_json_to_file(cJSON *root, const char *filename) {
    char *text = cJSON_Print(root);
    FILE *fp = fopen(filename, "w");
    if(fp) {
        fputs(text, fp);
        fclose(fp);
    }
    free(text);
}