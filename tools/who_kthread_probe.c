// Diagnostic: in which context does USB probe run, and what root does it see?
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/namei.h>
#include <linux/file.h>
#include <linux/dcache.h>
#include <linux/kthread.h>
#include <linux/sched/task.h>
#include <linux/pid.h>

static void probe(const char *tag)
{
	struct path root; char *buf = __getname();
	get_fs_root(current->fs, &root);
	pr_info("who: %-12s pid=%d comm=%-16s root=%s\n", tag, task_pid_nr(current), current->comm,
		buf ? d_path(&root, buf, PATH_MAX) : "?");
	if (buf) __putname(buf);
	path_put(&root);
}

static int kthread_fn(void *d) { probe("new-kthread"); return 0; }

static int __init who_init(void)
{
	struct task_struct *t;
	probe("module-init");
	t = get_pid_task(find_get_pid(2), PIDTYPE_PID);
	if (t) {
		struct path root; char *buf;
		task_lock(t);
		get_fs_root(t->fs, &root);
		task_unlock(t);
		buf = __getname();
		pr_info("who: %-12s pid=2 comm=%s root=%s\n", "kthreadd", t->comm,
			buf ? d_path(&root, buf, PATH_MAX) : "?");
		if (buf) __putname(buf);
		path_put(&root);
		put_task_struct(t);
	}
	kthread_run(kthread_fn, NULL, "who_kthread");
	return 0;
}
static void __exit who_exit(void) { }
module_init(who_init); module_exit(who_exit); MODULE_LICENSE("GPL");
