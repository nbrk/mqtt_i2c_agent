#include <driver.h>
#include <i2c.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CALLOUT_MS_VALUE 500
#define MTREG_VALUE 254

#define BH1750_CMD_POWER_OFF 0x00
#define BH1750_CMD_POWER_ON 0x01
#define BH1750_CMD_RESET 0x07
#define BH1750_CMD_SET_MTREG_HI(x) (0x40 | (x >> 5))
#define BH1750_CMD_SET_MTREG_LOW(x) (0x60 | (x & 0x1f))
#define BH1750_CMD_CONTINOUS_HIRES_2 0x11

struct bh1750_softc
{
        bool value_ready;
        uint16_t last_value;
};

static bool bh1750_read_2(struct i2c_slave *dev, uint8_t *data)
{
        return i2c_readv(dev, false, 0, data, 2);
}

static bool bh1750_write_1(struct i2c_slave *dev, uint8_t data)
{
        return i2c_writev(dev, false, 0, &data, 1);
}

static bool bh1750_write_mtreg(struct i2c_slave *dev, uint16_t val)
{
        bool ret;

        ret = bh1750_write_1(dev, BH1750_CMD_SET_MTREG_HI(val));
        if (!ret) {
                return false;
        }
        ret = bh1750_write_1(dev, BH1750_CMD_SET_MTREG_LOW(val));
        if (!ret) {
                return false;
        }

        return true;
}

static bool bh1750_init(struct i2c_slave *dev, int *r_coutms)
{
        bool ret;

        assert(r_coutms);
        *r_coutms = CALLOUT_MS_VALUE;

        ret = bh1750_write_1(dev, BH1750_CMD_POWER_ON) && bh1750_write_1(dev, BH1750_CMD_RESET)
              && bh1750_write_mtreg(dev, MTREG_VALUE)
              && bh1750_write_1(dev, BH1750_CMD_CONTINOUS_HIRES_2);
        if (ret) {
                struct bh1750_softc *sc = malloc(sizeof *sc);
                sc->last_value = 0;
                sc->value_ready = false;
                i2c_set_cookie(dev, sc);
                return true;
        } else {
                return false;
        }
}

static void bh1750_fini(struct i2c_slave *dev)
{
        bh1750_write_1(dev, BH1750_CMD_POWER_OFF);
        free(i2c_get_cookie(dev));
}

static void bh1750_callout(struct i2c_slave *dev)
{
        bool ret;
        struct bh1750_softc *sc = i2c_get_cookie(dev);
        uint8_t data[2];

        ret = bh1750_read_2(dev, data);
        if (!ret) {
                // XXX fail somehow (invalidate the value)
                sc->last_value = 0;
                sc->value_ready = false;
        } else {
                sc->last_value = (data[0] << 8) | data[1];
                sc->value_ready = true;
        }
}

static double bh1750_compute_lux(uint16_t value)
{
        return (double) value / 1.2 * (69.0 / (double) MTREG_VALUE);
}

static bool bh1750_get_value(struct i2c_slave *dev, char const *mtag, double *r_val)
{
        struct bh1750_softc *sc = i2c_get_cookie(dev);
        bool ret;

        assert(dev);
        assert(mtag);

        ret = false;

        if (sc->value_ready) {
                if (!strcmp(mtag, "light")) {
                        *r_val = bh1750_compute_lux(sc->last_value);
                        sc->value_ready = false; // XXX invalidate
                        ret = true;
                } else {
                        printf("%s: unknown measurement tag: %s\n", __FUNCTION__, mtag);
                }
        }

        return ret;
}

struct drv_ops const bh1750_ops = {.init = bh1750_init,
                                   .fini = bh1750_fini,
                                   .callout = bh1750_callout,
                                   .get_value = bh1750_get_value};

