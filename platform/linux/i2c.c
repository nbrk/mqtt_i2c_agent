#include <platform.h>

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/queue.h>
#include <unistd.h>

#include <linux/i2c-dev.h>
#include <sys/ioctl.h>

struct plat_i2c_bus
{
        char fpath[128];
        int busno;
        int fd;
};

struct plat_i2c_slave
{
        struct plat_i2c_bus *bus;
        uint8_t addr;
};

static void make_bus_filename(int busno, char *buf, size_t bufsiz)
{
        snprintf(buf, bufsiz, "/dev/i2c-%d", busno);
}

struct plat_i2c_bus *plat_i2c_open_bus(int busno)
{
        struct plat_i2c_bus *bus;
        int fd;
        char fpath[128];

        assert(busno >= 0);

        make_bus_filename(busno, fpath, sizeof fpath);

        printf("Using i2c bus at %s\n", fpath);
        if ((fd = open(fpath, O_RDWR)) < 0) {
                perror("Failed to open i2c bus file");
                return NULL;
        }

        bus = malloc(sizeof *bus);
        bus->fd = fd;
        bus->busno = busno;
        snprintf(bus->fpath, sizeof bus->fpath, "%s", fpath);

        return bus;
}

void plat_i2c_close_bus(struct plat_i2c_bus **bus)
{
        assert(bus && *bus);
        printf("Closing i2c bus %s\n", (*bus)->fpath);
        close((*bus)->fd);
        free(*bus);
        *bus = NULL;
}

struct plat_i2c_slave *plat_i2c_open_slave(struct plat_i2c_bus *bus, uint8_t addr)
{
        struct plat_i2c_slave *dev;
        int ret;

        assert(bus);

        printf("Using slave device at i2c bus %d addr 0x%x\n", bus->busno, addr);
        /* XXX just ioctl() with slave addr selection, assume it's enough */
        ret = ioctl(bus->fd, I2C_SLAVE, addr);
        if (ret != 0) {
                perror("Failed to select the device");
                return NULL;
        }

        dev = malloc(sizeof *dev);
        dev->bus = bus;
        dev->addr = addr;

        return dev;
}
void plat_i2c_close_slave(struct plat_i2c_slave **dev)
{
        assert(dev && *dev);
        printf("Closing slave device at i2c bus %d addr 0x%x\n", (*dev)->bus->busno, (*dev)->addr);
        free(*dev);
        *dev = NULL;
}

bool plat_i2c_writev(
    struct plat_i2c_slave *dev, bool usereg, uint8_t reg, uint8_t const *data, size_t len)
{
        ssize_t n;
        char strbuf[128];

        assert(dev);

        // select the device on the bus
        if (ioctl(dev->bus->fd, I2C_SLAVE, dev->addr) == -1) {
                snprintf(strbuf,
                         sizeof strbuf,
                         "%s: can't select device addr 0x%x on bus %d",
                         __FUNCTION__,
                         dev->addr,
                         dev->bus->busno);
                perror(strbuf);
                return false;
        }

        // write the data, appending "device register" as initial byte
        if (usereg) {
                if (write(dev->bus->fd, &reg, 1) != 1) {
                        snprintf(
                            strbuf,
                            sizeof strbuf,
                            "%s: can't write to the device addr 0x%d on bus %d (device reg 0x%x)",
                            __FUNCTION__,
                            dev->addr,
                            dev->bus->busno,
                            reg);
                        perror(strbuf);
                        return false;
                }
        }
        n = write(dev->bus->fd, data, len);
        if (n < 0 || (uint8_t) n != n) {
                snprintf(strbuf,
                         sizeof strbuf,
                         "%s: can't write to the device addr 0x%d on bus %d (wrote %zu vs %zu)",
                         __FUNCTION__,
                         dev->addr,
                         dev->bus->busno,
                         n,
                         len);
                perror(strbuf);
                return false;
        }

        return true;
}

bool plat_i2c_readv(struct plat_i2c_slave *dev, bool usereg, uint8_t reg, uint8_t *data, size_t len)
{
        ssize_t n;
        char strbuf[128];

        assert(dev);

        // select the device on the bus
        if (ioctl(dev->bus->fd, I2C_SLAVE, dev->addr) == -1) {
                snprintf(strbuf,
                         sizeof strbuf,
                         "%s: can't select device addr 0x%x on bus %d",
                         __FUNCTION__,
                         dev->addr,
                         dev->bus->busno);
                perror(strbuf);
                return false;
        }

        // if usereg, write the register to the device
        if (usereg) {
                if (write(dev->bus->fd, &reg, 1) != 1) {
                        snprintf(
                            strbuf,
                            sizeof strbuf,
                            "%s: can't write to the device addr 0x%d on bus %d (device reg 0x%x)",
                            __FUNCTION__,
                            dev->addr,
                            dev->bus->busno,
                            reg);
                        perror(strbuf);
                        return false;
                }
        }
        n = read(dev->bus->fd, data, len);
        if (n < 0 || (uint8_t) n != n) {
                snprintf(strbuf,
                         sizeof strbuf,
                         "%s: can't read from the device addr 0x%d on bus %d (read %zu vs %zu)",
                         __FUNCTION__,
                         dev->addr,
                         dev->bus->busno,
                         n,
                         len);
                perror(strbuf);
                return false;
        }

        return true;
}

/*
struct plat_i2c_slave
{
        struct i2c_bus *bus;
        uint8_t addr;

        LIST_ENTRY(plat_i2c_slave) entries;
};

struct i2c_bus
{
        int busno;
        char fpath[128];
        int fd;
        int nslaves;
        LIST_HEAD(, plat_i2c_slave) slaves;

        LIST_ENTRY(i2c_bus) entries;
};

static LIST_HEAD(, i2c_bus) s_opened_busses = LIST_HEAD_INITIALIZER(i2c_bus);

static struct i2c_bus *i2c_bus_open(int busno)
{
        int fd;
        char fpath[128];
        struct i2c_bus *bus;

        assert(busno >= 0);

        make_bus_filename(busno, fpath, sizeof fpath);

        printf("Using i2c bus at %s\n", fpath);
        if ((fd = open(fpath, O_RDWR)) < 0) {
                perror("Failed to open i2c bus file");
                return NULL;
        }

        bus = malloc(sizeof *bus);
        bus->busno = busno;
        bus->nslaves = 0;
        bus->fd = fd;
        snprintf(bus->fpath, sizeof bus->fpath, "%s", fpath);
        LIST_INIT(&bus->slaves);

        LIST_INSERT_HEAD(&s_opened_busses, bus, entries);

        return bus;
}

struct plat_i2c_slave *plat_i2c_open(int busno, uint8_t addr)
{
        struct i2c_bus *bus, *busnode;
        struct plat_i2c_slave *slave;

        bus = NULL;
        LIST_FOREACH(busnode, &s_opened_busses, entries)
        {
                if (busnode->busno == busno) {
                        bus = busnode;
                        break;
                }
        }

        if ((bus == NULL) && ((bus = i2c_bus_open(busno)) == NULL)) {
                printf("Failed to open device at i2c bus %d addr 0x%x\n", busno, addr);
                return NULL;
        }

        slave = malloc(sizeof *slave);
        slave->bus = bus;
        slave->addr = addr;
        slave->bus->nslaves += 1;
        LIST_INSERT_HEAD(&bus->slaves, slave, entries);

        printf("Using a slave device at i2c bus %d addr 0x%x\n", busno, addr);

        return slave;
}

static void i2c_bus_close(struct i2c_bus *bus)
{
        printf("Closing i2c bus %s\n", bus->fpath);
        close(bus->fd);

        free(bus);
}

void plat_i2c_close(struct plat_i2c_slave **dev)
{
        struct i2c_bus *bus;

        assert(dev && *dev);
        assert((*dev)->bus);

        bus = (*dev)->bus;

        printf("Closing slave device at i2c bus %d addr 0x%x\n", bus->busno, (*dev)->addr);
        LIST_REMOVE(*dev, entries);
        free(*dev);
        *dev = NULL;

        bus->nslaves -= 1;
        if (bus->nslaves <= 0) {
                LIST_REMOVE(bus, entries);
                i2c_bus_close(bus);
        }
}

int plat_i2c_writev(struct plat_i2c_slave *dev,
                    [[maybe_unused]] uint8_t reg,
                    uint8_t const *data,
                    size_t len)
{
        if (ioctl(dev->bus->fd, I2C_SLAVE, dev->addr) == -1) {
                perror("Can't select device on the bus");
                return -1;
        }
        return (write(dev->bus->fd, data, len));
}

// int plat_i2c_readv(struct plat_i2c_slave *dev, uint8_t reg, uint8_t *data, size_t len) {}
*/
