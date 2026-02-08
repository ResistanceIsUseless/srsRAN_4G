/**
 * TUN/TAP compatibility layer for srsRAN
 *
 * Provides TUN device support on both Linux and macOS.
 * Linux uses /dev/net/tun with TUNSETIFF ioctl.
 * macOS uses utun devices via SYSPROTO_CONTROL sockets.
 */

#ifndef SRSRAN_TUN_COMPAT_H
#define SRSRAN_TUN_COMPAT_H

#ifdef __APPLE__

#include <errno.h>
#include <fcntl.h>
#include <net/if.h>
#include <net/if_utun.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/kern_control.h>
#include <sys/socket.h>
#include <sys/sys_domain.h>
#include <unistd.h>

/* Emulate Linux TUN flags */
#define IFF_TUN   0x0001
#define IFF_TAP   0x0002
#define IFF_NO_PI 0x1000

/* Emulate Linux TUNSETIFF - not actually used on macOS but needed for compilation */
#define TUNSETIFF _IOW('T', 202, int)

/**
 * Open a macOS utun device
 *
 * @param unit The utun unit number to use (0 = utun0, 1 = utun1, etc.)
 *             If -1, the system will assign the next available unit.
 * @param ifname Output buffer for the interface name (must be at least IFNAMSIZ bytes)
 * @return The file descriptor on success, -1 on error (errno is set)
 */
static inline int open_utun(int unit, char* ifname)
{
  struct sockaddr_ctl sc;
  struct ctl_info     ctlInfo;
  int                 fd;
  socklen_t           ifname_len = IFNAMSIZ;

  fd = socket(PF_SYSTEM, SOCK_DGRAM, SYSPROTO_CONTROL);
  if (fd < 0) {
    return -1;
  }

  memset(&ctlInfo, 0, sizeof(ctlInfo));
  strncpy(ctlInfo.ctl_name, UTUN_CONTROL_NAME, sizeof(ctlInfo.ctl_name) - 1);

  if (ioctl(fd, CTLIOCGINFO, &ctlInfo) < 0) {
    close(fd);
    return -1;
  }

  memset(&sc, 0, sizeof(sc));
  sc.sc_id      = ctlInfo.ctl_id;
  sc.sc_len     = sizeof(sc);
  sc.sc_family  = AF_SYSTEM;
  sc.ss_sysaddr = AF_SYS_CONTROL;

  /* Unit 0 means auto-assign, otherwise use unit+1 (utun0 = unit 1) */
  sc.sc_unit = (unit < 0) ? 0 : (unit + 1);

  if (connect(fd, (struct sockaddr*)&sc, sizeof(sc)) < 0) {
    close(fd);
    return -1;
  }

  /* Get the assigned interface name */
  if (ifname != NULL) {
    if (getsockopt(fd, SYSPROTO_CONTROL, UTUN_OPT_IFNAME, ifname, &ifname_len) < 0) {
      close(fd);
      return -1;
    }
  }

  /* Set non-blocking mode */
  int flags = fcntl(fd, F_GETFL, 0);
  if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
    close(fd);
    return -1;
  }

  return fd;
}

/**
 * Open a TUN device (macOS compatibility wrapper)
 *
 * This function provides a Linux-like interface for opening TUN devices on macOS.
 *
 * @param dev_name The desired device name (e.g., "tun_srsue"). On macOS, this is
 *                 ignored and a utun device is created instead.
 * @param ifname   Output buffer for the actual interface name assigned
 * @return The file descriptor on success, -1 on error
 */
static inline int open_tun_device(const char* dev_name, char* ifname)
{
  /* Try to extract unit number from dev_name if it looks like "tun0", "utun1", etc. */
  int unit = -1;

  if (dev_name != NULL) {
    /* Try to parse tun<N> or utun<N> format */
    if (strncmp(dev_name, "utun", 4) == 0) {
      unit = atoi(dev_name + 4);
    } else if (strncmp(dev_name, "tun", 3) == 0) {
      unit = atoi(dev_name + 3);
    }
  }

  return open_utun(unit, ifname);
}

#else /* Linux */

#include <fcntl.h>
#include <linux/if_tun.h>
#include <net/if.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

/**
 * Open a TUN device (Linux implementation)
 *
 * @param dev_name The desired device name (e.g., "tun_srsue")
 * @param ifname   Output buffer for the actual interface name assigned
 * @return The file descriptor on success, -1 on error
 */
static inline int open_tun_device(const char* dev_name, char* ifname)
{
  struct ifreq ifr;
  int          fd;

  fd = open("/dev/net/tun", O_RDWR);
  if (fd < 0) {
    return -1;
  }

  memset(&ifr, 0, sizeof(ifr));
  ifr.ifr_flags = IFF_TUN | IFF_NO_PI;

  if (dev_name != NULL && dev_name[0] != '\0') {
    strncpy(ifr.ifr_name, dev_name, IFNAMSIZ - 1);
  }

  if (ioctl(fd, TUNSETIFF, (void*)&ifr) < 0) {
    close(fd);
    return -1;
  }

  if (ifname != NULL) {
    strncpy(ifname, ifr.ifr_name, IFNAMSIZ);
  }

  return fd;
}

#endif /* __APPLE__ */

#endif /* SRSRAN_TUN_COMPAT_H */
