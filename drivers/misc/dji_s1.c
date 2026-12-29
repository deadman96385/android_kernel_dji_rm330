/* DJI S1 radio power and reset control, written from the stock kernel. */
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/timekeeping.h>

struct dji_s1_driver_data {
    struct gpio_desc *hub_5vpwr_en;
    struct gpio_desc *s1pwr_en;
    struct gpio_desc *hub_rst;
    struct gpio_desc *s1pmu_rf_rst;
    struct regulator *vdd1;
    struct regulator *vdd11;
    struct regulator *vdd12;
    struct regulator *vdd13;
    struct regulator *vdd14;
    struct regulator *vdd15;
};

static void dji_s1_power_up(struct dji_s1_driver_data *state)
{
    int rc;

    printk("dji_s1_power_up start\n");
    rc = gpiod_direction_output_raw(state->hub_5vpwr_en, 1);
    if (rc) {
        printk("\0013%s: hub_5vpwr_en enable failed rc=%d\n", __func__, rc);
        return;
    }
    mdelay(50);
    rc = gpiod_direction_output_raw(state->s1pwr_en, 1);
    if (rc) {
        printk("\0013%s: s1pwr_en enable failed rc=%d\n", __func__, rc);
        return;
    }
    mdelay(2);
    if (state->vdd1) {
        rc = regulator_enable(state->vdd1);
        if (rc) {
            printk("\0013%s: Regulator vdd1 enable failed rc=%d\n", __func__, rc);
            return;
        }
    }
    mdelay(2);
    if (state->vdd11) {
        rc = regulator_enable(state->vdd11);
        if (rc) {
            printk("\0013%s: Regulator vdd11 enable failed rc=%d\n", __func__, rc);
            return;
        }
    }
    mdelay(2);
    if (state->vdd12) {
        rc = regulator_enable(state->vdd12);
        if (rc) {
            printk("\0013%s: Regulator vdd12 enable failed rc=%d\n", __func__, rc);
            return;
        }
    }
    mdelay(70);
    if (state->vdd13) {
        rc = regulator_enable(state->vdd13);
        if (rc) {
            printk("\0013%s: Regulator vdd13 enable failed rc=%d\n", __func__, rc);
            return;
        }
    }
    mdelay(20);
    if (state->vdd14) {
        rc = regulator_enable(state->vdd14);
        if (rc) {
            printk("\0013%s: Regulator vdd14 enable failed rc=%d\n", __func__, rc);
            return;
        }
    }
    mdelay(50);
    if (state->vdd15) {
        rc = regulator_enable(state->vdd15);
        if (rc) {
            printk("\0013%s: Regulator vdd15 enable failed rc=%d\n", __func__, rc);
            return;
        }
    }
    mdelay(2);
    rc = gpiod_direction_output_raw(state->hub_rst, 0);
    if (rc) {
        printk("\0013%s: hub_rst enable failed rc=%d\n", __func__, rc);
        return;
    }
    mdelay(6);
    rc = gpiod_direction_output_raw(state->s1pmu_rf_rst, 1);
    if (rc) {
        printk("\0013%s: s1pmu_rf_rst enable failed rc=%d\n", __func__, rc);
        return;
    }
    mdelay(16);
    printk("dji_s1_power_up end\n");
}

static void dji_s1_power_down(struct dji_s1_driver_data *state)
{
    int rc;

    printk("dji_s1_power_down start\n");
    mdelay(16);
    rc = gpiod_direction_output_raw(state->s1pmu_rf_rst, 0);
    if (rc) {
        printk("\0013%s: s1pmu_rf_rst enable failed rc=%d\n", __func__, rc);
        return;
    }
    mdelay(6);
    rc = gpiod_direction_output_raw(state->hub_rst, 1);
    if (rc) {
        printk("\0013%s: hub_rst enable failed rc=%d\n", __func__, rc);
        return;
    }
    mdelay(2);
    if (state->vdd11) {
        rc = regulator_disable(state->vdd11);
        if (rc) {
            printk("\0013%s: Regulator vdd11 enable failed rc=%d\n", __func__, rc);
            return;
        }
    }
    mdelay(2);
    rc = gpiod_direction_output_raw(state->s1pwr_en, 0);
    if (rc) {
        printk("\0013%s: s1pwr_en enable failed rc=%d\n", __func__, rc);
        return;
    }
    mdelay(50);
    rc = gpiod_direction_output_raw(state->hub_5vpwr_en, 0);
    if (rc) {
        printk("\0013%s: hub_5vpwr_en enable failed rc=%d\n", __func__, rc);
        return;
    }
    printk("dji_s1_power_down end\n");
}

static ssize_t s1_power_show(struct device *dev, struct device_attribute *attr,
        char *buf)
{
    struct dji_s1_driver_data *state = dev_get_drvdata(dev);

    return sprintf(buf, "%s\n", gpiod_get_value(state->s1pwr_en) ?
            "on" : "off");
}

static ssize_t s1_power_store(struct device *dev, struct device_attribute *attr,
        const char *buf, size_t count)
{
    struct dji_s1_driver_data *state = dev_get_drvdata(dev);

    if (buf[0] == '1')
        dji_s1_power_up(state);
    else if (buf[0] == '0')
        dji_s1_power_down(state);
    else
        printk("\0013[LYK] error arg");
    return count;
}

static DEVICE_ATTR(s1_power, 0644, s1_power_show, s1_power_store);

static inline struct dji_s1_driver_data *dji_s1_init(struct device *dev)
{
    struct dji_s1_driver_data *state;

    BUILD_BUG_ON(sizeof(struct dji_s1_driver_data) != 40);
    BUILD_BUG_ON(offsetof(struct platform_device, dev) != 16);
    BUILD_BUG_ON(offsetof(struct device, driver_data) != 88);
    BUILD_BUG_ON((GFP_KERNEL | __GFP_ZERO) != 0x24080c0);
    BUILD_BUG_ON(UDELAY_MULT != 214748);
    BUILD_BUG_ON(sizeof(struct platform_driver) != 92);
    BUILD_BUG_ON(sizeof(struct of_device_id) != 196);
    BUILD_BUG_ON(sizeof(struct device_attribute) != 16);

    state = devm_kzalloc(dev, sizeof(*state), GFP_KERNEL);
    if (!state)
        return ERR_PTR(-ENOMEM);

    state->hub_5vpwr_en = devm_gpiod_get(dev, "hub_5vpwr_en", GPIOD_OUT_LOW);
    if (IS_ERR(state->hub_5vpwr_en)) {
        long error = PTR_ERR(state->hub_5vpwr_en);

        dev_err(dev, "Failed to get GPIO for hub_5vpwr_en: %ld\n", error);
        return (struct dji_s1_driver_data *)error;
    }
    state->s1pwr_en = devm_gpiod_get(dev, "s1pwr_en", GPIOD_OUT_LOW);
    if (IS_ERR(state->s1pwr_en)) {
        long error = PTR_ERR(state->s1pwr_en);

        dev_err(dev, "Failed to get GPIO for s1pwr_en: %ld\n", error);
        return (struct dji_s1_driver_data *)error;
    }
    state->hub_rst = devm_gpiod_get(dev, "hub_rst", GPIOD_OUT_HIGH);
    if (IS_ERR(state->hub_rst)) {
        long error = PTR_ERR(state->hub_rst);

        dev_err(dev, "Failed to get GPIO for hub_rst: %ld\n", error);
        return (struct dji_s1_driver_data *)error;
    }
    state->s1pmu_rf_rst = devm_gpiod_get(dev, "s1pmu_rf_rst", GPIOD_OUT_LOW);
    if (IS_ERR(state->s1pmu_rf_rst)) {
        long error = PTR_ERR(state->s1pmu_rf_rst);

        dev_err(dev, "Failed to get GPIO for s1pmu_rf_rst: %ld\n", error);
        return (struct dji_s1_driver_data *)error;
    }
    state->vdd1 = regulator_get(dev, "vdd1");
    state->vdd11 = regulator_get(dev, "vdd11");
    state->vdd12 = regulator_get(dev, "vdd12");
    state->vdd13 = regulator_get(dev, "vdd13");
    state->vdd14 = regulator_get(dev, "vdd14");
    state->vdd15 = regulator_get(dev, "vdd15");
    if (IS_ERR(state->vdd11))
        printk("\0013%s: regulator get failed vdd11 rc=%d\n", __func__, (int)PTR_ERR(state->vdd11));
    return state;
}

static int dji_s1_probe(struct platform_device *pdev)
{
    struct dji_s1_driver_data *state;

    printk("dji_si_probe start\n");
    state = dji_s1_init(&pdev->dev);
    if (IS_ERR(state))
        return PTR_ERR(state);
    platform_set_drvdata(pdev, state);
    dji_s1_power_up(state);
    device_create_file(&pdev->dev, &dev_attr_s1_power);
    printk("dji_si_probe end\n");
    return 0;
}

static void dji_s1_shutdown(struct platform_device *pdev)
{
    struct dji_s1_driver_data *state = platform_get_drvdata(pdev);

    if (state) {
        dji_s1_power_down(state);
        device_remove_file(&pdev->dev, &dev_attr_s1_power);
    }
}

static int dji_s1_suspend(struct platform_device *pdev, pm_message_t state)
{
    struct timespec64 now = current_kernel_time64();

    printk("\0013dji s1  [%s][%ld]", __func__, (long)now.tv_sec);
    return 0;
}

static int dji_s1_resume(struct platform_device *pdev)
{
    struct timespec64 now = current_kernel_time64();

    printk("\0013dji s1 [%s][%ld]", __func__, (long)now.tv_sec);
    return 0;
}

static const struct of_device_id of_dji_s1_match[] = {
    { .compatible = "dji,s1" },
    { }
};

static struct platform_driver dji_s1_driver = {
    .probe = dji_s1_probe,
    .shutdown = dji_s1_shutdown,
    .suspend = dji_s1_suspend,
    .resume = dji_s1_resume,
    .driver = {
        .name = "dji-s1",
        .of_match_table = of_dji_s1_match,
    },
};
module_platform_driver(dji_s1_driver);
