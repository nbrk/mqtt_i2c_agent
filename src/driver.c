#include <driver.h>

#include <stdio.h>
#include <string.h>

extern struct drv_ops const bh1750_ops; // XXX

bool drv_load_so([[maybe_unused]] char const *path)
{
        // TODO
        return true;
}

void drv_unload_all_so(void)
{
        // TODO
}

struct drv_ops const *drv_locate_ops(const char *drvname)
{
        // TODO
        if (!strcmp(drvname, "bh1750")) {
                return &bh1750_ops;
        } else {
                printf("%s: unknown driver name: %s\n", __FUNCTION__, drvname);
                return NULL;
        }
}
