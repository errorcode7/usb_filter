#include <linux/list.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/usb.h>
#include <linux/kernel.h>
#include "list.h"

typedef struct fbd_device_entry {
	struct list_head list;
	u32 id;
	char name[32];
} fbd_device_entry;

static LIST_HEAD(block_list_head);
static DEFINE_MUTEX(blacklist_mutex);

static inline u32 fbd_id(struct usb_device *udev)
{
	return (u32)le16_to_cpu(udev->descriptor.idVendor) << 16 |
	       (u32)le16_to_cpu(udev->descriptor.idProduct);
}

int device_check(struct usb_device *udev)
{
	fbd_device_entry *pos;
	u32 device_id = fbd_id(udev);
	int found = 0;
	mutex_lock(&blacklist_mutex);
	list_for_each_entry(pos, &block_list_head, list) {
		if (pos->id == device_id) { found = 1; break; }
	}
	mutex_unlock(&blacklist_mutex);
	return found;
}
EXPORT_SYMBOL_GPL(device_check);

int blacklist_add_device(u16 vid, u16 pid)
{
	fbd_device_entry *entry;
	u32 device_id = ((u32)vid << 16) | (u32)pid;
	mutex_lock(&blacklist_mutex);
	list_for_each_entry(entry, &block_list_head, list) {
		if (entry->id == device_id) { mutex_unlock(&blacklist_mutex); return 0; }
	}
	entry = kmalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry) { mutex_unlock(&blacklist_mutex); return -ENOMEM; }
	entry->id = device_id;
	snprintf(entry->name, sizeof(entry->name), "%04x:%04x", vid, pid);
	INIT_LIST_HEAD(&entry->list);
	list_add_tail(&entry->list, &block_list_head);
	mutex_unlock(&blacklist_mutex);
	return 0;
}
EXPORT_SYMBOL_GPL(blacklist_add_device);

int blacklist_remove_device(u16 vid, u16 pid)
{
	fbd_device_entry *pos, *tmp;
	u32 device_id = ((u32)vid << 16) | (u32)pid;
	int found = 0;
	mutex_lock(&blacklist_mutex);
	list_for_each_entry_safe(pos, tmp, &block_list_head, list) {
		if (pos->id == device_id) { list_del(&pos->list); kfree(pos); found = 1; break; }
	}
	mutex_unlock(&blacklist_mutex);
	return found ? 0 : -ENOENT;
}
EXPORT_SYMBOL_GPL(blacklist_remove_device);

void blacklist_clear_all(void)
{
	fbd_device_entry *pos, *tmp;
	mutex_lock(&blacklist_mutex);
	list_for_each_entry_safe(pos, tmp, &block_list_head, list) {
		list_del(&pos->list);
		kfree(pos);
	}
	mutex_unlock(&blacklist_mutex);
}
EXPORT_SYMBOL_GPL(blacklist_clear_all);

int blacklist_get_count(void)
{
	int count = 0; fbd_device_entry *pos;
	mutex_lock(&blacklist_mutex);
	list_for_each_entry(pos, &block_list_head, list) { count++; }
	mutex_unlock(&blacklist_mutex);
	return count;
}
EXPORT_SYMBOL_GPL(blacklist_get_count);

int blacklist_to_string(char *buffer, size_t size)
{
	fbd_device_entry *pos; int len = 0;
	if (!buffer || size == 0) return -EINVAL;
	mutex_lock(&blacklist_mutex);
	list_for_each_entry(pos, &block_list_head, list) {
		u16 vid = (pos->id >> 16) & 0xFFFF; u16 pid = pos->id & 0xFFFF;
		if (len + 10 < size) len += snprintf(buffer + len, size - len, "%04x:%04x,", vid, pid);
		else break;
	}
	mutex_unlock(&blacklist_mutex);
	if (len > 0 && buffer[len - 1] == ',') { buffer[len - 1] = '\0'; len--; }
	else if (len < size) { buffer[len] = '\0'; }
	return len;
}
EXPORT_SYMBOL_GPL(blacklist_to_string);
