#ifndef _MODULE_H
#define _MODULE_H

#define MODULE_DEVICE_NAME "disable_float"
#define MODULE_DEVICE_PATH "/dev/" MODULE_DEVICE_NAME

#define MODULE_IOCTL_CMD_FLOAT_DISABLE \
  _IOR(0xc10c10, 1, uint64_t)

#define MODULE_IOCTL_CMD_FLOAT_ENABLE \
  _IOR(0xc20c20, 2, uint64_t)

#endif
