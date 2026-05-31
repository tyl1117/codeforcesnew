#ifndef FETCH_H
#define FETCH_H

char* fetch_user_info(const char *handle);
char* fetch_user_rating(const char *handle);
char* fetch_user_status(const char *handle);
char* fetch_user_standings(int contestId);

#endif