#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/usb.h>
#include <linux/kallsyms.h>
#include <linux/device.h>
#include <linux/kprobes.h>
#include <linux/ctype.h>
#include <linux/version.h>
#include "include/usb_filter.h"
#include "include/pt_regs_compat.h"
#include "parse/parse.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("usb filter");
MODULE_DESCRIPTION("USB bus match hook module with UEFI blacklist support");

// Forward declarations
int device_filter(struct device *dev, const struct device_driver *drv);

// Forward declaration for string parsing function from hook.c
extern int parse_blacklist_string(const char *str, 
				 int (*callback)(u16 vid, u16 pid, void *user_data),
				 void *user_data);

// Kernel version compatibility
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6,16,0)
// Newer kernels use const struct device_driver *
typedef int (*MatchFunc)(struct device *dev, const struct device_driver *drv);
#else
// Older kernels use struct device_driver *
typedef int (*MatchFunc)(struct device *dev, struct device_driver *drv);
#endif

// Original match function pointer
static MatchFunc usb_device_match_orig;

// Pointers to types we need for identification
struct bus_type *pusb_bus_type = NULL;
struct device_type *pusb_device_type = NULL;
struct device_type *pusb_if_device_type = NULL;
EXPORT_SYMBOL(pusb_bus_type);
EXPORT_SYMBOL(pusb_device_type);
EXPORT_SYMBOL(pusb_if_device_type);

// filter enabled flag (exposed)
bool usb_filter_enabled = true;
EXPORT_SYMBOL(usb_filter_enabled);

// Resolved kallsyms_lookup_name pointer via kprobe
static unsigned long (*kallsyms_lookup_name_ptr)(const char *name);

// Kprobe for usb_device_match
static struct kprobe usb_match_kp = {
    .symbol_name = "usb_device_match",
};

// Store device and driver for post_handler
static struct device *current_dev = NULL;
static struct device_driver *current_drv = NULL;

// Module parameter: comma-separated VID:PID pairs in hex
static char *blacklist;
module_param(blacklist, charp, 0644);
MODULE_PARM_DESC(blacklist, "Comma-separated hex VID:PID entries to block, e.g. 0781:5591,0a12:0001");

// Module parameter: enable UEFI persistence
static bool use_efi = true;
module_param(use_efi, bool, 0644);
MODULE_PARM_DESC(use_efi, "Enable UEFI variable persistence (default: true)");

static int resolve_kallsyms_lookup_name(void)
{
	int ret;
	struct kprobe kp = {
		.symbol_name = "kallsyms_lookup_name",
	};

	ret = register_kprobe(&kp);
	if (ret < 0) {
		pr_err("usb_filter: register_kprobe failed: %d\n", ret);
		return ret;
	}
	kallsyms_lookup_name_ptr = (void *)kp.addr;
	unregister_kprobe(&kp);

	if (!kallsyms_lookup_name_ptr) {
		pr_err("usb_filter: failed to resolve kallsyms_lookup_name address\n");
		return -EINVAL;
	}
	return 0;
}

/**
 * 回调函数：将解析出的 VID:PID 添加到黑名单
 * @param vid: 厂商ID
 * @param pid: 产品ID
 * @param user_data: 用户数据（未使用）
 * @return: 0 成功，负数表示错误
 */
static int add_to_blacklist_callback(u16 vid, u16 pid, void *user_data)
{
	return usb_filter_blacklist_add(vid, pid);
}

/**
 * 应用模块参数中的黑名单字符串
 * @param param: 逗号分隔的 VID:PID 字符串
 * @return: 成功添加的条目数量
 */
static int apply_blacklist_param(const char *param)
{
	int count;
	
	if (!param || !*param)
		return 0;
	
	// 使用字符串解析层处理参数
	count = parse_blacklist_string(param, add_to_blacklist_callback, NULL);
	
	if (count >= 0) {
		pr_info("usb_filter: Applied %d entries from module parameter\n", count);
	} else {
		pr_err("usb_filter: Failed to parse module parameter: %d\n", count);
	}
	
	return count;
}

// Kprobe pre_handler - store parameters for post_handler
static int usb_match_pre_handler(struct kprobe *p, struct pt_regs *regs)
{
    // 使用 PT_REGS 宏获取参数，自动处理不同架构
    current_dev = (struct device *)PT_REGS_PARM1(regs);
    current_drv = (struct device_driver *)PT_REGS_PARM2(regs);
    
    // 添加调试信息确认kprobe被调用
    if (current_dev && current_drv) {
        pr_info("usb_filter: usb_match_pre_handler called - dev=%p drv=%p\n", 
                current_dev, current_drv);
    }
    
    return 0; // Continue with original function
}

// Kprobe post_handler - modify return value if needed
static void usb_match_post_handler(struct kprobe *p, struct pt_regs *regs, unsigned long flags)
{
    int original_ret;
    
    // Get the original return value
    original_ret = (int)PT_REGS_RET(regs);
    
    // 添加调试信息确认post_handler被调用
    pr_info("usb_filter: usb_match_post_handler called - original_ret=%d\n", original_ret);
    
    // Check if filtering is enabled and we should block this device
    if (usb_filter_enabled && current_dev && current_drv) {
        pr_info("usb_filter: Checking device filter - dev=%p drv=%p\n", current_dev, current_drv);
        if (device_filter(current_dev, (const struct device_driver *)current_drv)) {
            // Block this device by setting return value to 0
            PT_REGS_SET_RET(regs, 0);
            pr_info("usb_filter: Blocked device match (original ret: %d -> 0)\n", original_ret);
        } else {
            pr_info("usb_filter: Device allowed (original ret: %d)\n", original_ret);
        }
    } else {
        pr_info("usb_filter: Filter disabled or no device/driver stored\n");
    }
    
    // Clear stored pointers
    current_dev = NULL;
    current_drv = NULL;
}

static int _init_hook(void)
{
	int ret;
	ret = resolve_kallsyms_lookup_name();
	if (ret) return ret;
	pusb_bus_type = (struct bus_type *)kallsyms_lookup_name_ptr("usb_bus_type");
	pusb_device_type = (struct device_type *)kallsyms_lookup_name_ptr("usb_device_type");
	pusb_if_device_type = (struct device_type *)kallsyms_lookup_name_ptr("usb_if_device_type");
	if (!pusb_bus_type || !pusb_device_type || !pusb_if_device_type) {
		pr_err("usb_filter: failed to lookup symbols. bus=%p dev_type=%p if_type=%p\n",
		       pusb_bus_type, pusb_device_type, pusb_if_device_type);
		return -EINVAL;
	}
	
	// Get the original usb_device_match function
	usb_device_match_orig = (MatchFunc)kallsyms_lookup_name_ptr("usb_device_match");
	if (!usb_device_match_orig) {
		pr_err("usb_filter: failed to lookup usb_device_match\n");
		return -EINVAL;
	}
	
	pr_info("usb_filter: Original usb_device_match function: %px\n", (void *)usb_device_match_orig);
	
	// Register kprobe to intercept usb_device_match calls
	usb_match_kp.pre_handler = usb_match_pre_handler;
	usb_match_kp.post_handler = usb_match_post_handler;
	ret = register_kprobe(&usb_match_kp);
	if (ret < 0) {
		pr_err("usb_filter: Failed to register usb_device_match kprobe: %d\n", ret);
		return ret;
	}
	
	pr_info("usb_filter: Kprobe installed successfully\n");
	
	pr_info("usb_filter: Initializing blacklist...\n");
	if (use_efi) {
		ret = usb_filter_load_from_efi();
		if (ret >= 0) pr_info("usb_filter: Loaded %d entries from UEFI\n", ret);
		else if (ret == -ENOENT) pr_info("usb_filter: No UEFI blacklist found, using module parameter\n");
		else pr_warn("usb_filter: Failed to load from UEFI (%d), using module parameter\n", ret);
	}
	if (!use_efi || ret < 0) {
		if (blacklist && *blacklist) apply_blacklist_param(blacklist);
	}
	pr_info("usb_filter: Blacklist initialized with %d entries\n", usb_filter_blacklist_count());
	// sysfs
	ret = usb_filter_sysfs_init();
	if (ret) pr_warn("usb_filter: sysfs init failed: %d\n", ret);
	pr_info("usb_filter: Hook installed successfully\n");
	return 0;
}

static void _exit_hook(void)
{
	// Unregister kprobe
	unregister_kprobe(&usb_match_kp);
	pr_info("usb_filter: Kprobe removed\n");
	
	usb_filter_sysfs_exit();
	if (use_efi) {
		int ret = usb_filter_save_to_efi();
		if (ret == 0) pr_info("usb_filter: Blacklist saved to UEFI\n");
		else pr_warn("usb_filter: Failed to save blacklist to UEFI (%d)\n", ret);
	}
	usb_filter_blacklist_clear();
}

static int __init driver_manager_init(void)
{
	pr_debug("driver_manager init\n");
	return _init_hook();
}

static void __exit driver_manager_exit(void)
{
	pr_debug("driver_manager exit\n");
	_exit_hook();
}

module_init(driver_manager_init);
module_exit(driver_manager_exit); 