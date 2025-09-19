#include <linux/kernel.h>
#include "../include/usb_filter.h"
#include "list.h"

int usb_filter_blacklist_add(u16 vendor, u16 product)
{
	int ret = blacklist_add_device(vendor, product);
	if (ret == 0)
		pr_info("usb_filter: Added %04x:%04x to blacklist\n", vendor, product);
	return ret;
}
EXPORT_SYMBOL(usb_filter_blacklist_add);

int usb_filter_blacklist_remove(u16 vendor, u16 product)
{
	int ret = blacklist_remove_device(vendor, product);
	if (ret == 0)
		pr_info("usb_filter: Removed %04x:%04x from blacklist\n", vendor, product);
	return ret;
}
EXPORT_SYMBOL(usb_filter_blacklist_remove);

void usb_filter_blacklist_clear(void)
{
	blacklist_clear_all();
	pr_info("usb_filter: Blacklist cleared\n");
}
EXPORT_SYMBOL(usb_filter_blacklist_clear);

int usb_filter_blacklist_count(void)
{
	return blacklist_get_count();
}
EXPORT_SYMBOL(usb_filter_blacklist_count);
