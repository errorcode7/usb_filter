#ifndef USB_FILTER_PARSE_H
#define USB_FILTER_PARSE_H

#include <linux/types.h>

int parse_blacklist_string(const char *str,
			int (*callback)(u16 vid, u16 pid, void *user_data),
			void *user_data);

#endif /* USB_FILTER_PARSE_H */
