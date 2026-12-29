/* DJI RM330 battery and AC power supplies.
 * Written from the behaviour of the stock kernel, error paths included. */
#include <linux/device.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/sysfs.h>
#include <linux/workqueue.h>

struct supply_readings {
    int field_84;
    int capacity;
    int voltage_now;
    int current_now;
    int status;
    int temp;
    int charging_enabled;
    int charge_type;
    int interval_ms;
    int changed;
};

struct supply_state {
    struct workqueue_struct *bat_queue;
    struct delayed_work bat_work;
    struct workqueue_struct *ac_queue;
    struct delayed_work ac_work;
    struct device *dev;
    struct power_supply *battery;
    struct power_supply *ac;
    int unknown[4];
    struct supply_readings readings;
    int last;
};

/* The fields marked unknown are not used in this kernel. */
#define SUPPLY_ALLOCATION_SIZE 176
#define READINGS_OFFSET 0x84


static int dbg_enable;
static struct supply_state *g_dji_bat;

module_param_named(dbg_level, dbg_enable, int, 0644);

static inline struct supply_readings *readings(struct supply_state *state)
{
    BUILD_BUG_ON(sizeof(struct supply_state) != SUPPLY_ALLOCATION_SIZE);
    BUILD_BUG_ON(offsetof(struct supply_state, readings) != READINGS_OFFSET);
    BUILD_BUG_ON(READINGS_OFFSET + sizeof(struct supply_readings) > SUPPLY_ALLOCATION_SIZE);
    BUILD_BUG_ON(offsetof(struct supply_state, bat_work) != 4);
    BUILD_BUG_ON(offsetof(struct supply_state, ac_work) != 56);
    BUILD_BUG_ON(offsetof(struct supply_state, dev) != 104);
    BUILD_BUG_ON(offsetof(struct supply_state, battery) != 108);
    BUILD_BUG_ON(offsetof(struct supply_state, ac) != 112);
    BUILD_BUG_ON(offsetof(struct platform_device, dev) + offsetof(struct device, driver_data) != 104);
    BUILD_BUG_ON((GFP_KERNEL | __GFP_ZERO) != 0x24080c0);
    BUILD_BUG_ON(sizeof(struct power_supply_desc) != 44);
    BUILD_BUG_ON(sizeof(struct power_supply_config) != 16);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_STATUS != 0);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_CHARGE_TYPE != 1);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_HEALTH != 2);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_PRESENT != 3);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_ONLINE != 4);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_TECHNOLOGY != 6);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_VOLTAGE_MAX != 8);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_VOLTAGE_NOW != 12);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_CURRENT_MAX != 16);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_CURRENT_NOW != 17);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_CAPACITY != 44);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_TEMP != 49);
    BUILD_BUG_ON(POWER_SUPPLY_PROP_CHARGING_ENABLED != 68);
    return &state->readings;
}

static void dji_bat_work(struct work_struct *work)
{
    struct supply_state *state = container_of(to_delayed_work(work),
            struct supply_state, bat_work);
    struct supply_readings *data = readings(state);

    data->status = data->capacity == 100 ? 4 : data->status;
    if (dbg_enable)
        printk("\0016status = %d\n", data->status);
    if (dbg_enable)
        printk("\0016capacity = %d\n", data->capacity);
    if (dbg_enable)
        printk("\0016voltage = %d\n", data->voltage_now);
    if (dbg_enable)
        printk("\0016charger_type = %d\n", data->charge_type);
    power_supply_changed(state->battery);
    queue_delayed_work(state->bat_queue, &state->bat_work,
            msecs_to_jiffies(data->interval_ms));
}

static void dji_ac_work(struct work_struct *work)
{
    struct supply_state *state = container_of(to_delayed_work(work),
            struct supply_state, ac_work);
    struct supply_readings *data = readings(state);

    power_supply_changed(state->ac);
    queue_delayed_work(state->ac_queue, &state->ac_work,
            msecs_to_jiffies(data->interval_ms));
}

static int dji_battery_get_property(struct power_supply *psy,
        enum power_supply_property property, union power_supply_propval *out)
{
    struct supply_state *state = power_supply_get_drvdata(psy);

    switch (property) {
    case POWER_SUPPLY_PROP_STATUS:
        WRITE_ONCE(out->intval, readings(state)->capacity == 100 ? 4 : readings(state)->status);
        break;
    case POWER_SUPPLY_PROP_CHARGE_TYPE:
        out->intval = readings(state)->charge_type;
        break;
    case POWER_SUPPLY_PROP_HEALTH:
        out->intval = 1;
        break;
    case POWER_SUPPLY_PROP_PRESENT:
        WRITE_ONCE(out->intval, readings(state)->voltage_now > 0);
        break;
    case POWER_SUPPLY_PROP_TECHNOLOGY:
        out->intval = 2;
        break;
    case POWER_SUPPLY_PROP_VOLTAGE_NOW:
        out->intval = readings(state)->voltage_now;
        break;
    case POWER_SUPPLY_PROP_CURRENT_NOW:
        out->intval = (int)((unsigned int)readings(state)->current_now * 1000u);
        break;
    case POWER_SUPPLY_PROP_CAPACITY:
        out->intval = readings(state)->capacity;
        break;
    case POWER_SUPPLY_PROP_TEMP:
        out->intval = readings(state)->temp;
        break;
    case POWER_SUPPLY_PROP_CHARGING_ENABLED:
        out->intval = readings(state)->charging_enabled;
        break;
    default:
        break;
    }
    return 0;
}

static enum power_supply_property dji_battery_properties[] = {
    POWER_SUPPLY_PROP_CAPACITY,
    POWER_SUPPLY_PROP_STATUS,
    POWER_SUPPLY_PROP_HEALTH,
    POWER_SUPPLY_PROP_PRESENT,
    POWER_SUPPLY_PROP_VOLTAGE_NOW,
    POWER_SUPPLY_PROP_CURRENT_NOW,
    POWER_SUPPLY_PROP_TECHNOLOGY,
    POWER_SUPPLY_PROP_TEMP,
    POWER_SUPPLY_PROP_CHARGING_ENABLED,
    POWER_SUPPLY_PROP_CHARGE_TYPE,
};

static const struct power_supply_desc dji_bat_desc = {
    .name = "aprimary-bat",
    .type = POWER_SUPPLY_TYPE_BATTERY,
    .properties = dji_battery_properties,
    .num_properties = ARRAY_SIZE(dji_battery_properties),
    .get_property = dji_battery_get_property,
};

static int dji_ac_get_property(struct power_supply *psy,
        enum power_supply_property property, union power_supply_propval *out)
{
    struct supply_state *state = power_supply_get_drvdata(psy);
    int online = readings(state)->status == 1;

    switch (property) {
    case POWER_SUPPLY_PROP_STATUS:
        out->intval = online;
        break;
    case POWER_SUPPLY_PROP_HEALTH:
        out->intval = 1;
        break;
    case POWER_SUPPLY_PROP_ONLINE:
        out->intval = online;
        break;
    case POWER_SUPPLY_PROP_VOLTAGE_MAX:
        out->intval = 12000;
        break;
    case POWER_SUPPLY_PROP_CURRENT_MAX:
        out->intval = 5000;
        break;
    default:
        break;
    }
    return 0;
}

static enum power_supply_property ac_power_supply_props[] = {
    POWER_SUPPLY_PROP_STATUS,
    POWER_SUPPLY_PROP_ONLINE,
    POWER_SUPPLY_PROP_HEALTH,
    POWER_SUPPLY_PROP_CURRENT_MAX,
    POWER_SUPPLY_PROP_VOLTAGE_MAX,
};

static const struct power_supply_desc dji_ac_desc = {
    .name = "aprimary-ac",
    .type = POWER_SUPPLY_TYPE_MAINS,
    .properties = ac_power_supply_props,
    .num_properties = ARRAY_SIZE(ac_power_supply_props),
    .get_property = dji_ac_get_property,
};

static char *dji_charger_supplied_to[] = {
    "primary-battery",
    "ac-charger",
};

static ssize_t dji_bat_capacity_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "capacity %d\n", readings(g_dji_bat)->capacity);
}

static ssize_t dji_bat_capacity_store(struct device *dev,
        struct device_attribute *attr, const char *buf, size_t count)
{
    struct supply_readings *data;
    int value = 0;

    if (kstrtoint(buf, 0, &value)) {
        printk("%s:kstrtoint error\n", __func__);
        return count;
    }
    data = readings(g_dji_bat);
    if (data->capacity != value) {
        WRITE_ONCE(data->changed, 1);
        WRITE_ONCE(data->capacity, value);
    }
    return count;
}

static DEVICE_ATTR(capacity, 0644, dji_bat_capacity_show, dji_bat_capacity_store);

static ssize_t dji_bat_voltage_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "voltage %d\n", readings(g_dji_bat)->voltage_now);
}

static ssize_t dji_bat_voltage_store(struct device *dev,
        struct device_attribute *attr, const char *buf, size_t count)
{
    struct supply_readings *data;
    int value = 0;

    if (kstrtoint(buf, 0, &value)) {
        printk("%s:kstrtoint error\n", __func__);
        return count;
    }
    data = readings(g_dji_bat);
    if (data->voltage_now != value) {
        WRITE_ONCE(data->changed, 1);
        WRITE_ONCE(data->voltage_now, (int)((unsigned int)value * 1000u));
    }
    return count;
}

static DEVICE_ATTR(voltage_now, 0644, dji_bat_voltage_show, dji_bat_voltage_store);

static ssize_t dji_bat_current_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "current_now %d\n", readings(g_dji_bat)->current_now);
}

static ssize_t dji_bat_current_store(struct device *dev,
        struct device_attribute *attr, const char *buf, size_t count)
{
    struct supply_readings *data;
    int value = 0;

    if (kstrtoint(buf, 0, &value)) {
        printk("%s:kstrtoint error\n", __func__);
        return count;
    }
    data = readings(g_dji_bat);
    if (data->current_now != value) {
        WRITE_ONCE(data->changed, 1);
        WRITE_ONCE(data->current_now, value);
    }
    return count;
}

static DEVICE_ATTR(current_now, 0644, dji_bat_current_show, dji_bat_current_store);

static ssize_t dji_bat_status_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "status %d\n", readings(g_dji_bat)->status);
}

static ssize_t dji_bat_status_store(struct device *dev,
        struct device_attribute *attr, const char *buf, size_t count)
{
    int value = 0;

    if (kstrtoint(buf, 0, &value)) {
        printk("%s:kstrtoint error\n", __func__);
        return count;
    }
    if (value == 0)
        WRITE_ONCE(readings(g_dji_bat)->status, 2);
    else
        readings(g_dji_bat)->status = value == 1 ? 1 : 0;
    WRITE_ONCE(readings(g_dji_bat)->changed, 1);
    return count;
}

static DEVICE_ATTR(status, 0644, dji_bat_status_show, dji_bat_status_store);

static ssize_t dji_bat_temperature_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "temperature %d\n", readings(g_dji_bat)->temp);
}

static ssize_t dji_bat_temperature_store(struct device *dev,
        struct device_attribute *attr, const char *buf, size_t count)
{
    struct supply_readings *data;
    int value = 0;

    if (kstrtoint(buf, 0, &value)) {
        printk("%s:kstrtoint error\n", __func__);
        return count;
    }
    data = readings(g_dji_bat);
    if (data->temp != value) {
        WRITE_ONCE(data->changed, 1);
        WRITE_ONCE(data->temp, value);
    }
    return count;
}

static DEVICE_ATTR(temp, 0644, dji_bat_temperature_show, dji_bat_temperature_store);

static ssize_t dji_bat_charge_type_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "status %d\n", readings(g_dji_bat)->charge_type);
}

static ssize_t dji_bat_charge_type_store(struct device *dev,
        struct device_attribute *attr, const char *buf, size_t count)
{
    int value = 0;

    if (kstrtoint(buf, 0, &value)) {
        printk("%s:kstrtoint error\n", __func__);
        return count;
    }
    printk("%s:set charge_type value %d\n", __func__, value);
    if (value == 2 || value == 3)
        WRITE_ONCE(readings(g_dji_bat)->charge_type, 3);
    else
        readings(g_dji_bat)->charge_type = value == 1 ? 1 : 2;
    WRITE_ONCE(readings(g_dji_bat)->changed, 1);
    return count;
}

static DEVICE_ATTR(charge_type, 0644, dji_bat_charge_type_show, dji_bat_charge_type_store);

static struct attribute *dji_bat_attributes[] = {
    &dev_attr_capacity.attr,
    &dev_attr_voltage_now.attr,
    &dev_attr_current_now.attr,
    &dev_attr_status.attr,
    &dev_attr_temp.attr,
    &dev_attr_charge_type.attr,
    NULL,
};

static struct attribute_group dji_bat_attribute_group = {
    .attrs = dji_bat_attributes,
};

static int dji_bat_probe(struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    struct power_supply_config cfg = { };
    struct supply_state *state;
    int rc;

    dev_info(dev, "dji_bat_probe enter\n");
    if (g_dji_bat) {
        dev_info(dev, "dji battery has init\n");
        return 0;
    }
    state = devm_kzalloc(dev, SUPPLY_ALLOCATION_SIZE, GFP_KERNEL);
    if (!state) {
        dev_err(dev, "fail to allocate memory for dji\n");
        return -ENOMEM;
    }
    state->dev = dev;
    platform_set_drvdata(pdev, state);
    cfg.drv_data = state;
    cfg.supplied_to = dji_charger_supplied_to;
    cfg.num_supplicants = ARRAY_SIZE(dji_charger_supplied_to);
    state->battery = devm_power_supply_register(dev, &dji_bat_desc, &cfg);
    if (IS_ERR(state->battery)) {
        dev_err(dev, "power supply register dji bat error\n");
        return 0;
    }
    state->ac = devm_power_supply_register(dev, &dji_ac_desc, &cfg);
    if (IS_ERR(state->ac)) {
        dev_err(dev, "power supply register dji ac error\n");
        return 0;
    }
    state->readings.status = 3;
    state->readings.field_84 = 0;
    state->readings.capacity = 60;
    g_dji_bat = state;
    state->readings.charging_enabled = 1;
    state->readings.charge_type = 1;
    state->readings.voltage_now = 0;
    state->readings.interval_ms = 5000;
    state->readings.changed = 0;
    state->bat_queue = create_singlethread_workqueue("dji_battery_workqueue");
    INIT_DELAYED_WORK(&state->bat_work, dji_bat_work);
    queue_delayed_work(state->bat_queue, &state->bat_work, 0);
    state->ac_queue = create_singlethread_workqueue("dji_ac_workqueue");
    INIT_DELAYED_WORK(&state->ac_work, dji_ac_work);
    queue_delayed_work(state->ac_queue, &state->ac_work, 0);
    rc = sysfs_create_group(&dev->kobj, &dji_bat_attribute_group);
    if (rc) {
        dev_err(dev, "%s() - ERROR: sysfs_create_group() failed.\n", __func__);
        goto fail;
    }
    dev_info(dev, "dji primary battery probe sucess\n");
    return 0;

fail:
    sysfs_remove_group(&dev->kobj, &dji_bat_attribute_group);
    if (state->bat_queue)
        destroy_workqueue(state->bat_queue);
    return rc;
}

int dji_battery_init(struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    struct power_supply_config cfg = { };
    struct supply_state *state;
    int rc;

    dev_info(dev, "dji_battery_init enter\n");
    if (g_dji_bat) {
        dev_info(dev, "dji battery has init\n");
        return 0;
    }
    state = devm_kzalloc(dev, SUPPLY_ALLOCATION_SIZE, GFP_KERNEL);
    if (!state) {
        dev_err(dev, "fail to allocate memory for dji\n");
        return -ENOMEM;
    }
    state->dev = dev;
    platform_set_drvdata(pdev, state);
    cfg.drv_data = state;
    cfg.supplied_to = dji_charger_supplied_to;
    cfg.num_supplicants = ARRAY_SIZE(dji_charger_supplied_to);
    state->battery = devm_power_supply_register(dev, &dji_bat_desc, &cfg);
    if (IS_ERR(state->battery)) {
        dev_err(dev, "power supply register dji bat error\n");
        return 0;
    }
    state->ac = devm_power_supply_register(dev, &dji_ac_desc, &cfg);
    if (IS_ERR(state->ac)) {
        dev_err(dev, "power supply register dji ac error\n");
        return 0;
    }
    state->readings.status = 3;
    state->readings.field_84 = 0;
    state->readings.capacity = 60;
    g_dji_bat = state;
    state->readings.charging_enabled = 1;
    state->readings.charge_type = 1;
    state->readings.voltage_now = 0;
    state->readings.interval_ms = 5000;
    state->readings.changed = 0;
    state->bat_queue = create_singlethread_workqueue("dji_battery_workqueue");
    INIT_DELAYED_WORK(&state->bat_work, dji_bat_work);
    queue_delayed_work(state->bat_queue, &state->bat_work, 0);
    state->ac_queue = create_singlethread_workqueue("dji_ac_workqueue");
    INIT_DELAYED_WORK(&state->ac_work, dji_ac_work);
    queue_delayed_work(state->ac_queue, &state->ac_work, 0);
    rc = sysfs_create_group(&dev->kobj, &dji_bat_attribute_group);
    if (rc) {
        dev_err(dev, "%s() - ERROR: sysfs_create_group() failed.\n", __func__);
        goto fail;
    }
    dev_info(dev, "dji primary battery init sucess\n");
    return 0;

fail:
    sysfs_remove_group(&dev->kobj, &dji_bat_attribute_group);
    if (state->bat_queue)
        destroy_workqueue(state->bat_queue);
    return rc;
}

static int dji_bat_remove(struct platform_device *pdev)
{
    struct supply_state *state = platform_get_drvdata(pdev);

    if (state->bat_queue)
        destroy_workqueue(state->bat_queue);
    return 0;
}

static const struct of_device_id dji_dt_ids[] = {
    { .compatible = "dji,primary-battery" },
    /* The stock table has no terminating entry. */
};

static struct platform_driver dji_bat_driver = {
    .probe = dji_bat_probe,
    .remove = dji_bat_remove,
    .driver = {
        .name = "dji-primary-battery",
        .of_match_table = dji_dt_ids,
    },
};

static void __exit dji_bat_exit(void)
{
    printk("\0016dji_bat driver exited\n");
    platform_driver_unregister(&dji_bat_driver);
}
module_exit(dji_bat_exit);

static int __init dji_bat_init(void)
{
    printk("\0016dji_bat driver installing..\n");
    return platform_driver_register(&dji_bat_driver);
}
module_init(dji_bat_init);
