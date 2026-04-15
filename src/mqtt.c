#include <mqtt.h>

#include <mosquitto.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static struct mosquitto *s_mosq;

struct pub_packet
{
        char zone[32];
        char node[32];
        char drvname[16];
        int32_t busno;
        uint8_t addr;
        char mtag[32];
        double value;
};

struct ctx
{
        int num_pubs;
        bool connected;
};

static struct ctx s_ctx;

static void mosq_publish_callback([[maybe_unused]] struct mosquitto *mosq,
                                  void *data,
                                  [[maybe_unused]] int mid)
{
        struct ctx *ctx = data;
        ctx->num_pubs += 1;
        printf("Number of published messages so far: %d\n", ctx->num_pubs);
}

bool mqtt_connect(char const *host, int port)
{
        int ret;

        ret = mosquitto_lib_init();
        if (ret != MOSQ_ERR_SUCCESS) {
                printf("Failed to init libmosquitto: %s\n", mosquitto_strerror(ret));
                return false;
        }

        s_mosq = mosquitto_new(NULL, true, &s_ctx);
        if (s_mosq == NULL) {
                printf("Failed to create mosquitto context\n");
                return false;
        }

        ret = mosquitto_connect(s_mosq, host, port, 120);
        if (ret != MOSQ_ERR_SUCCESS) {
                printf("Failed to connect to MQTT broker at %s:%d\n", host, port);
                return false;
        }

        mosquitto_publish_callback_set(s_mosq, mosq_publish_callback);

        ret = mosquitto_loop_start(s_mosq);
        if (ret != MOSQ_ERR_SUCCESS) {
                printf("Failed to start mosquitto event loop thread");
                return false;
        }

        s_ctx.connected = true;
        s_ctx.num_pubs = 0;

        return true;
}

static void pack_measurement(struct pub_packet *pkt,
                             char const *zone,
                             char const *node,
                             char const *drvname,
                             int busno,
                             int addr,
                             char const *mtag,
                             double value)
{
        strlcpy(pkt->zone, zone, sizeof pkt->zone);
        strlcpy(pkt->node, node, sizeof pkt->node);
        strlcpy(pkt->drvname, drvname, sizeof pkt->drvname);
        strlcpy(pkt->mtag, mtag, sizeof pkt->mtag);
        pkt->busno = busno;
        pkt->addr = addr;
        pkt->value = value;
}

static void pub_packet_to_string(struct pub_packet const *pkt, char *str, size_t maxlen)
{
        snprintf(str,
                 maxlen,
                 "zone:%s node:%s drvname:%s busno:%d addr:0x%d mtag:%s VALUE:%.2f",
                 pkt->zone,
                 pkt->node,
                 pkt->drvname,
                 pkt->busno,
                 pkt->addr,
                 pkt->mtag,
                 pkt->value);
}

void mqtt_publish_measurement(char const *zone,
                              char const *node,
                              char const *drvname,
                              int busno,
                              uint8_t addr,
                              char const *mtag,
                              double value)
{
        int ret;
        struct pub_packet pkt;
        char str[128];

        pack_measurement(&pkt, zone, node, drvname, busno, addr, mtag, value);

        // pub_packet_to_string(&pkt, str, sizeof str);
        snprintf(str, sizeof str, "%.1f", pkt.value);

        // ret = mosquitto_publish(s_mosq, NULL, "measurements", sizeof pkt, &pkt, 0, false);
        ret = mosquitto_publish(s_mosq, NULL, "measurements", strlen(str), str, 0, false);
        // ret = mosquitto_publish(s_mosq, NULL, "measurements", sizeof pkt.value, &pkt.value, 0, false);
        if (ret != MOSQ_ERR_SUCCESS) {
                printf("Failed to MQTT publish: %s\n", mosquitto_strerror(ret));
                return;
        }
}
