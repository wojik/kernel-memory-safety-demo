// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/miscdevice.h>

#define IOCTL_ALLOC_OBJ   _IO('v', 1)
#define IOCTL_FREE_OBJ    _IO('v', 2)
#define IOCTL_OOB_WRITE   _IO('v', 3)
#define IOCTL_STACK_OVF   _IOW('v', 4, size_t)
#define IOCTL_STACK_PANIC _IOW('v', 5, size_t)

struct demo_obj {
    char data[32];
    void (*callback)(void);
};

static struct demo_obj *global_ptr;

static void safe_cb(void) {
    pr_info("vuln_kmod: bezpieczne wywolanie callbacku\n");
}

/* Funkcja bez instrumentacji KASAN, ale ZE Stack Protectorem */
static noinline __no_kasan_or_inline void trigger_stack_canary(size_t len) {
    volatile char stack_buf[16];
    size_t i;

    for (i = 0; i < len; i++)
        stack_buf[i] = 'B';

    pr_info("vuln_kmod: zapisano %zu bajtow na stos (bez KASAN)\n", len);
}

static long vuln_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    char stack_buf[16];
    size_t len;

    switch (cmd) {
    case IOCTL_ALLOC_OBJ:
        global_ptr = kmalloc(sizeof(*global_ptr), GFP_KERNEL);
        if (!global_ptr)
            return -ENOMEM;
        strcpy(global_ptr->data, "Aktywny obiekt SLUB");
        global_ptr->callback = safe_cb;
        pr_info("vuln_kmod: zaalokowano obiekt pod %px\n", global_ptr);
        break;

    case IOCTL_FREE_OBJ:
        kfree(global_ptr);
        pr_info("vuln_kmod: zwolniono obiekt (wskaznik pozostal!)\n");
        break;

    case IOCTL_OOB_WRITE:
        if (!global_ptr)
            return -EINVAL;
        memset(global_ptr->data, 'A', 48);
        break;

    case IOCTL_STACK_OVF:
        len = (size_t)arg;
        memset(stack_buf, 'B', len);
        pr_info("vuln_kmod: zapisano %zu bajtow na stos\n", len);
        break;

    case IOCTL_STACK_PANIC:
        len = (size_t)arg;
        trigger_stack_canary(len);
        break;

    default:
        return -EINVAL;
    }
    return 0;
}

static ssize_t vuln_read(struct file *file, char __user *buf, size_t count, loff_t *ppos) {
    if (!global_ptr)
        return -EINVAL;
    pr_info("vuln_kmod: odczyt danych: %s\n", global_ptr->data);
    if (global_ptr->callback)
        global_ptr->callback();
    return 0;
}

static const struct file_operations vuln_fops = {
    .owner          = THIS_MODULE,
    .unlocked_ioctl = vuln_ioctl,
    .read           = vuln_read,
};

static struct miscdevice vuln_misc = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "vuln_mem",
    .fops  = &vuln_fops,
};

static int __init vuln_init(void) {
    return misc_register(&vuln_misc);
}

static void __exit vuln_exit(void) {
    misc_deregister(&vuln_misc);
}

module_init(vuln_init);
module_exit(vuln_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Modul demonstracyjny KASAN i Stack Protector");
