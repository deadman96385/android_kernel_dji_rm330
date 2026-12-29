/* SGM37604 backlight driver for the DJI RM330.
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
    int irq_gpio;
    struct regulator *supply;
    struct regulator *irq_supply;
};

struct i2c_client *sgm37604_client;
struct regulator *vdd_irq;

static irqreturn_t irq_callback(int irq, void *arg)
{
    int i;

    BUILD_BUG_ON(UDELAY_MULT != 214748);
    printk("LSJ irq_callback start, vdd_irq = %d\n", (int)vdd_irq);
    regulator_enable(vdd_irq);
    for (i = 0; i < 20; i++)
        udelay(1000);
    regulator_disable(vdd_irq);
    return IRQ_HANDLED;
}


static inline void write_register(struct i2c_client *client, u8 reg, u8 value)
{
    const char command[2] = { reg, value };
    int rc = i2c_master_send(client, command, sizeof(command));

    if (rc <= 0)
        printk("sgm37604 failed to send i2c command, ret=%d\n", rc);
    else
        printk("sgm37604 write reg:0x%x success, ret=0x%x\n", reg, value);
}

static int sgm37604_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
    struct device *dev = &client->dev;
    struct device_node *node = dev->of_node;
    struct chip_state *state;
    int rc;

    BUILD_BUG_ON(sizeof(*state) != 16);
    BUILD_BUG_ON(offsetof(struct i2c_client, dev) != 32);
    BUILD_BUG_ON(offsetof(struct device, of_node) + 32 != 348);
    BUILD_BUG_ON(offsetof(struct device, driver_data) + 32 != 120);
    BUILD_BUG_ON((GFP_KERNEL | __GFP_ZERO) != 0x24080c0);
    printk("\0013LYU probe");
    state = devm_kzalloc(dev, sizeof(*state), GFP_KERNEL);
    if (!state) {
        printk("\0013%s: failed to malloc sgm37604_platform_data\n", __func__);
        return -ENOMEM;
    }
    printk("\0016%s: +  client addr:0x%x\n", __func__, client->addr);
    state->supply = regulator_get(dev, "vcc_i2c");
    state->irq_supply = regulator_get(dev, "vdd");
    printk("\0013LSJ vdd = %d", (int)state->irq_supply);
    vdd_irq = state->irq_supply;
    state->enable_gpio = of_get_named_gpio(node, "sgm37604,en-gpio", 0);
    state->irq_gpio = of_get_named_gpio(node, "sgm37604,irq-gpio", 0);
    printk("\0013LSJ irq_gpio = %d", state->irq_gpio);
    i2c_set_clientdata(client, state);
    sgm37604_client = client;

    /* Only the second request determines whether setup runs. */
    gpio_request(state->enable_gpio, "sgm37604_en_gpio");
    rc = gpio_request(state->irq_gpio, "sgm37604_irq_gpio");
    if (rc) {
        printk("\0013%s: failed to request sgm37604 enable gpio%d\n", __func__, state->enable_gpio);
    } else {
        printk("\0013%s:sgm37604 init\n", __func__);
        regulator_enable(state->supply);
        gpio_direction_output(state->enable_gpio, 1);
        gpio_export(state->irq_gpio, true);
        gpio_direction_input(state->irq_gpio);
        rc = request_threaded_irq(gpio_to_irq(state->irq_gpio), NULL, irq_callback,
                                  IRQF_TRIGGER_RISING | IRQF_ONESHOT, "irq_gpio", state);
        if (rc < 0)
            printk("\0013LSJ irq_gpio request irq failed\n");
        else
            printk("\0013LSJ irq_gpio request irq success\n");
        printk("\0013sgm backlight_en_gpio=%d, ret-%d\n", gpio_get_value(state->enable_gpio), rc);
    }

    /* Both paths issue all transfers. Their results are logged separately. */
    write_register(client, 0x01, 0x00);
    write_register(client, 0x10, 0x0f);
    write_register(client, 0x11, 0x25);
    printk("\0016%s: -\n", __func__);
    return rc;
}

static int sgm37604_remove(struct i2c_client *client)
{
    struct chip_state *state = i2c_get_clientdata(client);

    BUILD_BUG_ON(ARCH_NR_GPIOS != 1024);
    printk("\0016%s: +\n", __func__);
    if (gpio_is_valid(state->enable_gpio))
        gpio_free(state->enable_gpio);
    kfree(state);
    printk("\0016%s: -n", __func__);
    return 0;
}

static const struct i2c_device_id sgm37604_i2c_id[] = {
    { "sgm37604", 0 },
    { }
};

static struct of_device_id sgm37604_match_table[] = {
    { .compatible = "sgm,37604" },
    { }
};

static struct i2c_driver sgm37604_i2c_driver = {
    .driver = {
        .name = "sgm37604",
        .of_match_table = sgm37604_match_table,
    },
    .probe = sgm37604_probe,
    .remove = sgm37604_remove,
    .id_table = sgm37604_i2c_id,
};

static int __init sgm37604_init(void)
{
    printk("\0013LYU %s \n", __func__);
    return i2c_add_driver(&sgm37604_i2c_driver);
}
module_init(sgm37604_init);

static void __exit sgm37604_exit(void)
{
    i2c_del_driver(&sgm37604_i2c_driver);
}
module_exit(sgm37604_exit);
