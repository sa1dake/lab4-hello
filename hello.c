// SPDX-License-Identifier: GPL-2.0
/*
 * hello.c - Lab 4: "Hello, world!" kernel module with a parameter
 * and a list of print event timestamps.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/init.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/printk.h>
#include <linux/list.h>
#include <linux/ktime.h>
#include <linux/slab.h>

MODULE_AUTHOR("IO-44, 4407");
MODULE_DESCRIPTION("Hello, world module with parameter and event list");
MODULE_LICENSE("GPL");

static uint howmany = 1;
module_param(howmany, uint, 0444);
MODULE_PARM_DESC(howmany, "How many times to print 'Hello, world!' (default 1, max 10)");

struct hello_event {
	struct list_head list;
	ktime_t time;
};

static LIST_HEAD(hello_list);

static void hello_free_list(bool print)
{
	struct hello_event *ev, *tmp;

	list_for_each_entry_safe(ev, tmp, &hello_list, list) {
		if (print)
			pr_info("event time: %lld ns\n", ktime_to_ns(ev->time));
		list_del(&ev->list);
		kfree(ev);
	}
}

static int __init hello_init(void)
{
	struct hello_event *ev;
	uint i;

	if (howmany > 10) {
		pr_err("howmany=%u is greater than 10, module not loaded\n",
		       howmany);
		return -EINVAL;
	}

	if (howmany == 0 || (howmany >= 5 && howmany <= 10))
		pr_warn("howmany=%u is 0 or in range 5..10, continuing\n",
			howmany);

	for (i = 0; i < howmany; i++) {
		ev = kmalloc(sizeof(*ev), GFP_KERNEL);
		if (!ev) {
			hello_free_list(false);
			return -ENOMEM;
		}
		ev->time = ktime_get();
		list_add_tail(&ev->list, &hello_list);
		pr_info("Hello, world!\n");
	}

	return 0;
}

static void __exit hello_exit(void)
{
	hello_free_list(true);
}

module_init(hello_init);
module_exit(hello_exit);
