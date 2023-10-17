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
#ifndef __DUMMY_BACKEND_H__
#define __DUMMY_BACKEND_H__

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxo/amxo.h>
#include <amxb/amxb_register.h>
#include <amxb/amxb_be.h>
#include <amxb/amxb_connect.h>

// dummy backend functions
int test_register_dummy_be(void);
int test_unregister_dummy_be(void);
void connection_read(UNUSED int fd, UNUSED void* priv);

#endif // __DUMMY_BACKEND_H__
