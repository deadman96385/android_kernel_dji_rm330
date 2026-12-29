/* Report the SD card speed class to user space through procfs.
 * As in the stock kernel, there is no release callback or removal on exit. */
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

int sdcard_speed_type = 2;

static int sdcard_speed_type_show(struct seq_file *seq, void *unused)
{
    seq_printf(seq, "%d", sdcard_speed_type);
    return 0;
}

static int sdcard_speed_type_open(struct inode *inode, struct file *file)
{
    return single_open(file, sdcard_speed_type_show, NULL);
}

static const struct file_operations sdcard_speed_type_ops = {
    .read = seq_read,
    .open = sdcard_speed_type_open,
};

static int __init sdcard_speed_type_func_init(void)
{
    BUILD_BUG_ON(sizeof(struct file_operations) != 120);
    BUILD_BUG_ON(offsetof(struct file_operations, read) != 8);
    BUILD_BUG_ON(offsetof(struct file_operations, open) != 48);
    if (!proc_create("sdcard_speed_type", 0, NULL, &sdcard_speed_type_ops))
        printk("\0013[%s]proc_create sdcard_speed_type failed\n", __func__);
    return 0;
}

static void __exit sdcard_speed_type_func_exit(void)
{
    /* The stock exit function does nothing. */
    return;
}
module_init(sdcard_speed_type_func_init);
module_exit(sdcard_speed_type_func_exit);
