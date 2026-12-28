#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/sysfs.h>
#include <linux/printk.h>
#include <linux/netfilter_ipv4.h>
#include <linux/skbuff.h>
#include <linux/ip.h>
#include <linux/inet.h>
#include <linux/string.h>

#define SYS_NAME "mynflist"
#define BUFSIZE 1024
#define DELIM ",\n"

#define AUTHOR "celetrawaza"
MODULE_LICENSE("GPL");
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION("Netfilter demo module");

#define DELIM_INTERNAL "\n"
static struct kobject *kobject = NULL;
static bool nfin_reg = false;
static struct nf_hook_ops nfin;
static char value[BUFSIZE];
static size_t len = 0;

static ssize_t value_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf) {
    return sysfs_emit(buf, "%.*s", (int)len, value);
}

static ssize_t value_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count) {
    static char tmpbuf[BUFSIZE];
    memcpy(tmpbuf, buf, count);
    if (count <= 0) {
        tmpbuf[0] = '\0';
    } else {
        tmpbuf[count-1] = '\0';
    }
    const char *start = buf;
    len = 0;
    while (*start != '\0') {
        size_t curlen = strcspn(start, DELIM);

        size_t to_print = curlen + 1; // +\n
        if (len + to_print > BUFSIZE-1) { // +\0
            pr_info("%s: Provided list too long\n", SYS_NAME);
            break;
        }
        size_t printed = snprintf(value+len, BUFSIZE-len, "%.*s%s", (int)curlen, start, DELIM_INTERNAL);
        if (printed < to_print) {
            pr_err("%s: Remembered less than needed\n", SYS_NAME); // but not too critical
            value[len] = '\0';
            break;
        }

        len += printed;
        start += curlen;

        // If we stopped on a delimiter (not the end of string), skip it
        if (*start != '\0') {
            start++;
        }
    }
    return count;
}

static struct kobj_attribute kobject_attrs =__ATTR(value, 0660, value_show, value_store);

static unsigned int hook_func_in(void *priv, struct sk_buff *skb, const struct nf_hook_state *state) {
    struct iphdr *ip_header;
    static char ippbuf[INET_ADDRSTRLEN];

    ip_header = (struct iphdr *)skb_network_header(skb);
    snprintf(ippbuf, sizeof(ippbuf), "%pI4", &ip_header->saddr);
    const char *start = value;
    while (*start != '\0') {
        size_t curlen = strcspn(start, DELIM_INTERNAL);

        if (curlen > 0 && !strncmp(ippbuf, start, curlen)) {
            // BAN!
            pr_info("%s: Blocking packet from %s\n", SYS_NAME, ippbuf);
            return NF_DROP;
        }

        start += curlen;

        // If we stopped on a delimiter (not the end of string), skip it
        if (*start != '\0') {
            start++;
        }
    }
    return NF_ACCEPT;
}

static int __init nf_init(void) {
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

    nfin = (struct nf_hook_ops){
        .hook = hook_func_in, .hooknum = NF_INET_PRE_ROUTING,
        .pf = PF_INET, .priority = NF_IP_PRI_FIRST
    };
    nf_register_net_hook(&init_net, &nfin); 
    nfin_reg = true;

    pr_info("Loaded module %s\n", SYS_NAME);
    return 0;
}

static void nf_cleanup(void) {
    if (kobject) kobject_put(kobject);
    if (nfin_reg) nf_unregister_net_hook(&init_net, &nfin);
}

static void __exit nf_destroy(void) {
    nf_cleanup();
    pr_info("Unloaded module %s\n", SYS_NAME);
}

module_init(nf_init);
module_exit(nf_destroy);
