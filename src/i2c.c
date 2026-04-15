#include <platform.h>

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <sys/queue.h>

struct i2c_slave
{
        int busno;
        uint8_t addr;
        void *cookie;
        struct plat_i2c_bus *pltbus;
        struct plat_i2c_slave *pltdev;

        LIST_ENTRY(i2c_slave) entries;
};

LIST_HEAD(, i2c_slave) s_slaves = LIST_HEAD_INITIALIZER(i2c_slave);

struct i2c_slave *i2c_open(int busno, uint8_t addr)
{
        struct i2c_slave *dev;
        struct plat_i2c_bus *pltbus;
        struct plat_i2c_slave *pltdev;
        bool newbus;

        newbus = true;
        LIST_FOREACH(dev, &s_slaves, entries)
        {
                if (dev->busno == busno) {
                        if (dev->addr == addr) {
                                /* XXX device at bus-addr is already opened */
                                return dev;

                        } else {
                                /* just inherit the bus and continue */
                                newbus = false;
                                pltbus = dev->pltbus;
                                break;
                        }
                }
        }

        if (newbus) {
                pltbus = plat_i2c_open_bus(busno);
                if (!pltbus) {
                        return NULL;
                }
        }

        pltdev = plat_i2c_open_slave(pltbus, addr);
        if (!pltdev) {
                if (newbus) {
                        // close the bus if there were no other users
                        plat_i2c_close_bus(&pltbus);
                        return NULL;
                }
        }

        dev = malloc(sizeof *dev);
        dev->busno = busno;
        dev->addr = addr;
        dev->cookie = NULL;
        dev->pltbus = pltbus;
        dev->pltdev = pltdev;

        LIST_INSERT_HEAD(&s_slaves, dev, entries);
        return dev;
}

void i2c_close(struct i2c_slave **devp)
{
        int nslaves;
        struct i2c_slave *dev;

        assert(devp && *devp);

        dev = *devp;

        plat_i2c_close_slave(&dev->pltdev);
        LIST_REMOVE(dev, entries);

        // close the bus completely if there are no users left
        nslaves = 0;
        LIST_FOREACH(dev, &s_slaves, entries)
        {
                if (dev->busno == (*devp)->busno) {
                        nslaves += 1;
                }
        }
        if (nslaves == 0) {
                plat_i2c_close_bus(&(*devp)->pltbus);
        }

        free(dev);
        *devp = NULL;
}

bool i2c_writev(struct i2c_slave *dev, bool usereg, uint8_t reg, const uint8_t *data, size_t len)
{
        assert(dev);
        return plat_i2c_writev(dev->pltdev, usereg, reg, data, len);
}

bool i2c_readv(struct i2c_slave *dev, bool usereg, uint8_t reg, uint8_t *data, size_t len)
{
        assert(dev);
        return plat_i2c_readv(dev->pltdev, usereg, reg, data, len);
}

void i2c_set_cookie(struct i2c_slave *dev, void *cookie)
{
        assert(dev);
        dev->cookie = cookie;
}

void *i2c_get_cookie(struct i2c_slave *dev)
{
        assert(dev);
        return dev->cookie;
}
