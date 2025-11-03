#include <linux/module.h>
#define INCLUDE_VERMAGIC
#include <linux/build-salt.h>
#include <linux/elfnote-lto.h>
#include <linux/export-internal.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

#ifdef CONFIG_UNWINDER_ORC
#include <asm/orc_header.h>
ORC_HEADER;
#endif

BUILD_SALT;
BUILD_LTO_INFO;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x122c3a7e, "_printk" },
	{ 0x37a0cba, "kfree" },
	{ 0x4c55b8a2, "rtnl_link_unregister" },
	{ 0x7e7f6a96, "free_netdev" },
	{ 0x2514b45e, "device_remove_file" },
	{ 0xa4afd25e, "cdev_del" },
	{ 0xb86bb5ac, "device_destroy" },
	{ 0xa4e5832c, "class_destroy" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0x7153a07f, "netif_carrier_on" },
	{ 0xb19a7cc2, "netif_carrier_off" },
	{ 0xf30f8264, "dev_lstats_read" },
	{ 0x5a921311, "strncmp" },
	{ 0xbcab6ee6, "sscanf" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x656e4a6e, "snprintf" },
	{ 0x3c3ff9fd, "sprintf" },
	{ 0xf5a007d0, "ether_setup" },
	{ 0x41ed3709, "get_random_bytes" },
	{ 0x16a53d28, "dev_addr_mod" },
	{ 0xa65c6def, "alt_cb_patch_nops" },
	{ 0xebee4b6b, "skb_clone_tx_timestamp" },
	{ 0x2c2bf3b4, "consume_skb" },
	{ 0xe2bab1dd, "skb_tstamp_tx" },
	{ 0x42b07433, "kmalloc_caches" },
	{ 0x1c43a8f, "kmalloc_trace" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x3fa498ad, "class_create" },
	{ 0xfbe72bcf, "device_create" },
	{ 0xe78e8907, "cdev_init" },
	{ 0x39f012c6, "cdev_add" },
	{ 0x741a85f2, "device_create_file" },
	{ 0xe3493acc, "rtnl_link_register" },
	{ 0xc7a4fbed, "rtnl_lock" },
	{ 0xc3c2e31c, "alloc_netdev_mqs" },
	{ 0x874c8229, "register_netdevice" },
	{ 0x6e720ff2, "rtnl_unlock" },
	{ 0x12a4e128, "__arch_copy_from_user" },
	{ 0xeb233a45, "__kmalloc" },
	{ 0xdcb764ad, "memset" },
	{ 0x3b166a50, "eth_mac_addr" },
	{ 0xa2eefe17, "eth_validate_addr" },
	{ 0x90006b0, "ethtool_op_get_ts_info" },
	{ 0x67a35d9, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "D88A342249CB0C73690354A");
