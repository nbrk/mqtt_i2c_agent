/**
 * @file device.h
 */
#pragma once

#include <stdint.h>

void dev_register(char const *drvname, int busno, uint8_t addr);
void dev_unregister_all(void);

double dev_get_measurement(char const *drvname, int busno, uint8_t addr, char const *mtag);
