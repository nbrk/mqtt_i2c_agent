#include <device.h>
#include <driver.h>

#include <callout.h> // XXX
#include <mqtt.h>    // XXX

#include <stdio.h>

void query_task([[maybe_unused]] void *arg)
{
        double value;

        printf("%s ENTER\n", __FUNCTION__);

        value = dev_get_measurement("bh1750", 16, 0x23, "light");
        printf("bh1750 16 0x23 light: %.1f\n", value);
        mqtt_publish_measurement("myzone", "mynode", "bh1750", 16, 0x23, "light", value);

        printf("%s EXIT\n", __FUNCTION__);
}

int main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[])
{
        // struct i2c_slave *dev;

        // dev = i2c_open(16, 0x23);
        // bh175_foo(dev);
        // i2c_close(&dev);

        // init MQTT, connect to broker
        mqtt_connect("127.0.0.1", 1883);

        // Load all drivers in the known directory, etc.
        // XXX ...
        drv_load_so("/tmp/foobar/bh1750.so");
        drv_load_so("/tmp/foobar/blabla.so");

        // Read config, register all devices (sensors), this also adds callouts
        dev_register("bh1750", 16, 0x23);
        // etc...
        // dev_register("foobar6", 16, 0x7f);
        // dev_register("bh1750", 16, 0x23);

        // Schedule main (query) tasks
        call_schedule(1000, query_task, NULL);

        call_loop();

        // Unregister all devices
        dev_unregister_all();

        // Unload all drivers
        drv_unload_all_so();

        return 0;
}
