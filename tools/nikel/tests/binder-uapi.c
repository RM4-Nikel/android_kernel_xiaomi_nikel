/* Compile for both ARM64 and ARM32 with the 64-bit Binder wire ABI.
 * No BINDER_IPC_32BIT: a 32-bit process on this mixed-ABI system uses protocol 8.
 * These constants/layouts protect the existing ioctl ABI while adding HIDL SG.
 */
#include <linux/types.h>
#include <linux/ioctl.h>
/* Match Bionic pid_t/uid_t without requiring a userspace C library link. */
typedef __kernel_pid_t pid_t;
typedef __kernel_uid32_t uid_t;
#include "drivers/staging/android/uapi/binder.h"

#define CHECK_EQ(actual, expected) _Static_assert((actual) == (expected), #actual)
CHECK_EQ(BINDER_CURRENT_PROTOCOL_VERSION, 8);
CHECK_EQ(sizeof(binder_uintptr_t), 8);
CHECK_EQ(sizeof(binder_size_t), 8);
CHECK_EQ(sizeof(struct binder_write_read), 48);
CHECK_EQ(sizeof(struct flat_binder_object), 24);
CHECK_EQ(sizeof(struct binder_transaction_data), 64);
CHECK_EQ(__builtin_offsetof(struct binder_transaction_data, data), 48);
CHECK_EQ(sizeof(struct binder_transaction_data_sg), 72);
CHECK_EQ(sizeof(struct binder_buffer_object), 40);
CHECK_EQ(sizeof(struct binder_fd_array_object), 32);
CHECK_EQ(BINDER_WRITE_READ, 0xc0306201U);
CHECK_EQ(BINDER_VERSION, 0xc0046209U);
CHECK_EQ(BINDER_SET_CONTEXT_MGR, 0x40046207U);
CHECK_EQ(BC_TRANSACTION, 0x40406300U);
CHECK_EQ(BC_REPLY, 0x40406301U);
CHECK_EQ(BC_TRANSACTION_SG, 0x40486311U);
CHECK_EQ(BC_REPLY_SG, 0x40486312U);
