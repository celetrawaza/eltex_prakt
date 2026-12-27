#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

#define AUTHOR "celetrawaza"

MODULE_LICENSE("GPL");
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION("Hello world module");

static int __init hello_init(void) {
	printk(KERN_INFO "Hello world from " AUTHOR "!\n");
	return 0;
}

static void __exit hello_exit(void) {
	printk(KERN_INFO "Bye world from " AUTHOR "!\n");
}

module_init(hello_init);
module_exit(hello_exit);
