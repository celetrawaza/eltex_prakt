#include <linux/kernel.h>
#include <linux/module.h>
#include <net/sock.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <net/net_namespace.h>
// #include <string.h>

#define NETLINK_NAME "mynetlink"

#define AUTHOR "celetrawaza"
MODULE_LICENSE("GPL");
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION("Netlink demo module");

#define PROTO 31
#define BUFSIZE 1024

static struct sock *nl_sk = NULL;

static void nl_recv(struct sk_buff *skb) {
    struct sk_buff *out;
    struct nlmsghdr *hdr;
    size_t msgsize;
    char *msg;
    pid_t pid;
    int res;
    char buf[BUFSIZE];

    hdr = (struct nlmsghdr *)skb->data;
    pid = hdr->nlmsg_pid;
    msg = (char*)nlmsg_data(hdr);
    msgsize = strlen(msg);

    pr_info("Netlink %s received msg payload from pid %d: %s\n", NETLINK_NAME, pid, msg);

    size_t written = snprintf(buf, sizeof(buf)-1, "Reply to '%s'", msg);

    if (written < 0) {
        pr_err("Error forming reply at netlink %s\n", NETLINK_NAME);
        return;
    }
    written++; // account for '\0'

    out = nlmsg_new(written, 0);

    if (!out) {
        pr_err("Failed to allocate new skb for netlink %s\n", NETLINK_NAME);
        return;
    }

    hdr = nlmsg_put(out, 0, 0, NLMSG_DONE, written, 0);
    if (!hdr) {
        pr_err("Error putting message in netlink %s\n", NETLINK_NAME);
        return;
    }
    NETLINK_CB(out).dst_group = 0;

    memcpy(nlmsg_data(hdr), buf, written);
    
    res = nlmsg_unicast(nl_sk, out, pid);

    if (res < 0) {
        pr_info("Error while sending back to user at netlink %s\n", NETLINK_NAME);
    }
}

static struct netlink_kernel_cfg cfg = {
   .groups  = 1,
   .input = nl_recv,
};

static int __init nl_init(void) {
    nl_sk = netlink_kernel_create(&init_net, PROTO, &cfg);
    if (!nl_sk) {
        pr_alert("Error creating socket %s\n", NETLINK_NAME);
        return -ENOMEM;
    }
    pr_info("Created netlink %s\n", NETLINK_NAME);
    return 0;
}

static void nl_cleanup(void) {
    netlink_kernel_release(nl_sk);
}

static void __exit nl_exit(void) {
    nl_cleanup();
    pr_info("Closed netlink %s\n", NETLINK_NAME);
}

module_init(nl_init);
module_exit(nl_exit);
