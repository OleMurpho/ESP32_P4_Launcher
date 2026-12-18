/* Build on a host (from repo root):
 * cc -std=gnu11 -ffunction-sections -fdata-sections -Icomponents/papp_abi/include \
 *   -Ipapp-sdk/include tests/host/espn_mode_abi_test.c papp-sdk/runtime/papp_api.c \
 *   -Wl,--gc-sections -o /tmp/espn_mode_abi_test && /tmp/espn_mode_abi_test
 */
#include <assert.h>
#include <stdio.h>
#include "papp/papp.h"
extern papp_import_t __papp_imports[];
static bool only;
static int get_only(void) { return only; }
static int set_only(bool b) { only = b; return PAPP_E_OK; }
int main(void)
{
    papp_import_t *im = &__papp_imports[16];
    assert(im->id == PAPP_IF_ESPN && im->min_version == 1 && im->flags == PAPP_IMPORT_OPTIONAL);
    assert(papp_espn_get_only() == PAPP_E_UNSUPPORTED);
    assert(papp_espn_set_only(true) == PAPP_E_UNSUPPORTED);
    papp_if_espn_t en = { .hdr = {PAPP_IF_ESPN, 1, offsetof(papp_if_espn_t, get_only)},
                         .get_only = get_only, .set_only = set_only };
    im->iface = &en;
    assert(papp_espn() == &en);
    assert(papp_espn_get_only() == PAPP_E_UNSUPPORTED);
    assert(papp_espn_set_only(true) == PAPP_E_UNSUPPORTED);
    en.hdr.version = 2;
    assert(papp_espn_get_only() == PAPP_E_UNSUPPORTED);
    en.hdr.size = offsetof(papp_if_espn_t, set_only);
    assert(papp_espn_get_only() == 0);
    assert(papp_espn_set_only(true) == PAPP_E_UNSUPPORTED);
    en.hdr.size = sizeof en;
    assert(papp_espn_set_only(true) == PAPP_E_OK);
    assert(papp_espn_get_only() == 1);
    assert(papp_espn_set_only(false) == PAPP_E_OK);
    assert(papp_espn_get_only() == 0);
    puts("ESPN v1/v2 SDK compatibility: PASS");
}
