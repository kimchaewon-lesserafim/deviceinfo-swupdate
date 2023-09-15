/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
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