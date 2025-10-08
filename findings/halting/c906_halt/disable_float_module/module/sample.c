#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/version.h>
#include <linux/init.h>
#include <linux/module.h>

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)

#include <asm/csr.h>
#include <linux/mm.h>

#include "sample.h"

MODULE_LICENSE("GPL");

#define TAG "[sample-module] "

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 11, 0)
#define from_user raw_copy_from_user
#define to_user raw_copy_to_user
#else
#define from_user copy_from_user
#define to_user copy_to_user
#endif

static int device_open(struct inode *inode, struct file *file) {
  /* Lock module */
  try_module_get(THIS_MODULE);
  return 0;
}

static int device_release(struct inode *inode, struct file *file) {
  /* Unlock module */
  module_put(THIS_MODULE);
  return 0;
}

#define CSR_TH_SXSTATUS 0x5C0
#define THEADISAEE 1<<22

static long device_ioctl(struct file *file, unsigned int ioctl_num,
                         unsigned long ioctl_param) {
  switch (ioctl_num) {
  case MODULE_IOCTL_CMD_FLOAT_ENABLE: {
    csr_set(CSR_MISA, 5);
    printk(KERN_INFO TAG "float enabled...\n");
    return 0;
    }
  case MODULE_IOCTL_CMD_FLOAT_DISABLE: {
    csr_clear(CSR_STATUS, SR_FS);

    int i;
    asm volatile(
      "mv t0, %0\n"

      /* th.lbib t0, (t0), 0, 0
                 rd,  rs1
         if (rs1 != rd) {
             rs1 := rs1 + (sign_extend(imm5) << imm2)
             rd := sign_extend(mem[rs1])
         }
      */
      ".fill 1, 4, 0x802c28b\n\t"

      "rdcycle t0\n"
      "sd t0, 0(t0)\n"
      :: "r"(&i));

    printk(KERN_INFO TAG "float disabled...\n");
    return 0;
  }
  default:
    return -1;
  }

  return 0;
}

static struct file_operations f_ops = {.unlocked_ioctl = device_ioctl,
                                       .open = device_open,
                                       .release = device_release};

static struct miscdevice misc_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = MODULE_DEVICE_NAME,
    .fops = &f_ops,
    .mode = S_IRWXUGO,
};

int init_module(void) {
  int r;

  /* Register device */
  r = misc_register(&misc_dev);
  if (r != 0) {
    printk(KERN_ALERT TAG "Failed registering device with %d\n", r);
    return 1;
  }

  printk(KERN_INFO TAG "Loaded.\n");

  return 0;
}

void cleanup_module(void) {
  misc_deregister(&misc_dev);

  printk(KERN_INFO TAG "Removed.\n");
}
