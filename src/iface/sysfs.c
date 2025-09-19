#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/slab.h>
#include <linux/kernel.h>
#include "../core/list.h"
#include "../storage/efi.h"

static bool filter_enabled = true;
static struct kobject *usb_filter_kobj;

int device_filter_enabled(void)
{
	return filter_enabled ? 1 : 0;
}
EXPORT_SYMBOL_GPL(device_filter_enabled);

extern int parse_blacklist_string(const char *str,
			int (*callback)(u16 vid, u16 pid, void *user_data),
			void *user_data);

static ssize_t list_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	int len = blacklist_to_string(buf, PAGE_SIZE);
	if (len < 0)
		return 0;
	return len;
}

static int add_callback(u16 vid, u16 pid, void *user_data)
{
	return blacklist_add_device(vid, pid);
}

static int remove_callback(u16 vid, u16 pid, void *user_data)
{
	return blacklist_remove_device(vid, pid);
}

static ssize_t add_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int n; char *tmp = kmalloc(count + 1, GFP_KERNEL); if (!tmp) return -ENOMEM;
	memcpy(tmp, buf, count); tmp[count] = '\0';
	n = parse_blacklist_string(tmp, add_callback, NULL);
	kfree(tmp);
	if (n < 0) return n;
	usb_filter_save_to_efi();
	return count;
}

static ssize_t remove_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int n; char *tmp = kmalloc(count + 1, GFP_KERNEL); if (!tmp) return -ENOMEM;
	memcpy(tmp, buf, count); tmp[count] = '\0';
	n = parse_blacklist_string(tmp, remove_callback, NULL);
	kfree(tmp);
	if (n < 0) return n;
	usb_filter_save_to_efi();
	return count;
}

static ssize_t clear_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	blacklist_clear_all(); usb_filter_save_to_efi(); return count;
}

static ssize_t enable_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%d\n", filter_enabled ? 1 : 0);
}

static ssize_t enable_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (buf[0] == '0') filter_enabled = false; else filter_enabled = true; return count;
}

static struct kobj_attribute list_attr   = __ATTR(list,   0444, list_show, NULL);
static struct kobj_attribute add_attr    = __ATTR(add,    0200, NULL, add_store);
static struct kobj_attribute remove_attr = __ATTR(remove, 0200, NULL, remove_store);
static struct kobj_attribute clear_attr  = __ATTR(clear,  0200, NULL, clear_store);
static struct kobj_attribute enable_attr = __ATTR(enable, 0644, enable_show, enable_store);

static struct attribute *usb_filter_attrs[] = {
	&list_attr.attr,
	&add_attr.attr,
	&remove_attr.attr,
	&clear_attr.attr,
	&enable_attr.attr,
	NULL,
};

static const struct attribute_group usb_filter_attr_group = {
	.attrs = usb_filter_attrs,
};

int usb_filter_sysfs_init(void)
{
	int ret;
	usb_filter_kobj = kobject_create_and_add("usb_filter", kernel_kobj);
	if (!usb_filter_kobj) return -ENOMEM;
	ret = sysfs_create_group(usb_filter_kobj, &usb_filter_attr_group);
	if (ret) { kobject_put(usb_filter_kobj); usb_filter_kobj = NULL; return ret; }
	pr_info("usb_filter: sysfs ready at /sys/kernel/usb_filter\n");
	return 0;
}
EXPORT_SYMBOL(usb_filter_sysfs_init);

void usb_filter_sysfs_exit(void)
{
	if (usb_filter_kobj) { sysfs_remove_group(usb_filter_kobj, &usb_filter_attr_group); kobject_put(usb_filter_kobj); usb_filter_kobj = NULL; }
}
EXPORT_SYMBOL(usb_filter_sysfs_exit);
