/* SGM3804 panel supply driver for the DJI RM330. */
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of_gpio.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>

struct chip_state {
    int baisp_gpio;
    int baisn_gpio;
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

    state = devm_kzalloc(dev, sizeof(*state), GFP_KERNEL);
    if (!state) {
        printk(KERN_ERR "%s: failed to malloc sgm3804_platform_data\n", __func__);
        return -ENOMEM;
    }
    printk(KERN_INFO "%s: +  client addr:0x%x\n", __func__, client->addr);
    state->supply = regulator_get(dev, "vcc_i2c");
    state->baisp_gpio = of_get_named_gpio(node, "sgm3804,baisp-gpio", 0);
    state->baisn_gpio = of_get_named_gpio(node, "sgm3804,baisn-gpio", 0);
    i2c_set_clientdata(client, state);
    sgm3804_client = client;

    /* Only the second request determines whether setup runs. */
    gpio_request(state->baisp_gpio, "sgm3804_baisp_gpio");
    rc = gpio_request(state->baisn_gpio, "sgm3804_baisn_gpio");
    printk(KERN_ERR "LYU 2");
    if (rc) {
        printk(KERN_ERR "%s: failed to request sgm3804 enable gpio%d\n", __func__, state->baisp_gpio);
    } else {
        printk(KERN_ERR "%s:sgm3804 init\n", __func__);
        regulator_enable(state->supply);
        gpio_direction_output(state->baisp_gpio, 1);
        rc = gpio_direction_output(state->baisn_gpio, 1);
        printk(KERN_ERR "sgm baisn_en_gpio=%d, baisp_en_gpio=%d,ret=%d\n", gpio_get_value(state->baisn_gpio),
               gpio_get_value(state->baisp_gpio), rc);
    }

    /* Both paths issue all transfers. Their results are logged separately. */
    write_register(client, 0x00, 0x12);
    write_register(client, 0x01, 0x12);
    write_register(client, 0x03, 0x07);
    printk(KERN_INFO "%s: -\n", __func__);
    return rc;
}

static int sgm3804_remove(struct i2c_client *client)
{
    struct chip_state *state = i2c_get_clientdata(client);

    printk(KERN_INFO "%s: +\n", __func__);
    if (gpio_is_valid(state->baisp_gpio))
        gpio_free(state->baisp_gpio);
    if (gpio_is_valid(state->baisn_gpio))
        gpio_free(state->baisn_gpio);
    kfree(state);
    printk(KERN_INFO "%s: -n", __func__);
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
    printk(KERN_ERR "LYU %s \n", __func__);
    return i2c_add_driver(&sgm3804_i2c_driver);
}
module_init(sgm3804_init);

static void __exit sgm3804_exit(void)
{
    i2c_del_driver(&sgm3804_i2c_driver);
}
module_exit(sgm3804_exit);
