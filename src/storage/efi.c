#include <linux/efi.h>
#include <linux/string.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include "../core/list.h"
#include "efi.h"

#define EFI_USB_FILTER_VAR_NAME L"UsbFilterBlacklist"

//static efi_guid_t usb_filter_vendor_guid = EFI_GLOBAL_VARIABLE_GUID;

/* 使用自定义 GUID，避免与全局命名空间策略冲突 */
static efi_guid_t usb_filter_vendor_guid =
	EFI_GUID(0x4f8a9f10, 0x2b6d, 0x4c0e, 0x91, 0x2f, 0x6a, 0x3d, 0xb1, 0x7c, 0x55, 0x9a);
#define MAX_BLACKLIST_SIZE 1024

/* 将 efi_status_t 解码为可读字符串，便于诊断（始终使用本地实现，避免外部符号） */
static const char *usb_filter_status_to_str(efi_status_t status)
{
	switch (status) {
	case EFI_SUCCESS: return "SUCCESS";
	case EFI_LOAD_ERROR: return "LOAD_ERROR";
	case EFI_INVALID_PARAMETER: return "INVALID_PARAMETER";
	case EFI_UNSUPPORTED: return "UNSUPPORTED";
	case EFI_BAD_BUFFER_SIZE: return "BAD_BUFFER_SIZE";
	case EFI_BUFFER_TOO_SMALL: return "BUFFER_TOO_SMALL";
	case EFI_NOT_READY: return "NOT_READY";
	case EFI_DEVICE_ERROR: return "DEVICE_ERROR";
	case EFI_WRITE_PROTECTED: return "WRITE_PROTECTED";
	case EFI_OUT_OF_RESOURCES: return "OUT_OF_RESOURCES";
	case EFI_NOT_FOUND: return "NOT_FOUND";
	case EFI_SECURITY_VIOLATION: return "SECURITY_VIOLATION";
	default: return "UNKNOWN";
	}
}

static int blacklist_add_device_callback(u16 vid, u16 pid, void *user_data)
{
	return blacklist_add_device(vid, pid);
}

extern int parse_blacklist_string(const char *str,
			int (*callback)(u16 vid, u16 pid, void *user_data),
			void *user_data);

int usb_filter_load_from_efi(void)
{
	efi_status_t status;
	char buffer[MAX_BLACKLIST_SIZE];
	unsigned long len = MAX_BLACKLIST_SIZE;
	int count;
	blacklist_clear_all();
	status = efi.get_variable(EFI_USB_FILTER_VAR_NAME, &usb_filter_vendor_guid,
				 NULL, &len, buffer);
	if (status != EFI_SUCCESS) {
		pr_info("usb_filter: No EFI variable found or empty (status=%ld %s)\n",
			status, usb_filter_status_to_str(status));
		return -ENOENT;
	}
	if (len >= MAX_BLACKLIST_SIZE)
		len = MAX_BLACKLIST_SIZE - 1;
	buffer[len] = '\0';
	pr_info("usb_filter: Loading blacklist from EFI: %s\n", buffer);
	count = parse_blacklist_string(buffer, blacklist_add_device_callback, NULL);
	pr_info("usb_filter: Loaded %d entries from EFI\n", count);
	return count;
}
EXPORT_SYMBOL(usb_filter_load_from_efi);

int usb_filter_save_to_efi(void)
{
	efi_status_t status;
	char buffer[MAX_BLACKLIST_SIZE];
	int len = blacklist_to_string(buffer, MAX_BLACKLIST_SIZE);
	if (len < 0) {
		pr_err("usb_filter: Failed to convert blacklist to string\n");
		return len;
	}
	/* 确保以 NUL 结尾，便于部分固件按字符串处理 */
	if (len >= MAX_BLACKLIST_SIZE)
		len = MAX_BLACKLIST_SIZE - 1;
	buffer[len] = '\0';
	/* Try to reuse existing attributes if the variable exists. */
	{
		u32 attrs = EFI_VARIABLE_NON_VOLATILE |
			    EFI_VARIABLE_BOOTSERVICE_ACCESS |
			    EFI_VARIABLE_RUNTIME_ACCESS;
		unsigned long existing_len = 0;
		efi_status_t st_probe;

		st_probe = efi.get_variable(EFI_USB_FILTER_VAR_NAME,
					&usb_filter_vendor_guid,
					&attrs, &existing_len, NULL);
		/* Log probe result for diagnostics. */
		pr_debug("usb_filter: probe get_variable status=%ld %s attrs=0x%x len=%lu\n",
			st_probe, usb_filter_status_to_str(st_probe), attrs, existing_len);
		/* If variable exists, firmware may update attrs. Reuse it. */
		status = efi.set_variable(EFI_USB_FILTER_VAR_NAME, &usb_filter_vendor_guid,
				      attrs, len + 1, buffer);
	}
	if (status == EFI_SUCCESS) {
		pr_info("usb_filter: Saved blacklist to EFI: %s\n", buffer);
		return 0;
	} else {
		pr_err("usb_filter: Failed to save to EFI, status: %ld %s (len=%d)\n",
			status, usb_filter_status_to_str(status), len);
		/* If INVALID_PARAMETER, try delete then recreate with default attrs */
		if (status == EFI_INVALID_PARAMETER) {
			u32 del_attrs = EFI_VARIABLE_NON_VOLATILE |
					 EFI_VARIABLE_BOOTSERVICE_ACCESS |
					 EFI_VARIABLE_RUNTIME_ACCESS;
			/* Delete by setting size 0 */
			( void ) efi.set_variable(EFI_USB_FILTER_VAR_NAME,
					&usb_filter_vendor_guid, del_attrs, 0, NULL);
			/* Retry with default attrs */
			status = efi.set_variable(EFI_USB_FILTER_VAR_NAME,
					&usb_filter_vendor_guid, del_attrs, len + 1, buffer);
			if (status == EFI_SUCCESS) {
				pr_info("usb_filter: Saved after recreate with default attrs\n");
				return 0;
			}
			pr_err("usb_filter: Retry save failed, status=%ld %s\n",
				status, usb_filter_status_to_str(status));
		}
		return -EIO;
	}
}
EXPORT_SYMBOL(usb_filter_save_to_efi);
