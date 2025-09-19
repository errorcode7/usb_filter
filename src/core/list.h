#ifndef USB_FILTER_LIST_H
#define USB_FILTER_LIST_H

#include <linux/types.h>
#include <linux/usb.h>

int blacklist_add_device(u16 vid, u16 pid);
int blacklist_remove_device(u16 vid, u16 pid);
void blacklist_clear_all(void);
int blacklist_get_count(void);
int blacklist_to_string(char *buffer, size_t size);
int device_check(struct usb_device *udev);

#endif /* USB_FILTER_LIST_H */
