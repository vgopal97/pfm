#ifndef PFM_H
#define PFM_H
#include <linux/module.h>
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <linux/kdev_t.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/netdevice.h>

#define CLASS_NAME "pfm"
#define DRIVER_NAME CLASS_NAME
#define ENABLE_PFM_FILE "enable"
#define RESET_PFM_FILE "reset"
#define INIT_PFM_FILE  "init_done"
#define DISPLAY_WEBSITE_FILTERS_FILE "display_website_filters"
typedef struct pfm_context
{
	dev_t dev_num; /* Stores the driver's <major ID, minor ID> */
	struct cdev dev; /* It is the crucial structure for a character driver. Holding all the structs for 
			    file operations and driver's lifecycle. */
	struct class *cl; /* It is used for creating custom class in sysfs */
	struct device* device; /* It is the device struct which will be used fo file ops
				  and associting the device to sysfs class.*/
	struct net_device *net_dev; /* It is similar to the device stuct but for networking
				       purposes such as packet stats, packet tx etc. */
	struct website_filter* website_filters;
	struct text_filter* text_filters;
	u32 website_filter_count;
	u32 text_filter_count;
	bool  filter_enabled;
	bool init_done;
	u32 num_fltrs_installed;
}pfm_context;
#endif
