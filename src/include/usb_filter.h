#ifndef USB_FILTER_H
#define USB_FILTER_H

#include <linux/types.h>
#include <linux/device.h>
#include <linux/version.h>

/* Public APIs */
int usb_filter_blacklist_add(u16 vendor, u16 product);
int usb_filter_blacklist_remove(u16 vendor, u16 product);
void usb_filter_blacklist_clear(void);
int usb_filter_blacklist_count(void);

int usb_filter_load_from_efi(void);
int usb_filter_save_to_efi(void);

/* sysfs lifecycle */
int usb_filter_sysfs_init(void);
void usb_filter_sysfs_exit(void);

/* filter entry points */
int device_filter(struct device *dev, const struct device_driver *drv);

/* parse layer */
int parse_blacklist_string(const char *str,
			int (*callback)(u16 vid, u16 pid, void *user_data),
			void *user_data);

/* globals from main */
extern struct bus_type *pusb_bus_type;
extern struct device_type *pusb_device_type;
extern struct device_type *pusb_if_device_type;

/* filter enable switch */
extern bool usb_filter_enabled;

#endif /* USB_FILTER_H */
