/****************************************************************************
**
** Copyright (c) 2023 SoftAtHome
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include <unistd.h>

#include "deviceinfo_swupdate.h"
#include "version_files.h"

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>
#include <libswu.h>

#define ME "dinfo-swu"

static bool subscribed = false;

static amxb_bus_ctx_t* deviceinfo_ctx = NULL;
static amxc_string_t* deviceinfo_path = NULL;
static amxc_string_t* hwrevision_path = NULL;
static amxc_string_t* swversions_path = NULL;

int version_files_manual_create(void) {
    int rv = 0;
    int status = -1;
    FILE* file;
    const cstring_t modelname = NULL;
    const cstring_t hwrevision = NULL;
    const cstring_t swversion = NULL;
    const cstring_t hwrevision_path_str = NULL;
    const cstring_t swversions_path_str = NULL;
    const amxc_var_t* deviceinfo_var = NULL;
    amxc_var_t bus_var;

    amxc_var_init(&bus_var);

    if(deviceinfo_ctx != NULL) {
        amxb_get(deviceinfo_ctx, amxc_string_get(deviceinfo_path, 0), 0, &bus_var, 1);
        deviceinfo_var = GETP_ARG(&bus_var, "0.0.");
        if(deviceinfo_var != NULL) {
            swversion = GET_CHAR(deviceinfo_var, "SoftwareVersion");
            modelname = GET_CHAR(deviceinfo_var, "ModelName");
        }
    }

    hwrevision_path_str = amxc_string_get(hwrevision_path, 0);
    if(str_empty(hwrevision_path_str)) {
        hwrevision_path_str = DEFAULT_PATH_HW_REVISION;
    }
    //Delete current hwrevision file
    if(access(hwrevision_path_str, F_OK) == 0) {
        remove(hwrevision_path_str);
    }
    file = fopen(hwrevision_path_str, "w");
    when_null_trace(file, exit, ERROR, "Failed to create file %s", hwrevision_path_str);
    if(str_empty(modelname)) {
        fprintf(file, "%s ", DEFAULT_MODELNAME);
    } else {
        fprintf(file, "%s ", modelname);
    }
    if(str_empty(hwrevision)) {
        fprintf(file, "%s", DEFAULT_HWREVISION);
    }
    fclose(file);

    //Delete current sw-versions file
    swversions_path_str = amxc_string_get(swversions_path, 0);
    if(str_empty(swversions_path_str)) {
        swversions_path_str = DEFAULT_PATH_SW_VERSIONS;
    }
    if(access(swversions_path_str, F_OK) == 0) {
        remove(swversions_path_str);
    }

    rv = swu_gen_sw_versions(swversions_path_str);
    if(rv < 0) {
        SAH_TRACEZ_ERROR(ME, "Can't generate file sw-versions using the libswu");
    }

    //If the file doesn't exist, create a default file
    if(access(swversions_path_str, F_OK) != 0) {
        file = fopen(swversions_path_str, "w");
        when_null_trace(file, exit, ERROR, "Failed to create file %s", swversions_path_str);
        if(str_empty(swversion)) {
            fprintf(file, DEFAULT_SW_VERSIONS);
        } else {
            fprintf(file, "nominal %s", swversion);
        }
        fclose(file);
    }

    status = 0;
exit:
    amxc_var_clean(&bus_var);
    return status;
}

/**
   @brief
   Callback function that changes the version files.

   @param[in] sig_name Signal/event name.
   @param[in] data Variant with the event data.
   @param[in] priv Not used.
 */
static void create_files_cb(const char* const sig_name,
                            const amxc_var_t* const data,
                            UNUSED void* const priv) {
    const cstring_t path = GET_CHAR(data, "path");
    (void) sig_name;// when tracing is disabled, variable is not used anymore

    SAH_TRACEZ_NOTICE(ME, "Received event: %s", sig_name);

    when_str_empty_trace(path, exit, ERROR, "Path does not exist.");
    version_files_manual_create();
exit:
    return;
}

static void initialize_variables(void) {
    if(deviceinfo_path == NULL) {
        amxc_string_new(&deviceinfo_path, 0);
    }
    if(hwrevision_path == NULL) {
        amxc_string_new(&hwrevision_path, 0);
    }
    if(swversions_path == NULL) {
        amxc_string_new(&swversions_path, 0);
    }
}

void version_files_clean(void) {
    amxb_unsubscribe(amxb_be_who_has(amxc_string_get(deviceinfo_path, 0)),
                     amxc_string_get(deviceinfo_path, 0),
                     create_files_cb,
                     NULL);
    amxc_string_delete(&deviceinfo_path);
    amxc_string_delete(&hwrevision_path);
    amxc_string_delete(&swversions_path);
    deviceinfo_path = NULL;
    hwrevision_path = NULL;
    swversions_path = NULL;
}

static int subscribe_to_deviceinfo_parameters(const cstring_t p_deviceinfo_path) {
    int rv = -1;
    amxc_string_t expr;

    amxc_string_init(&expr, 0);

    when_str_empty_trace(p_deviceinfo_path, exit, ERROR, "The first time the function CreateSWVersionFile is called the argument DeviceInfoPath must be non-empty string.");

    amxc_string_setf(deviceinfo_path, "%s", p_deviceinfo_path);
    amxc_string_setf(&expr, "notification in ['dm:object-changed'] && path matches '%s$' && (contains('parameters.ModelName') || contains('parameters.SoftwareVersion'))", amxc_string_get(deviceinfo_path, 0));

    deviceinfo_ctx = amxb_be_who_has(amxc_string_get(deviceinfo_path, 0));
    when_null_trace(deviceinfo_ctx, exit, ERROR, "No DeviceInfo bus context found.");

    rv = amxb_subscribe(deviceinfo_ctx,
                        amxc_string_get(deviceinfo_path, 0),
                        amxc_string_get(&expr, 0),
                        create_files_cb,
                        NULL);
    when_failed_trace(rv, exit, ERROR, "Failed to subscribe the version file creation to the DeviceInfo parameters.");

exit:
    amxc_string_clean(&expr);
    return rv;
}

int version_files_create(const cstring_t p_deviceinfo_path,
                         const cstring_t p_hwrevision_path,
                         const cstring_t p_swversions_path) {
    int status = -1;

    initialize_variables();

    if(p_hwrevision_path != NULL) {
        amxc_string_setf(hwrevision_path, "%s", p_hwrevision_path);
    }
    if(p_swversions_path != NULL) {
        amxc_string_setf(swversions_path, "%s", p_swversions_path);
    }

    if(!subscribed) {
        int rv = subscribe_to_deviceinfo_parameters(p_deviceinfo_path);
        if(rv != 0) {
            version_files_clean();
            goto exit;
        }
        subscribed = true;
    }

    status = version_files_manual_create();

exit:
    return status;
}
