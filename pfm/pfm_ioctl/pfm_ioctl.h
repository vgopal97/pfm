#ifndef PFM_IOCTL_H
#define PFM_IOCTL_H

#include <linux/module.h>
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/ioctl.h>

#define PFM_MAGIC 'p'
#define PFM_DEV "/dev/pfm"

typedef struct website_filter {
	char* website;
	size_t str_len;
	struct website_filter* next;
}website_filter;

typedef struct text_filter {
	char* text;
	size_t str_len;
	struct text_filter* next;
}text_filter;

enum pfm_ioctl_commands{
ADD_WEBSITE_FILTER = _IOW(PFM_MAGIC, 1, struct website_filter),
DELETE_WEBSITE_FILTER = _IOW(PFM_MAGIC, 2, struct website_filter),
RESET_WEBSITE_FILTERS = _IOW(PFM_MAGIC, 3, int),
MAX_PFM_IOCTL_COMMANDS,
};
#endif
