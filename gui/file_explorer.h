#ifndef _APP_FILE_EXPLORER_H_
#define _APP_FILE_EXPLORER_H_

#include <stdint.h>

void file_explorer_init(void);
void file_explorer_exit(void);
void file_explorer_process(void);

void file_explorer_cd(char *dir);
int file_explorer_file_delet(char *file);
int file_explorer_file_copy(char *file);
int file_explorer_file_exec(char *file);

#endif