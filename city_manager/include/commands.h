#ifndef COMMANDS_H
#define COMMANDS_H

void add_district(char* district_id, char* role, char* user);
void list(char* district_id, char* role, char* user);
void view(char* district_id, char* report_id, char* role, char* user);
void remove_report(char* district_id, char* report_id, char* role, char* user);
void update_threshold(char* district_id, char* value, char* role, char* user); 
void filter(char* district_id, char* role, char* conditions[], unsigned int nr_conditions, char* user);
void remove_district(char* district_id, char* role);
void add(char* district_id, char* role, char* user, char* report_id, char* latitude, char* longitude, char* category, char* severity, char* description);

#endif