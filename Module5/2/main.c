#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/uaccess.h>
#include <linux/slab.h>

#define PROC_NAME "myproc"
#define QUEUE_SIZE 20

#define AUTHOR "celetrawaza"
MODULE_LICENSE("GPL");
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION("Procfs demo module");

typedef char char_t;
static size_t len = 0;
static char_t *msg = NULL;
static struct proc_dir_entry *proc_entry = NULL;
static const size_t MAX_BUF_SIZE = sizeof(char_t) * QUEUE_SIZE;

static ssize_t read_proc(struct file *filp, char *buf, size_t count, loff_t *offp) {
    if (*offp >= len) {
        return 0; // EOF
    }

    size_t to_read_max = len - *offp;

    if (count > to_read_max) {
        pr_info("Attempt to read too much data from procfs entry %s, trimming\n", PROC_NAME);
        count = to_read_max;
    }

    if (copy_to_user(buf, msg + *offp, count)) {
        pr_err("Failed to read from procfs entry %s\n", PROC_NAME);
        return -EFAULT;
    }

    *offp += count;
    return count;
}

static ssize_t write_proc(struct file *filp, const char *usrbuf, size_t usrcount, loff_t *offp) {
    if (*offp != 0) {
        pr_info("Attempt to write with offset to procfs entry %s, trimming\n", PROC_NAME);
        return -EINVAL;
    }
    size_t to_write = usrcount;
    if (to_write >= MAX_BUF_SIZE) {
        pr_info("Attempt to write too much data to procfs entry %s, trimming\n", PROC_NAME);
        to_write = MAX_BUF_SIZE-1;
    }
    if (copy_from_user(msg, usrbuf, to_write)) { // fail
        pr_err("Failed to write to procfs entry %s\n", PROC_NAME);
        return -EFAULT;
    }
    msg[to_write] = '\0';
    len = to_write;
    *offp += to_write;
    return to_write;
}

static const struct proc_ops proc_fops = {
    .proc_read = read_proc,
    .proc_write = write_proc,
};

static void proc_cleanup(void) {
    if (proc_entry) {
        proc_remove(proc_entry);
    }
    if (msg) {
        kfree(msg);
    }
}

static void proc_destroy(void) {
    proc_cleanup();
    pr_info("Unloaded module %s\n", PROC_NAME);
}

static int proc_init(void) {
    proc_entry = proc_create(PROC_NAME, 0666, NULL, &proc_fops);
    if (!proc_entry) {
        pr_err("Failed to create procfs entry %s\n", PROC_NAME);
        proc_cleanup();
        return -ENOMEM;
    }
    msg = kmalloc(MAX_BUF_SIZE, GFP_KERNEL);
    if (!msg) {
        pr_err("Failed to allocate memory for procfs entry %s\n", PROC_NAME);
        proc_cleanup();
        return -ENOMEM;
    }
    pr_info("Loaded module %s\n", PROC_NAME);
    return 0;
}

module_init(proc_init);
module_exit(proc_destroy);
