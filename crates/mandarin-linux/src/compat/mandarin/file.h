/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_FILE_H
#define MANDARIN_FILE_H
#include <linux/init.h>
#include <linux/mm_types.h>
#include <linux/types.h>

/* How an owner's clients reach Linux's file-based drivers: open, ioctl
 * (file->f_op->unlocked_ioctl), close (fput) and mmap. Each client address
 * space is the owner's opaque `space`; the services copy_from_user,
 * copy_to_user, map_user and unmap_user reach into it. */
struct file;
struct inode;
struct mandarin_linux_mapping;

/* Releases a raw compatibility inode without VFS superblock ownership. */
void mandarin_linux_compat_iput(struct inode *inode);

struct file *mandarin_linux_reopen_unowned_path(void);

/* Opens a character device a driver registered, or returns a negative errno. */
int mandarin_linux_chrdev_open(dev_t device, unsigned int flags, struct file **file);

/* Closes a descriptor Linux code installed; descriptors are the owner's, one
 * table across its clients. */
void mandarin_linux_fd_close(int fd);

/* What a client does by descriptor, as its system calls would: each returns a
 * descriptor, or the driver's result, or a negative errno. */
int mandarin_linux_open(dev_t device, unsigned int flags);
int mandarin_linux_fd_dup(int fd);
long mandarin_linux_fd_device(int fd);
/* The descriptor's llseek: a dma-buf answers its size at SEEK_END, as libdrm
 * asks before importing one. The new offset, or a negative errno. */
long long mandarin_linux_fd_seek(int fd, long long offset, int whence);
long mandarin_linux_ioctl(int fd, unsigned int request, void *argument);
/* Sleep while *word holds value, for at most `nanoseconds` (U64_MAX: no limit).
 * A client's thread is a Linux task, whose lock holders can run only if it does. */
void mandarin_linux_wait(const volatile unsigned int *word, unsigned int value, u64 nanoseconds);
/* Wake every sleeper of mandarin_linux_wait, to look at its word again. */
void mandarin_linux_wake(void);

/* Memory the owner holds, of physically contiguous runs of whole pages. */
struct mandarin_linux_run {
	u64 physical;
	u64 bytes;
};

/* A dma-buf of the runs, which must outlive it, as a descriptor; or a negative
 * errno. A driver maps it through the requester's DMA domain. */
int mandarin_linux_export(const struct mandarin_linux_run *runs, size_t count);

/* Invalidate native shared writers before zeroing a locked folio's new tail.
 * A mapped writer may have changed bytes the native owner cannot query. */
/* Invalidate every client view and report whether one allowed writes. */
bool mandarin_linux_unmap_folio(struct folio *folio);
bool mandarin_linux_unmap_writable_folio(struct folio *folio);

/* Maps size bytes of file at offset into space at address, through the file's
 * mmap or mmap_prepare, or returns a negative errno. Pages arrive by the client's faults. */
int mandarin_linux_mmap(struct file *file, void *space, unsigned long address, size_t size,
		     u64 offset, bool writable, struct mandarin_linux_mapping **mapping);
void mandarin_linux_munmap(struct mandarin_linux_mapping *mapping);

/* The bytes a map fills at once, and a client's fault around its page. */
#define MANDARIN_LINUX_FILL_BYTES (2UL << 20)

/* mandarin_linux_mmap of a descriptor, writable, with its first
 * MANDARIN_LINUX_FILL_BYTES faulted in; the client faults the rest in a window
 * at a time (mandarin_linux_fill_around). */
int mandarin_linux_map(int fd, void *space, unsigned long address, size_t size, u64 offset,
		    struct mandarin_linux_mapping **mapping);

/* Serves a client's first touch of, or return to, the page at address:
 * faults it back, then fills the rest of its MANDARIN_LINUX_FILL_BYTES window.
 * Whether the page itself came back. */
bool mandarin_linux_fill_around(struct mandarin_linux_mapping *mapping, unsigned long address,
			     bool write);

/* Serves a client's fault at address within the mapping, which installs pages
 * through map_user; a VM_FAULT_ result. The caller holds the mapping live
 * through the fault and waits for outstanding faults before unmapping. */
vm_fault_t mandarin_linux_fault(struct mandarin_linux_mapping *mapping, unsigned long address,
			     bool write);

/* Whether a fault at address put a page back, as drivers answer NOPAGE. */
bool mandarin_linux_refault(struct mandarin_linux_mapping *mapping, unsigned long address, bool write);
#endif
