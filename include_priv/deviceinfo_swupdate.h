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

#if !defined(__DEVICEINFO_SWUPDATE_H__)
#define __DEVICEINFO_SWUPDATE_H__

#ifdef __cplusplus
extern "C" {
#endif
#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_event.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_action.h>
#include <amxb/amxb.h>
#include <amxo/amxo.h>
#include <amxo/amxo_save.h>

#define str_empty(x) ((x == NULL) || (*x == '\0'))

#define DEFAULT_SET_PATH_FLAGS AMXC_VAR_FLAG_AUTO_ADD | AMXC_VAR_FLAG_COPY

typedef struct _deviceinfo_swupdate_t {
    amxd_dm_t* dm;
    amxo_parser_t* parser;
    amxb_bus_ctx_t* bus_ctx;                        // bus context
} deviceinfo_swupdate_app_t;

int _deviceinfo_swupdate_main(int reason, amxd_dm_t* dm, amxo_parser_t* parser);

amxd_dm_t* PRIVATE get_dm(void);
amxo_parser_t* PRIVATE get_parser(void);
amxb_bus_ctx_t* PRIVATE get_busctx(void);
amxc_var_t* PRIVATE get_config(void);
amxd_object_t* PRIVATE deviceinfo_get_root(void);

#ifdef __cplusplus
}
#endif

#endif // __DEVICEINFO_SWUPDATE_H__
