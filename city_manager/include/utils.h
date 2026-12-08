#ifndef UTILS_H
#define UTILS_H

#include <sys/stat.h>
#include <fcntl.h>
#include "report.h"

void log_action(char* district_id, char* role, char* user, char* action);
int check_write_permission(char* role, char path[]);
int check_read_permission(char* role, char path[]);
void print_permissions(mode_t mode);
int check_file_permissions(char* path, unsigned int permissions);
int parse_condition(const char *input, char *field, char *op, char *value);
int match_condition(Report *r, const char *field, const char *op, const char *value);
void notify_monitor(char* district_id, char* role, char* user);
int valid_district_id(const char* id);

#endif