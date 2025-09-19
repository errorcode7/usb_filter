#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/usb.h>
#include <linux/device.h>
#include <linux/version.h>
#include "include/usb_filter.h"
#include "core/list.h"

int device_filter(struct device *dev, const struct device_driver *drv)
{
	struct usb_device *udev = NULL;
	struct usb_interface *intf = NULL;

	if (!usb_filter_enabled)
		return 0;

	if (dev->type == pusb_device_type) {
		udev = to_usb_device(dev);
		if (device_check(udev)) {
			pr_info("usb_filter: Blocked USB device %04x:%04x\n",
				le16_to_cpu(udev->descriptor.idVendor),
				le16_to_cpu(udev->descriptor.idProduct));
			return 1;
		}
	} else if (dev->type == pusb_if_device_type) {
		intf = to_usb_interface(dev);
		udev = interface_to_usbdev(intf);
		if (device_check(udev)) {
			pr_info("usb_filter: Blocked USB interface %04x:%04x\n",
				le16_to_cpu(udev->descriptor.idVendor),
				le16_to_cpu(udev->descriptor.idProduct));
			return 1;
		}
	}
	return 0;
}

MODULE_LICENSE("GPL");
