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
#include<linux/ioctl.h>
#include <linux/etherdevice.h>
#include <linux/ethtool.h>
#include <linux/moduleparam.h>
#include <linux/rtnetlink.h>
#include <linux/net_tstamp.h>
#include <net/net_namespace.h>
#include <net/rtnetlink.h>
#include <linux/u64_stats_sync.h>
#include <linux/init.h>
#include "pfm.h"
#include "../pfm_ioctl/pfm_ioctl.h"

struct pfm_context *pfm_ctx = NULL;

static int pfm_add_website_filter(struct website_filter* filter)
{
	int ret = 0;
	if(!pfm_ctx || !pfm_ctx->init_done)
	{
		printk(KERN_ERR "Cannot add filter as PFM init is not done!\n");
		ret =  -EFAULT;
		goto init_not_done_fail;
	}

	if(!filter)
	{
		ret = -EFAULT;
		goto filter_null_fail;
	}


	printk(KERN_INFO "pfm_add_website_filter\n");
	if(pfm_ctx->website_filter_count == 0)
	{
		pfm_ctx->website_filters = filter;
		filter->next = NULL;
	}
	else
	{
		struct website_filter* iter  = pfm_ctx->website_filters;
		for(; iter->next != NULL; iter = iter->next)
		{
			if((iter->str_len == filter->str_len) && (strncmp(iter->website, filter->website, iter->str_len) == 0))
			{
				printk(KERN_ERR "Filter Already Present!!\n");
				ret = -EINVAL;
				goto filter_already_present;
			}
		}
		iter->next = filter;
		filter->next = NULL;
	}

	if(ret == 0)
	{
		pfm_ctx->website_filter_count++;
		printk(KERN_INFO "Succesfully installed website filter %s, website_filter_count: %d\n", filter->website, pfm_ctx->website_filter_count);
		goto pfm_filter_install_success;
	}

filter_already_present:
init_not_done_fail:
	kfree(filter->website);
	kfree(filter);
	filter = NULL;
filter_null_fail:
pfm_filter_install_success:
	return ret;
}

static int pfm_delete_website_filter(struct website_filter* filter)
{
	int ret = 0;
	if(!pfm_ctx || !pfm_ctx->init_done)
	{
		printk(KERN_ERR "Cannot delete filters as pfm init has not happened!!\n");
		ret = -EFAULT;
		goto init_not_done_fail;
	}

	if(pfm_ctx->website_filter_count == 0)
	{
		printk("No filters to delete!!\n");
		ret = -EFAULT;
		goto no_filters_fail;
	}

	printk(KERN_INFO "pfm_delete_website_filters()\n");

	struct website_filter *iter = pfm_ctx->website_filters, *prev_iter = NULL;
	for(; iter != NULL; iter=iter->next)
	{
		if((iter->str_len == filter->str_len) && (strncmp(iter->website, filter->website, iter->str_len)) == 0)
		{
			if(prev_iter)
			{
				prev_iter->next = iter->next;
			}
			else
			{
				pfm_ctx->website_filters = iter->next;
			}
			pfm_ctx->website_filter_count--;
			kfree(iter->website);
			kfree(iter);
			goto delete_filter_success;
		}
		prev_iter = iter;
	}

	ret = -EFAULT;
	printk(KERN_ERR "Did not find the filter %s\n", filter->website);

init_not_done_fail:
no_filters_fail:
delete_filter_success:
	kfree(filter->website);
	kfree(filter);
	filter = NULL;
	return ret;
}


static int pfm_display_website_filters(char* buf)
{
	int ret = 0;
	if(!pfm_ctx || !pfm_ctx->init_done)
	{
		printk(KERN_ERR "Cannot add filter as PFM init is not done!\n");
		ret =  -EFAULT;
		goto init_not_done_fail;
	}

	printk(KERN_INFO "pfm_display_website_filters()\n");

	struct website_filter* iter = pfm_ctx->website_filters;
	int available_size = PAGE_SIZE, offset = 0, num = 1, bytes_written = 0;
	for(; iter!=NULL && available_size >= 0 ; iter = iter->next)
	{
		printk(KERN_INFO "Available buffer: %d, offset: %d, website: %s\n", available_size, offset, iter->website);
		bytes_written = snprintf(buf + offset, available_size, "%d. %s\n", num, iter->website);
		if(bytes_written < 0)
		{
			printk(KERN_ERR "Error while writing into the input buffer!\n");
			ret = bytes_written;
			goto write_fail;
		}
		available_size -= bytes_written;
		offset += bytes_written;
		num++;
	}

	ret = offset;

init_not_done_fail:
write_fail:
	return ret;
}

static int pfm_reset_website_filters(void)
{
	int ret = 0;
	if(!pfm_ctx || !pfm_ctx->init_done)
	{
		printk(KERN_ERR "Cannot reset filters as PFM init is not done!!\n");
		ret = -EFAULT;
		goto init_not_done_fail;
	}

	printk(KERN_INFO "pfm_reset_website_filters()\n");

	struct website_filter *iter = pfm_ctx->website_filters, *next_iter = NULL;

	while(iter && pfm_ctx->website_filter_count)
	{
		next_iter = iter->next;
		kfree(iter->website);
		kfree(iter);
		iter = next_iter;
		pfm_ctx->website_filter_count--;
	}

	pfm_ctx->website_filters = NULL;
init_not_done_fail:
	return ret;
}

/* Functions and structures for devfs operations.
 * These ae invoked when read/write are done on devfs and procfs
 * entry of the module. */
static int pfm_open(struct inode* i, struct file *f)
{
	return 0;
}

static int pfm_close(struct inode* i, struct file* f)
{
	return 0;
}

static ssize_t pfm_read(struct file *f, char __user *buf, size_t len, loff_t *off)
{
	return 0;
}

static ssize_t pfm_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
{
	return len;
}

/* When userspace application sends a command (which is unique numbe) on this
 * module's devfs entry, this function is ionvoked. The arg is where, we can
 * read or write the data to userspace. To this, we use copy_from_user/copy_to_user
 * functions.*/
static long pfm_ioctl(struct file* file, unsigned int cmd, unsigned long arg)
{
	website_filter *web_filter;
	char* kstr;
	int ret = 0;
	switch(cmd) {
		case ADD_WEBSITE_FILTER:
			
			web_filter = kzalloc(sizeof(struct website_filter), GFP_KERNEL);
			if(!web_filter)
				return -ENOMEM;

			if(copy_from_user(web_filter, (void __user*)arg, sizeof(struct website_filter)) == 0)
			{
				printk(KERN_INFO  "Received a filter from user Application!!\n");
	
				kstr = kzalloc(web_filter->str_len+1, GFP_KERNEL);
				if(!kstr)
				{
					kfree(web_filter);
					return -ENOMEM;
				}

				if(copy_from_user(kstr, web_filter->website, web_filter->str_len) == 0)
				{
					web_filter->website = kstr;
					web_filter->next = NULL;
					ret = pfm_add_website_filter(web_filter);
				}
				else
				{
					kfree(web_filter);
					kfree(kstr);
					ret = -EFAULT;
				}
			}
			else
				ret = -EFAULT;
			break;
		case DELETE_WEBSITE_FILTER:

			web_filter = kzalloc(sizeof(struct website_filter), GFP_KERNEL);
			if(!web_filter)
				return -ENOMEM;
			if(copy_from_user(web_filter, (void __user*)arg, sizeof(struct website_filter)) == 0)
			{
				printk(KERN_INFO "Received a request for deleting a filter!!\n");

				kstr = kzalloc(web_filter->str_len+1, GFP_KERNEL);
				if(!kstr)
				{
					kfree(web_filter);
					return -ENOMEM;
				}

				if(copy_from_user(kstr, web_filter->website, web_filter->str_len) == 0)
				{
					web_filter->website = kstr;
					web_filter->next = NULL;
					ret = pfm_delete_website_filter(web_filter);
				}
				else
				{
					kfree(web_filter);
					kfree(kstr);
					ret = -EFAULT;
				}
			}
			else
				ret = -EFAULT;
			break;
		case RESET_WEBSITE_FILTERS:
			ret = pfm_reset_website_filters();
			break;
				       

		default:
			printk(KERN_ERR "Invalid Command sent via ioctl()\n");
			ret = -EFAULT;
			break;
	}
	return ret;
}
/* These are the file_operations struct, defining the
 * char device's file ops. This will be associated to a char device */
static struct file_operations pfm_ops = 
{
	.owner = THIS_MODULE,
	.open = pfm_open,
	.release = pfm_close,
	.read = pfm_read,
	.write = pfm_write,
	.unlocked_ioctl = pfm_ioctl,
};

/* functions and structures for sysfs operations */

/* When ever a device file in sysfs is invoked for reading, this function is invoked.*/
static ssize_t pfm_file_show(struct device* dev, struct device_attribute *attr, char *buf)
{
	 int ret = 0;
	 u32 fltr_enable = pfm_ctx->filter_enabled ? 1 : 0;
	 u32 init_done = pfm_ctx->init_done ? 1 : 0; 
	 if(strncmp(attr->attr.name, ENABLE_PFM_FILE, strlen(ENABLE_PFM_FILE)) == 0)
	  {
		  ret = sprintf(buf, "%s:  %d\n", attr->attr.name, fltr_enable);
		  printk(KERN_INFO "PFM Enabled: %d\n", fltr_enable);
	  }
	  else if(strncmp(attr->attr.name, INIT_PFM_FILE, strlen(INIT_PFM_FILE)) == 0)
	  {
		  ret = sprintf(buf,"%s: %d\n", attr->attr.name, init_done);
		  printk(KERN_INFO "PFM Init Done : %d\n", init_done);
	  }
	 else if(strncmp(attr->attr.name, DISPLAY_WEBSITE_FILTERS_FILE, strlen(DISPLAY_WEBSITE_FILTERS_FILE)) == 0)
	 {
		 ret = pfm_display_website_filters(buf);
		 if(ret < 0)
		 	printk(KERN_INFO "PFM Display Filters Done\n");
	 }
	  else
		  return -EINVAL;

	  return ret;
}

/* Whenever a device file in sysfs is invoked for write operations, this function is onvoked. */
static ssize_t pfm_file_store(struct device* dev, struct device_attribute *attr, const char *buf, size_t count)
{
	int ret;
	int reset = 0;
	u32 fltr_enable = 0;

	printk(KERN_INFO "Entered Write Mode for %s file!!\n", attr->attr.name);

	if(strncmp(attr->attr.name, ENABLE_PFM_FILE, strlen(ENABLE_PFM_FILE)) == 0)
	{
		ret = sscanf(buf, "%d", &(fltr_enable));
		pfm_ctx->filter_enabled = (fltr_enable==1);
		printk(KERN_INFO "PFM Enable got toggled!\n");
	}
	else if(strncmp(attr->attr.name, RESET_PFM_FILE, strlen(RESET_PFM_FILE)) == 0)
	{
		ret = sscanf(buf, "%d", &reset);
		if(reset)
		{
			ret = pfm_reset_website_filters();
			if(ret > 0)
				printk(KERN_INFO "Reset of the PFM Filters and Configurations was done!!\n");
		}
	}

	if(ret<0)
	{
		printk(KERN_ERR "Error while sysfs write for PFM!!\n");
		return EINVAL;
	}

	return count;
}
	  
/* These ae the attributes for the sysfs device filee. We have to define the WR permissions,
 * file name, show and stoe functions which should be invoked.*/
static struct device_attribute pfm_enable_file_attr = {
	.attr = {
	.name = ENABLE_PFM_FILE,
	.mode = 0664,
	},
	.show = pfm_file_show,
	.store = pfm_file_store,
};

static struct device_attribute pfm_init_file_attr = {
	.attr = {
	.name = INIT_PFM_FILE,
	.mode = 0664,
	},
	.show = pfm_file_show,
	.store = pfm_file_store,
};

static struct device_attribute pfm_reset_file_attr = {
	.attr = {
	.name = RESET_PFM_FILE,
	.mode = 0664,
	},
	.show = pfm_file_show,
	.store = pfm_file_store,
};

static struct device_attribute pfm_display_website_filters_file_attr = {
	.attr = {
		.name = DISPLAY_WEBSITE_FILTERS_FILE,
		.mode = 0664,
	},
	.show = pfm_file_show,
	.store = pfm_file_store,
};

/* Net device structures and Functions */
static void pfm_net_get_stats64(struct net_device *dev, struct rtnl_link_stats64 *stats)
{
	dev_lstats_read(dev, &stats->tx_packets, &stats->tx_bytes);
}

static netdev_tx_t pfm_xmit(struct sk_buff *skb, struct net_device *dev)
{
	dev_lstats_add(dev, skb->len);
	skb_tx_timestamp(skb);
	dev_kfree_skb(skb);

	return NETDEV_TX_OK;
}

static int pfm_netdev_init(struct net_device *dev)
{
	/* We are defining net_device stats with stats type as
	 * PCPU lightweight stats. This is used for virtual 
	 * interfaces */
	dev->pcpu_stat_type = NETDEV_PCPU_STAT_LSTATS;

	/* Assigns unique lockdep classes to netdev's internal locks. */
	netdev_lockdep_set_classes(dev);
	return 0;
}

static int pfm_change_carrier(struct net_device *dev, bool new_carrier)
{
	if (new_carrier)
		netif_carrier_on(dev);
	else
		netif_carrier_off(dev);
	return 0;
}
/* net_device_ops defines how that device behaves once running.*/
static const struct net_device_ops pfm_netdev_ops = 
{
	.ndo_init = pfm_netdev_init,
	.ndo_start_xmit = pfm_xmit,
	/* Use the eth's function directly */
	.ndo_validate_addr = eth_validate_addr,
	.ndo_set_mac_address = eth_mac_addr,
	.ndo_get_stats64 = pfm_net_get_stats64,
	.ndo_change_carrier = pfm_change_carrier,
};

/* To get stats fom ethtool */
static const struct ethtool_ops pfm_ethtool_ops = {
	.get_ts_info		= ethtool_op_get_ts_info,
};

static void pfm_netlink_setup(struct net_device *dev)
{
	ether_setup(dev);
	/* Initialize the device structure. */
	dev->netdev_ops = &pfm_netdev_ops;
	dev->ethtool_ops = &pfm_ethtool_ops;
//	dev->needs_free_netdev = true;
//	dev->request_ops_lock = true;
	/* Fill in device structure with ethernet-generic values. */
	dev->flags |= IFF_NOARP;
	dev->flags &= ~IFF_MULTICAST;
	dev->priv_flags |= IFF_LIVE_ADDR_CHANGE | IFF_NO_QUEUE;
//	dev->lltx = true;
	dev->features	|= NETIF_F_SG | NETIF_F_FRAGLIST;
	dev->features	|= NETIF_F_GSO_SOFTWARE;
	dev->features	|= NETIF_F_HW_CSUM | NETIF_F_HIGHDMA;
	dev->features	|= NETIF_F_GSO_ENCAP_ALL;
	dev->hw_features |= dev->features;
	dev->hw_enc_features |= dev->features;
	eth_hw_addr_random(dev);
	dev->min_mtu = 0;
	dev->max_mtu = 0;
}

static int pfm_netlink_validate(struct nlattr *tb[], struct nlattr *data[],
			  struct netlink_ext_ack *extack)
{
	if (tb[IFLA_ADDRESS]) {
		if (nla_len(tb[IFLA_ADDRESS]) != ETH_ALEN)
			return -EINVAL;
		if (!is_valid_ether_addr(nla_data(tb[IFLA_ADDRESS])))
			return -EADDRNOTAVAIL;
	}
	return 0;
}
static struct rtnl_link_ops pfm_link_ops __read_mostly = {
	.kind		= DRIVER_NAME,
	.setup		= pfm_netlink_setup,
	.validate	= pfm_netlink_validate,
};

static int __init pfm_init(void) /* Constructor */
{
	int ret = 0;
	/* kzalloc will allocate the kernel memory and init it to 0 */
	pfm_ctx = kzalloc(sizeof(struct pfm_context), GFP_KERNEL);
	struct device *dev_ret;

	if(!pfm_ctx)
	{
		ret =  -ENOMEM;
		goto ctx_alloc_fail;
	}
	

	/* Dynamically allocating available device number <major, minor>
	 * to our driver. Post this, we can see entry in dev node for our
	 * driver with pfm name*/
	if((ret = alloc_chrdev_region(&(pfm_ctx->dev_num), 0, 1, "pfm")) < 0)
	{
		printk(KERN_ERR "Allocation of device number has failed!!\n");
		goto driver_num_fail;
	}

	printk(KERN_INFO "PFM: Device number allocated is <%d, %d> !!\n", MAJOR(pfm_ctx->dev_num), MINOR(pfm_ctx->dev_num));

	/* In the newer version of the kernel, the dev node for the driver is not 
	 * created by the kernel itself, but expectation is that the userspace do this.
	 * There is a daemon called udev in userspace, which automatically creates a
	 * new dev node when entry is created under /sys/class. Now, we will create a 
	 * new class and add our driver under there.*/

	if (IS_ERR(pfm_ctx->cl = class_create(CLASS_NAME)))
    	{
		printk(KERN_ERR "Creation of class virtdrvr has Failed !!\n");
        	ret =  PTR_ERR(pfm_ctx->cl);
		goto class_create_fail;
    	}

	/*Add the device to the class created. By adding the device to class, a new 
	 * diectoy is ceated in class. */
    	if (IS_ERR(dev_ret = device_create(pfm_ctx->cl, NULL, pfm_ctx->dev_num, NULL, "pfm")))
    	{
		printk(KERN_ERR "Creation of entry pfm under virtdrvr has failed!!\n");
        	ret =  PTR_ERR(dev_ret);
		goto class_dev_assoc_fail;
    	}
	pfm_ctx->device = dev_ret;

	/* Associate the pfm_ops which will be used for devfs ops and procfs ops
	 * to the device cdev ceate. The main objective of the device struct is
	 * fo the char file ops.*/
	cdev_init(&(pfm_ctx->dev), &pfm_ops);
	if((ret = cdev_add(&(pfm_ctx->dev), pfm_ctx->dev_num, 1)) < 0)
	{
		printk(KERN_ERR "Association of cdev and dev_num has failed!!\n");
		ret = ret;
		goto cdev_create_fail;
	}

	/* Add the files to the /sys/class/<class_name>/<device_name>.
	 * These files ae used for device configuations and filter displays.
	 * As these files are present in the sysfs, these files handling is done
	 * by using store and show functions. */
	ret = device_create_file(pfm_ctx->device, &pfm_enable_file_attr);

	if(ret < 0)
	{
		printk(KERN_ERR "PFM Files association with sysfs has failed!!\n");
		goto sysfs_file_create_fail;
	}

	ret = device_create_file(pfm_ctx->device, &pfm_reset_file_attr);

	if(ret < 0)
	{

		device_remove_file(pfm_ctx->device, &pfm_enable_file_attr);
		printk(KERN_ERR "PFM Files association with sysfs has failed!!\n");
		goto sysfs_file_create_fail;
	}

	ret = device_create_file(pfm_ctx->device, &pfm_init_file_attr);

	if(ret < 0)
	{
		device_remove_file(pfm_ctx->device, &pfm_enable_file_attr);
		device_remove_file(pfm_ctx->device, &pfm_reset_file_attr);
		printk(KERN_ERR "PFM FIles association with sysfs has failed!!\n");
		goto sysfs_file_create_fail;
	}

	ret = device_create_file(pfm_ctx->device, &pfm_display_website_filters_file_attr);

	if(ret < 0)
	{
		device_remove_file(pfm_ctx->device, &pfm_enable_file_attr);
		device_remove_file(pfm_ctx->device, &pfm_init_file_attr);
		device_remove_file(pfm_ctx->device, &pfm_reset_file_attr);
		printk(KERN_ERR "PFM FIles association with sysfs has failed!!\n");
		goto sysfs_file_create_fail;
	}

	/* Do net dev related inits. */
	
	ret = rtnl_link_register(&pfm_link_ops);
	if(ret < 0)
	{
		printk(KERN_ERR "PFM: rtnl link ops registration failed!!\n");
		goto rtnl_reg_link_fail;
	}

	rtnl_lock();

	/*The net_dev is needed for packet related fops. */
	pfm_ctx->net_dev = alloc_netdev(0, "pfm%d", NET_NAME_ENUM, pfm_netlink_setup);

	if(!pfm_ctx->net_dev)
	{
		ret = -ENOMEM;
		goto net_dev_create_fail;
	}

	pfm_ctx->net_dev->rtnl_link_ops = &pfm_link_ops;
	ret = register_netdevice(pfm_ctx->net_dev);
	if(ret < 0)
	{
		printk(KERN_ERR "PFM: register net dev failed!!\n");
		goto register_netdev_fail;
	}
	rtnl_unlock();

	pfm_ctx->init_done = true;
	
	if(!ret)
	{
		printk(KERN_INFO "Virtual Network Driver: Packet Filter Module is loaded!!\n");
		goto pfm_init_success;
	}

net_dev_create_fail:
	rtnl_link_unregister(&pfm_link_ops);
register_netdev_fail:
	free_netdev(pfm_ctx->net_dev);
rtnl_reg_link_fail:
	device_remove_file(pfm_ctx->device, &pfm_enable_file_attr);
	device_remove_file(pfm_ctx->device, &pfm_init_file_attr);
	device_remove_file(pfm_ctx->device, &pfm_reset_file_attr);
	device_remove_file(pfm_ctx->device, &pfm_display_website_filters_file_attr);
sysfs_file_create_fail:
	cdev_del(&(pfm_ctx->dev));
cdev_create_fail:
	device_destroy(pfm_ctx->cl, pfm_ctx->dev_num);
class_dev_assoc_fail:	
       	class_destroy(pfm_ctx->cl);
class_create_fail:
        unregister_chrdev_region(pfm_ctx->dev_num, 1);
driver_num_fail:
	kfree(pfm_ctx);
ctx_alloc_fail:
pfm_init_success:
	return ret;
}

static void __exit pfm_exit(void) /* Destructor */
{
	rtnl_link_unregister(&pfm_link_ops);
	free_netdev(pfm_ctx->net_dev);
	device_remove_file(pfm_ctx->device, &pfm_enable_file_attr);
	device_remove_file(pfm_ctx->device, &pfm_init_file_attr);
	device_remove_file(pfm_ctx->device, &pfm_reset_file_attr);
	device_remove_file(pfm_ctx->device, &pfm_display_website_filters_file_attr);
	cdev_del(&(pfm_ctx->dev));
	device_destroy(pfm_ctx->cl, pfm_ctx->dev_num);
	class_destroy(pfm_ctx->cl);
	/* Deallocate the driver's device number and entries in dev node*/
	unregister_chrdev_region(pfm_ctx->dev_num, 1);
	kfree(pfm_ctx);
	printk(KERN_INFO "Virtual Network Driver: Packet Filter Module is now unloaded!!\n");
}

module_init(pfm_init);
module_exit(pfm_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Venkata Venu Gopal Bandhakavi <bandakavig@gmail.com>");
MODULE_DESCRIPTION("Module for Packet Filtering and dropping the packets based on filters installed.");
