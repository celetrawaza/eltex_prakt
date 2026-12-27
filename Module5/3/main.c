#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/sysfs.h>
#include <linux/printk.h>
#include <linux/vt_kern.h>
#include <linux/kd.h>
#include <linux/tty.h>
#include <linux/console.h>
#include <linux/kbd_kern.h>

#define SYS_NAME "mysys"

#define AUTHOR "celetrawaza"
MODULE_LICENSE("GPL");
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION("Sysfs demo module");

static int kbd_ioctl_set(unsigned long mask) {
    // mask &= 3;
    struct tty_struct *tty;
    int ret = -ENODEV;

    console_lock();
    // struct vc_data *vc = vc_cons[fg_console].d;
    tty = tty_port_tty_get(&vc_cons[fg_console].d->port);
    // tty = vc->port.tty;
    console_unlock();

    if (tty) {
        if (tty->ops && tty->ops->ioctl) ret = tty->ops->ioctl(tty, KDSETLED, mask);
        tty_kref_put(tty);
    } else {
        pr_debug("Failed to access foreground console\n");
        return ret;
    }
    if (!ret) {
        pr_debug("Failed to modify foreground console\n");
        return ret;
    }
    return ret;
}

static struct kobject *kobject = NULL;
static int value = 0;

static ssize_t value_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf) {
    return sysfs_emit(buf, "%d\n", value);
}

static ssize_t value_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count) {
    int res = kstrtoint(buf, 10, &value);
    if (res < 0) {
        pr_err("Failed to parse int at sysfs object %s\n", SYS_NAME);
        return res;
    }
    kbd_ioctl_set(value & 7);
    return count;
}

static struct kobj_attribute kobject_attrs =__ATTR(value, 0660, value_show, value_store);

static int __init sys_init (void) {
    int error = 0;

    kobject = kobject_create_and_add(SYS_NAME, kernel_kobj);
    if (!kobject) {
        pr_err("Failed to initialize sysfs object %s\n", SYS_NAME);
        return -ENOMEM;
    }

    error = sysfs_create_file(kobject, &kobject_attrs.attr);
    if (error) {
        pr_err("Failed to create sysfs file for %s\n", SYS_NAME);
        return error;
    }

    pr_debug("Loaded module %s\n", SYS_NAME);
    return 0;
}

static void sys_cleanup(void) {
    if (kobject) kobject_put(kobject);
}

static void __exit sys_destroy(void) {
    sys_cleanup();
    pr_debug("Unloaded module %s\n", SYS_NAME);
}

module_init(sys_init);
module_exit(sys_destroy);
