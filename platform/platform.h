/**
 * @file platform.h
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

/*
 * Platform-specific backend for the I2C bus abstraction.
 */
struct plat_i2c_bus;
struct plat_i2c_slave;

struct plat_i2c_bus *plat_i2c_open_bus(int busno);
void plat_i2c_close_bus(struct plat_i2c_bus **bus);

struct plat_i2c_slave *plat_i2c_open_slave(struct plat_i2c_bus *bus, uint8_t addr);
void plat_i2c_close_slave(struct plat_i2c_slave **dev);

bool plat_i2c_writev(
    struct plat_i2c_slave *dev, bool usereg, uint8_t reg, uint8_t const *data, size_t len);
bool plat_i2c_readv(struct plat_i2c_slave *dev, bool usereg, uint8_t reg, uint8_t *data, size_t len);

/*
 * Platform-specific backend for callouts/timers.
 */
void plat_call_loop(int const *msecv, void (*funcv[])(void *), void **datav, size_t len);
