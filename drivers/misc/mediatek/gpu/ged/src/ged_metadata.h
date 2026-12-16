/* SPDX-License-Identifier: GPL-2.0 */
/* SHIFT6m GED gralloc_extra ABI, shared by native and compat dispatch. */
#include <linux/anon_inodes.h>
#include <linux/file.h>
#include <linux/mutex.h>

#define GE_REGIONS 64
#define GE_MAX_BYTES (16 * 1024)

struct ge_buffer {
	struct mutex lock;
	u64 id;
	u32 count;
	u32 bytes[GE_REGIONS];
	u32 *region[GE_REGIONS];
};

static int ge_release(struct inode *inode, struct file *file)
{
	struct ge_buffer *b = file->private_data;
	u32 i;

	for (i = 0; i < b->count; i++)
		kfree(b->region[i]);
	kfree(b);
	return 0;
}

static const struct file_operations ge_ops = {
	.owner = THIS_MODULE,
	.release = ge_release,
};

static long ge_dispatch(GED_BRIDGE_PACKAGE *p, unsigned int cmd)
{
	static atomic64_t serial = ATOMIC64_INIT(0);
	struct ge_buffer *b;
	struct file *file = NULL;
	u32 *in, *out, *data, i, words, offset, count;
	int ni = p->i32InBufferSize, no = p->i32OutBufferSize;
	int fd = -1;
	long rc = -EINVAL;

	if (ni < 4 || no < 4 || ni > GE_MAX_BYTES + 16 ||
	    no > GE_MAX_BYTES + 16 || (ni | no) & 3)
		return -EINVAL;
	in = memdup_user(p->pvParamIn, ni);
	if (IS_ERR(in))
		return PTR_ERR(in);
	out = kzalloc(no, GFP_KERNEL);
	if (!out) {
		kfree(in);
		return -ENOMEM;
	}
	if (cmd == 100) {
		if (!in[0] || in[0] > GE_REGIONS || ni / 4 <= in[0] || no < 8)
			goto done;
		for (i = 1; i <= in[0]; i++)
			if (in[i] > GE_MAX_BYTES)
				goto done;
		b = kzalloc(sizeof(*b), GFP_KERNEL);
		if (!b) {
			rc = -ENOMEM;
			goto done;
		}
		mutex_init(&b->lock);
		b->count = in[0];
		b->id = atomic64_inc_return(&serial);
		memcpy(b->bytes, in + 1, b->count * sizeof(u32));
		file = anon_inode_getfile("gralloc_extra", &ge_ops, b, O_RDWR);
		if (IS_ERR(file)) {
			rc = PTR_ERR(file);
			file = NULL;
			kfree(b);
			goto done;
		}
		fd = get_unused_fd_flags(O_CLOEXEC);
		if (fd < 0) {
			rc = fd;
			goto done;
		}
		out[0] = fd;
	} else {
		file = fget(in[0]);
		if (!file || file->f_op != &ge_ops)
			goto done;
		b = file->private_data;
		if (cmd == 105) {
			if (no < 12)
				goto done;
			memcpy(out, &b->id, sizeof(b->id));
			goto send;
		}
		if (ni < 16 || in[1] >= b->count)
			goto done;
		i = in[1];
		words = b->bytes[i] / 4;
		offset = in[2];
		count = in[3];
		if (offset > words || count > words - offset ||
		    (cmd == 101 && count > no / 4 - 1) ||
		    (cmd == 102 && count > ni / 4 - 4))
			goto done;
		mutex_lock(&b->lock);
		data = b->region[i];
		if (cmd == 102) {
			if (!data)
				data = b->region[i] = kzalloc(b->bytes[i], GFP_KERNEL);
			if (!data) {
				mutex_unlock(&b->lock);
				rc = -ENOMEM;
				goto done;
			}
			memcpy(data + offset, in + 4, count * 4);
		} else if (data) {
			memcpy(out + 1, data + offset, count * 4);
		}
		mutex_unlock(&b->lock);
	}
send:
	rc = copy_to_user(p->pvParamOut, out, no) ? -EFAULT : 0;
	if (fd >= 0) {
		if (rc)
			put_unused_fd(fd);
		else {
			fd_install(fd, file);
			file = NULL;
		}
	}
done:
	if (file)
		fput(file);
	kfree(out);
	kfree(in);
	return rc;
}
