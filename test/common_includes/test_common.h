/****************************************************************************
**
** Copyright (c)  2023 SoftAtHome
**
** The information and source code contained herein is the exclusive
** property of SoftAtHome and may not be disclosed, examined, or
** reproduced in whole or in part without explicit written authorization
** of the copyright owner.
**
****************************************************************************/
#ifndef __TEST_COMMON_H__
#define __TEST_COMMON_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxd/amxd_object.h>

void handle_events(void);

void dump_object(amxd_object_t* object, int index);
uint32_t parse_instance_index_from_uri(cstring_t uri);
void write_to_file(const char* fname, amxc_string_t* string);
int copy_file(const char* fsrc, const char* fdst);
void read_from_file(const char* fname, amxc_string_t* string);
void* thread_timer(void* ptr);
void wait_for_sigalarm(float seconds);
bool assert_file_content_equals(const char* file_path, const char* expected_content);
void set_deviceinfo_parameters(amxd_dm_t* const dm, const char* p_swnumber, const char* p_modelname);

#ifdef __cplusplus
}
#endif

#endif // __TEST_COMMON_H__