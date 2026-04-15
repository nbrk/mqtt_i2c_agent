/**
 * @file mqtt.h
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

bool mqtt_connect(char const *host, int port);
void mqtt_publish_measurement(char const *zone,
                              char const *node,
                              char const *drvname,
                              int busno,
                              uint8_t addr,
                              char const *mtag,
                              double value);
