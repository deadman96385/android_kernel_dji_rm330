/* SGM3804 panel supply driver for the DJI RM330.
 * Written from the behaviour of the stock kernel, error paths included. */
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of_gpio.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>

struct chip_state {
    int enable_gpio;
    int second_gpio;
    struct regulator *supply;
};

struct i2c_client *sgm3804_client;

static inline void write_register(struct i2c_client *client, u8 reg, u8 value)
{
    const char command[2] = { reg, value };
    int rc = i2c_master_send(client, command, sizeof(command));

    if (rc <= 0)
        printk("sgm3804 failed to send i2c command, ret=%d\n", rc);
    else
        printk("sgm3804 write reg:0x%x success, ret=0x%x\n", reg, value);
}

static int sgm3804_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
    struct device *dev = &client->dev;
    struct device_node *node = dev->of_node;
    struct chip_state *state;
    int rc;

    BUILD_BUG_ON(sizeof(*state) != 12);
    BUILD_BUG_ON(offsetof(struct i2c_client, dev) != 32);
    BUILD_BUG_ON(offsetof(struct device, of_node) + 32 != 348);
    BUILD_BUG_ON(offsetof(struct device, driver_data) + 32 != 120);
    BUILD_BUG_ON((GFP_KERNEL | __GFP_ZERO) != 0x24080c0);
    state = devm_kzalloc(dev, sizeof(*state), GFP_KERNEL);
    if (!state) {
        printk("\0013%s: failed to malloc sgm3804_platform_data\n", __func__);
        return -ENOMEM;
    }
    printk("\0016%s: +  client addr:0x%x\n", __func__, client->addr);
    state->supply = regulator_get(dev, "vcc_i2c");
    state->enable_gpio = of_get_named_gpio(node, "sgm3804,baisp-gpio", 0);
    state->second_gpio = of_get_named_gpio(node, "sgm3804,baisn-gpio", 0);
    i2c_set_clientdata(client, state);
    sgm3804_client = client;

    /* Only the second request determines whether setup runs. */
    gpio_request(state->enable_gpio, "sgm3804_baisp_gpio");
    rc = gpio_request(state->second_gpio, "sgm3804_baisn_gpio");
    printk("\0013LYU 2");
    if (rc) {
        printk("\0013%s: failed to request sgm3804 enable gpio%d\n", __func__, state->enable_gpio);
    } else {
        printk("\0013%s:sgm3804 init\n", __func__);
        regulator_enable(state->supply);
        gpio_direction_output(state->enable_gpio, 1);
        rc = gpio_direction_output(state->second_gpio, 1);
        printk("\0013sgm baisn_en_gpio=%d, baisp_en_gpio=%d,ret=%d\n", gpio_get_value(state->second_gpio),
               gpio_get_value(state->enable_gpio), rc);
    }

    /* Both paths issue all transfers. Their results are logged separately. */
    write_register(client, 0x00, 0x12);
    write_register(client, 0x01, 0x12);
    write_register(client, 0x03, 0x07);
    printk("\0016%s: -\n", __func__);
    return rc;
}

static int sgm3804_remove(struct i2c_client *client)
{
    struct chip_state *state = i2c_get_clientdata(client);

    BUILD_BUG_ON(ARCH_NR_GPIOS != 1024);
    printk("\0016%s: +\n", __func__);
    if (gpio_is_valid(state->enable_gpio))
        gpio_free(state->enable_gpio);
    if (gpio_is_valid(state->second_gpio))
        gpio_free(state->second_gpio);
    kfree(state);
    printk("\0016%s: -n", __func__);
    return 0;
}

static const struct i2c_device_id sgm3804_i2c_id[] = {
    { "sgm3804", 0 },
    { }
};

static struct of_device_id sgm3804_match_table[] = {
    { .compatible = "sgm,3804" },
    { }
};

static struct i2c_driver sgm3804_i2c_driver = {
    .driver = {
        .name = "sgm3804",
        .of_match_table = sgm3804_match_table,
    },
    .probe = sgm3804_probe,
    .remove = sgm3804_remove,
    .id_table = sgm3804_i2c_id,
};

static int __init sgm3804_init(void)
{
    printk("\0013LYU %s \n", __func__);
    return i2c_add_driver(&sgm3804_i2c_driver);
}
module_init(sgm3804_init);

static void __exit sgm3804_exit(void)
{
    i2c_del_driver(&sgm3804_i2c_driver);
}
module_exit(sgm3804_exit);
