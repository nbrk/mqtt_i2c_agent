/**
 * @file driver.h
 */
#pragma once

/*
 * Device drivers on top of platform-independent i2c_slave.
 * TODO: dynamic loading of drivers (dl).
 */

#include <i2c.h>

#include <stdbool.h>

struct drv_ops
{
        bool (*init)(struct i2c_slave *dev, int *r_coutms);
        void (*fini)(struct i2c_slave *dev);
        void (*callout)(struct i2c_slave *dev);
        bool (*get_value)(struct i2c_slave *dev, char const *mtag, double *r_val);
};

bool drv_load_so(char const *path);
void drv_unload_all_so(void);
struct drv_ops const *drv_locate_ops(char const *drvname);
