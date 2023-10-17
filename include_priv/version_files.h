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

#if !defined(__VERSION_FILES_H__)
#define __VERSION_FILES_H__

#ifdef __cplusplus
extern "C"
{
#endif

#define DEFAULT_MODELNAME "myboard"
#define DEFAULT_HWREVISION "1.0"
#define DEFAULT_SW_VERSIONS "nominal master"

#define DEFAULT_PATH_SW_VERSIONS "/tmp/sw-versions"
#define DEFAULT_PATH_HW_REVISION "/tmp/hwrevision"

#define TMP_PATH_SW_VERSIONS "tmp-sw-versions"
#define TMP_PATH_HW_REVISION "tmp-hwrevision"

int version_files_create(const cstring_t p_deviceinfo_path,
                         const cstring_t p_hwrevision_path,
                         const cstring_t p_swversions_path);
void version_files_clean(void);
int version_files_manual_create(void);

#ifdef __cplusplus
}
#endif

#endif // __VERSION_FILES_H__