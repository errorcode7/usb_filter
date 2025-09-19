#include <linux/slab.h>
#include <linux/string.h>
#include <linux/kernel.h>
#include <linux/types.h>
#include "parse.h"

static int parse_vid_pid_string(const char *str, u16 *vid, u16 *pid)
{
	char *colon;
	char vid_str[8], pid_str[8];
	int ret;
	if (!str || !vid || !pid) return -EINVAL;
	colon = strchr(str, ':');
	if (!colon) return -EINVAL;
	if ((colon - str) >= sizeof(vid_str)) return -EINVAL;
	strncpy(vid_str, str, colon - str);
	vid_str[colon - str] = '\0';
	if (strlen(colon + 1) >= sizeof(pid_str)) return -EINVAL;
	strncpy(pid_str, colon + 1, sizeof(pid_str) - 1);
	pid_str[sizeof(pid_str) - 1] = '\0';
	ret = kstrtou16(vid_str, 16, vid);
	if (ret) return ret;
	ret = kstrtou16(pid_str, 16, pid);
	return ret;
}

int parse_blacklist_string(const char *str,
			int (*callback)(u16 vid, u16 pid, void *user_data),
			void *user_data)
{
	char *buffer, *p, *token;
	u16 vid, pid;
	int count = 0;
	int ret;
	if (!str || !callback) return -EINVAL;
	buffer = kmalloc(strlen(str) + 1, GFP_KERNEL);
	if (!buffer) return -ENOMEM;
	strcpy(buffer, str);
	p = buffer;
	while ((token = strsep(&p, ",")) != NULL) {
		while (*token == ' ' || *token == '\t') token++;
		if (*token == '\0') continue;
		ret = parse_vid_pid_string(token, &vid, &pid);
		if (ret == 0) {
			ret = callback(vid, pid, user_data);
			if (ret == 0) count++;
			else if (ret < 0) break;
		}
	}
	kfree(buffer);
	return count;
}
EXPORT_SYMBOL(parse_blacklist_string);
