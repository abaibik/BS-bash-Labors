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

#ifdef CONFIG_MITIGATION_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x8c8569cb, "kstrtoint" },
	{ 0x122c3a7e, "_printk" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x1b76994, "single_open" },
	{ 0xbbe44e86, "seq_printf" },
	{ 0xba8fbd64, "_raw_spin_lock" },
	{ 0x87a21cb3, "__ubsan_handle_out_of_bounds" },
	{ 0xb5b54b34, "_raw_spin_unlock" },
	{ 0xe2d5255a, "strcmp" },
	{ 0xdcb764ad, "memset" },
	{ 0xa9df53d, "for_each_kernel_tracepoint" },
	{ 0x5b50af89, "tracepoint_probe_register" },
	{ 0xc983fe3, "proc_create" },
	{ 0xb980dc42, "tracepoint_probe_unregister" },
	{ 0xdb2289e5, "tracepoint_srcu" },
	{ 0x45fa3f11, "synchronize_srcu" },
	{ 0x6091797f, "synchronize_rcu" },
	{ 0xbd49673f, "proc_remove" },
	{ 0x7da992cc, "seq_read" },
	{ 0x64d9503, "seq_lseek" },
	{ 0xa79f531b, "single_release" },
	{ 0x10e04fe4, "param_get_int" },
	{ 0x3958da9c, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "6F8972AA3D65F95787F4AB7");
