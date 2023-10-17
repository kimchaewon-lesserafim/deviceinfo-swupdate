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

#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>

#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_transaction.h>
#include <amxb/amxb.h>
#include <amxb/amxb_register.h>
#include <amxb/amxb_connect.h>
#include <amxo/amxo.h>
#include <libswu.h>

#include "test_file_creation.h"
#include "dummy_backend.h"
#include "test_common.h"
#include "version_files.h"

static const char* mock_config_defs = "../mock_odl/config.odl";
static const char* mock_odl_defs = "../mock_odl/mock.odl";

static amxd_dm_t dm;
static amxo_parser_t parser;
static amxb_bus_ctx_t* bus_ctx = NULL;
static amxc_string_t string;

static void delete_file(const char* file_path) {
    if(access(file_path, F_OK) == 0) {
        remove(file_path);
    }
}

static int create_sw_version(const char* deviceinfo_path, const char* hwrevision_path, const char* swversion_path) {
    int rv = 0;

    handle_events();
    rv = version_files_create(deviceinfo_path, hwrevision_path, swversion_path);
    handle_events();

    return rv;
}

int test_setup(UNUSED void** state) {
    amxd_object_t* root_obj = NULL;

    amxc_string_init(&string, 0);

    assert_int_equal(amxd_dm_init(&dm), amxd_status_ok);
    assert_int_equal(amxo_parser_init(&parser), 0);
    assert_int_equal(test_register_dummy_be(), 0);

    root_obj = amxd_dm_get_root(&dm);
    assert_non_null(root_obj);

    assert_int_equal(amxb_connect(&bus_ctx, "dummy:/tmp/dummy.sock"), 0);
    amxo_connection_add(&parser,
                        amxb_get_fd(bus_ctx),
                        connection_read,
                        "dummy:/tmp/dummy.sock",
                        AMXO_BUS,
                        bus_ctx);
    amxb_register(bus_ctx, &dm);

    assert_int_equal(amxo_parser_parse_file(&parser, mock_config_defs, root_obj), 0);
    assert_int_equal(amxo_parser_parse_file(&parser, mock_odl_defs, root_obj), 0);

    // empty signal handler for 'amxp_slot_connect'
    amxp_sigmngr_add_signal(NULL, "connection-deleted");
    handle_events();

    return 0;
}

int test_teardown(UNUSED void** state) {
    version_files_clean();
    amxp_sigmngr_emit_signal(&(dm.sigmngr), "app:stop", NULL);
    handle_events();

    amxb_free(&bus_ctx);
    amxo_parser_clean(&parser);
    amxd_dm_clean(&dm);

    test_unregister_dummy_be();
    amxo_resolver_import_close_all();
    amxc_string_clean(&string);
    return 0;
}

void test_functions(UNUSED void** state) {
    delete_file("/tmp/sw-versions");
    delete_file("/tmp/hwrevision");
    assert_int_not_equal(create_sw_version(NULL, NULL, NULL), 0);
    assert_int_not_equal(access("/tmp/sw-versions", F_OK), 0);
    assert_int_not_equal(access("/tmp/hwrevision", F_OK), 0);

    assert_int_equal(create_sw_version("DeviceInfo.", NULL, NULL), 0);
    assert_true(assert_file_content_equals("/tmp/hwrevision", "FAST5670E 1.0"));
    assert_true(assert_file_content_equals("/tmp/sw-versions", "nominal 1.0.0"));

    set_deviceinfo_parameters(&dm, NULL, "MODELTEST");

    assert_true(assert_file_content_equals("/tmp/hwrevision", "MODELTEST 1.0"));
    assert_true(assert_file_content_equals("/tmp/sw-versions", "nominal 1.0.0"));

    set_deviceinfo_parameters(&dm, "99.69.99", NULL);

    assert_true(assert_file_content_equals("/tmp/hwrevision", "MODELTEST 1.0"));
    assert_true(assert_file_content_equals("/tmp/sw-versions", "nominal 99.69.99"));

    delete_file("sw-versions");
    delete_file("hwrevision");

    assert_int_equal(create_sw_version("DeviceInfo.", "hwrevision", "sw-versions"), 0);

    assert_true(assert_file_content_equals("hwrevision", "MODELTEST 1.0"));
    assert_true(assert_file_content_equals("sw-versions", "nominal 99.69.99"));

    set_deviceinfo_parameters(&dm, "", "");

    assert_true(assert_file_content_equals("hwrevision", "myboard 1.0"));
    assert_true(assert_file_content_equals("sw-versions", "nominal master"));
}