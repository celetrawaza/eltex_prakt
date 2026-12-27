#include <linux/cdev.h>
// #include <linux/delay.h>
// #include <linux/device.h>
// #include <linux/fs.h>
// #include <linux/init.h>
// #include <linux/irq.h>
#include <linux/kernel.h>
#include <linux/module.h>
// #include <linux/poll.h>
#include <linux/atomic.h>

#define DEVICE_NAME "mychardev"
#define BUFFER_SIZE 20

#define AUTHOR "celetrawaza"
MODULE_LICENSE("GPL");
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION("Chardev demo module");

static bool dev_alloc = false;
static dev_t dev_num;
static bool dev_added = false;
static struct cdev my_cdev;
static bool dev_class = false;
static struct class *my_class = NULL;
static bool dev_dev = false;
static struct device *my_device = NULL;
static char buf[BUFFER_SIZE];
static size_t len = 0;

enum {
    CDEV_NOT_USED = 0,
    CDEV_EXCLUSIVE_OPEN = 1,
};
static atomic_t already_open = ATOMIC_INIT(CDEV_NOT_USED);

static int dev_open(struct inode *inode, struct file *file) {
    if (CDEV_NOT_USED != atomic_cmpxchg(&already_open, CDEV_NOT_USED, CDEV_EXCLUSIVE_OPEN))
        return -EBUSY; // Устройство уже занято другим процессом
    pr_info("%s: device opened\n", DEVICE_NAME);
    return 0;
}

static int dev_release(struct inode *inode, struct file *file) {
    atomic_set(&already_open, CDEV_NOT_USED);
    pr_info("%s: device closed\n", DEVICE_NAME);
    return 0;
}

static ssize_t dev_read(struct file *file, char __user *user_buf, size_t usrlen, loff_t *offset) {
    if (*offset >= len) return 0;

    size_t to_read = len - *offset;

    if (usrlen > to_read) len = to_read;

    if (copy_to_user(user_buf, buf + *offset, len)) {
        pr_debug("Error reading at device %s\n", DEVICE_NAME);
        return -EFAULT;
    }

    *offset += len;
    return len;
}

static ssize_t dev_write(struct file *file, const char __user *user_buf, size_t usrlen, loff_t *offset) {
    if (*offset != 0) {
        pr_debug("Attempt to write with offset to chardev %s, ignored\n", DEVICE_NAME);
        return -EINVAL;
    }

    if (usrlen >= BUFFER_SIZE) usrlen = BUFFER_SIZE - 1;

    if (copy_from_user(buf, user_buf, usrlen)) {
        pr_debug("Error writing at device %s\n", DEVICE_NAME);
        return -EFAULT;
    }

    buf[usrlen] = '\0';
    len = usrlen;
    *offset += usrlen;
    return usrlen;
}

static struct file_operations chardev_fops = {
    .owner = THIS_MODULE,
    .read = dev_read,
    .write = dev_write,
    .open = dev_open,
    .release = dev_release,
};

static void chardev_cleanup(void) {
    if (dev_dev) device_destroy(my_class, dev_num);
    if (dev_class) class_destroy(my_class);
    if (dev_added) cdev_del(&my_cdev);
    if (dev_alloc) unregister_chrdev_region(dev_num, 1);
}

static int __init chardev_init(void) {
    int ret = 0;
    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("Error allocating region for chardev %s\n", DEVICE_NAME);
        chardev_cleanup();
        return ret;
    }
    dev_alloc = true;

    cdev_init(&my_cdev, &chardev_fops);
    ret = cdev_add(&my_cdev, dev_num, 1);
    if (ret < 0) {
        pr_err("Error adding chardev %s\n", DEVICE_NAME);
        chardev_cleanup();
        return ret;
    }
    dev_added = true;

    my_class = class_create(DEVICE_NAME);
    if (IS_ERR(my_class)) {
        pr_err("Error creating class for chardev %s\n", DEVICE_NAME);
        ret = PTR_ERR(my_class);
        chardev_cleanup();
        return ret;
    }
    dev_class = true;

    if (IS_ERR(my_device = device_create(my_class, NULL, dev_num, NULL, DEVICE_NAME))) {
        pr_err("Error creating chardev %s\n", DEVICE_NAME);
        chardev_cleanup();
        ret = -ENOMEM;
        return ret;
    }
    dev_dev = true;

    pr_info("Chardev %s initialized with major %d\n", DEVICE_NAME, MAJOR(dev_num));
    return 0;
}

static void __exit chardev_exit(void) {
    chardev_cleanup();
    pr_info("Chardev %s unregistered\n", DEVICE_NAME);
}

module_init(chardev_init);
module_exit(chardev_exit);
