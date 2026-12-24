// Diagnostic: open the firmware the way aic8800_fdrv does (filp_open in a
// kernel thread, ~4.4s after boot, right when the USB probe runs), plus in
// the loading process, and report which fails and why.
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/namei.h>
#include <linux/file.h>
#include <linux/dcache.h>
#include <linux/kthread.h>
#include <linux/delay.h>

static void open_one(const char *path)
{
	struct file *f = filp_open(path, O_RDONLY, 0);

	if (IS_ERR(f))
		pr_info("probe_fw: open %-58s -> %pe   [%d:%s]\n", path, f, task_pid_nr(current), current->comm);
	else
		pr_info("probe_fw: open %-58s -> OK size=%lld   [%d:%s]\n", path,
			(long long)i_size_read(file_inode(f)), task_pid_nr(current), current->comm);
	if (!IS_ERR(f))
		filp_close(f, NULL);
}

static const char * const paths[] = {
	"/lib/firmware/aic8800DC/fmacfw_patch_8800dc_u02.bin",
	"/usr/lib/firmware/aic8800DC/fmacfw_patch_8800dc_u02.bin",
	"/lib/firmware/aic8800DC",
	"/lib/firmware",
	"/lib",
	"/etc/modules-load.d/aic8800.conf",
};

static int kthread_fn(void *unused)
{
	int i;
	for (i = 0; i < 2; i++) {
		msleep(i ? 2000 : 1600);   /* ~4.4s and ~6.4s after boot, like the probe */
		for (int j = 0; j < ARRAY_SIZE(paths); j++)
			open_one(paths[j]);
	}
	return 0;
}

static int __init probe_fw_init(void)
{
	struct path root;
	char *buf = __getname();

	get_fs_root(current->fs, &root);
	if (buf) {
		pr_info("probe_fw: pid=%d comm=%s root=%s\n", task_pid_nr(current), current->comm,
			d_path(&root, buf, PATH_MAX));
		__putname(buf);
	}
	path_put(&root);
	for (int i = 0; i < ARRAY_SIZE(paths); i++)
		open_one(paths[i]);
	kthread_run(kthread_fn, NULL, "probe_fw_kthread");
	return 0;
}

static void __exit probe_fw_exit(void) { }
module_init(probe_fw_init);
module_exit(probe_fw_exit);
MODULE_LICENSE("GPL");
