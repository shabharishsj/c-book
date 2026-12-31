#include <linux/fs.h>
#include <linux/ioctl.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

#define CUPS_FILL _IOW('c', 1, int)

static DEFINE_MUTEX(lock);
static int cups = 2;

static ssize_t cups_read(struct file *file, char __user *buffer, size_t size, loff_t *place)
{
	char text[20];
	int length;

	mutex_lock(&lock);
	length = scnprintf(text, sizeof(text), "%d cups\n", cups);
	mutex_unlock(&lock);
	return simple_read_from_buffer(buffer, size, place, text, length);
}

static ssize_t cups_write(struct file *file, const char __user *data, size_t size, loff_t *place)
{
	int result;
	int wanted;

	result = kstrtoint_from_user(data, size, 10, &wanted);
	if (result != 0)
		return result;
	if (wanted < 1)
		return -EINVAL;
	mutex_lock(&lock);
	if (wanted > cups)
		result = -ENOSPC;
	else
		cups -= wanted;
	mutex_unlock(&lock);
	return result != 0 ? result : size;
}

static long cups_ioctl(struct file *file, unsigned int request, unsigned long argument)
{
	int more;

	if (request != CUPS_FILL)
		return -ENOTTY;
	if (copy_from_user(&more, (int __user *)argument, sizeof(more)) != 0)
		return -EFAULT;
	if (more < 1 || more > 100)
		return -EINVAL;
	mutex_lock(&lock);
	cups += more;
	mutex_unlock(&lock);
	return 0;
}

static const struct file_operations cups_operations = {
	.owner = THIS_MODULE,
	.read = cups_read,
	.write = cups_write,
	.unlocked_ioctl = cups_ioctl,
};

static struct miscdevice cups_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "cups",
	.fops = &cups_operations,
	.mode = 0666,
};

module_misc_device(cups_device);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("A coffee pot that is read like a file");
