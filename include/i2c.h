/**
 * @file i2c.h
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Platform-independent I2C slave abstraction.
 */

struct i2c_slave;

struct i2c_slave *i2c_open(int busno, uint8_t addr);
void i2c_close(struct i2c_slave **devp);
bool i2c_writev(struct i2c_slave *dev, bool usereg, uint8_t reg, uint8_t const *data, size_t len);
bool i2c_readv(struct i2c_slave *dev, bool usereg, uint8_t reg, uint8_t *data, size_t len);

void i2c_set_cookie(struct i2c_slave *dev, void *cookie);
void *i2c_get_cookie(struct i2c_slave *dev);
