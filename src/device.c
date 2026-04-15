#include <device.h>

#include <callout.h>
#include <driver.h>
#include <i2c.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <string.h>
#include <sys/queue.h>

struct dev_node
{
        char drvname[32];
        int busno;
        uint8_t addr;

        struct i2c_slave *dev;     // access
        struct drv_ops const *ops; // control

        LIST_ENTRY(dev_node) entries;
};

static LIST_HEAD(, dev_node) s_nodes = LIST_HEAD_INITIALIZER(dev_node);

void dev_register([[maybe_unused]] char const *drvname,
                  [[maybe_unused]] int busno,
                  [[maybe_unused]] uint8_t addr)
{
        struct drv_ops const *ops;
        struct i2c_slave *dev;
        struct dev_node *node;
        int callout_msec;
        bool ret;

        assert(drvname);

        ops = drv_locate_ops(drvname);
        assert(ops);

        dev = i2c_open(busno, addr);
        assert(dev);

        ret = ops->init(dev, &callout_msec);
        if (!ret) {
                printf("Unable to register device: drvname %s, busno %d, addr 0x%x\n",
                       drvname,
                       busno,
                       addr);
                return;
        }

        call_schedule(callout_msec, (void (*)(void *)) ops->callout, dev);

        node = malloc(sizeof *node);
        strlcpy(node->drvname, drvname, sizeof node->drvname);
        node->busno = busno;
        node->addr = addr;
        node->dev = dev;
        node->ops = ops;
        LIST_INSERT_HEAD(&s_nodes, node, entries);
}

void dev_unregister_all(void)
{
        // TODO
        return;
}

double dev_get_measurement(const char *drvname, int busno, uint8_t addr, const char *mtag)
{
        struct dev_node *node;
        bool found;
        bool ret;
        double value;

        found = false;
        LIST_FOREACH(node, &s_nodes, entries)
        {
                if (!strncmp(drvname, node->drvname, sizeof(node->drvname))) {
                        if ((node->busno == busno) && (node->addr == addr)) {
                                found = true;
                                break;
                        }
                }
        }
        assert(found);

        ret = node->ops->get_value(node->dev, mtag, &value);
        if (!ret) {
                printf("WARNING: Unable to get measurement '%s': %s, busno %d, addr 0x%x, assuming "
                       "-1.0\n",
                       mtag,
                       drvname,
                       busno,
                       addr);
                return -1.0;
        }

        return value;
}
