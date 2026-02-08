/**
 * Netlink compatibility layer for srsRAN
 *
 * Provides network interface configuration on both Linux and macOS.
 * Linux uses netlink sockets (PF_NETLINK, NETLINK_ROUTE).
 * macOS uses BSD APIs (getifaddrs, sysctl, ioctl).
 */

#ifndef SRSRAN_NETLINK_COMPAT_H
#define SRSRAN_NETLINK_COMPAT_H

#include <arpa/inet.h>
#include <errno.h>
#include <net/if.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#ifdef __APPLE__

#include <ifaddrs.h>
#include <net/if_dl.h>
#include <sys/sysctl.h>
#include <sys/types.h>

/* Netlink-related defines - not used on macOS but needed for compilation */
#define PF_NETLINK     16
#define AF_NETLINK     PF_NETLINK
#define NETLINK_ROUTE  0

/* RTM message types */
#define RTM_NEWADDR    20
#define RTM_DELADDR    21
#define RTM_GETADDR    22

/* NLM flags */
#define NLM_F_REQUEST  0x01
#define NLM_F_MULTI    0x02
#define NLM_F_ACK      0x04
#define NLM_F_MATCH    0x200

/* NLMSG types */
#define NLMSG_NOOP     0x1
#define NLMSG_ERROR    0x2
#define NLMSG_DONE     0x3
#define NLMSG_OVERRUN  0x4

/* IFA attributes */
#define IFA_UNSPEC     0
#define IFA_ADDRESS    1
#define IFA_LOCAL      2
#define IFA_LABEL      3
#define IFA_BROADCAST  4
#define IFA_ANYCAST    5
#define IFA_CACHEINFO  6
#define IFA_MULTICAST  7
#define IFA_FLAGS      8

/* Netlink message header (stub for compilation) */
struct nlmsghdr {
  uint32_t nlmsg_len;
  uint16_t nlmsg_type;
  uint16_t nlmsg_flags;
  uint32_t nlmsg_seq;
  uint32_t nlmsg_pid;
};

/* Interface address message (stub for compilation) */
struct ifaddrmsg {
  uint8_t  ifa_family;
  uint8_t  ifa_prefixlen;
  uint8_t  ifa_flags;
  uint8_t  ifa_scope;
  uint32_t ifa_index;
};

/* Route attribute (stub for compilation) */
struct rtattr {
  unsigned short rta_len;
  unsigned short rta_type;
};

/* Netlink message macros (stubs) */
#define NLMSG_ALIGNTO           4U
#define NLMSG_ALIGN(len)        (((len) + NLMSG_ALIGNTO - 1) & ~(NLMSG_ALIGNTO - 1))
#define NLMSG_HDRLEN            ((int)NLMSG_ALIGN(sizeof(struct nlmsghdr)))
#define NLMSG_LENGTH(len)       ((len) + NLMSG_HDRLEN)
#define NLMSG_SPACE(len)        NLMSG_ALIGN(NLMSG_LENGTH(len))
#define NLMSG_DATA(nlh)         ((void*)(((char*)(nlh)) + NLMSG_LENGTH(0)))
#define NLMSG_NEXT(nlh, len)    ((len) -= NLMSG_ALIGN((nlh)->nlmsg_len), \
                                 (struct nlmsghdr*)(((char*)(nlh)) + NLMSG_ALIGN((nlh)->nlmsg_len)))
#define NLMSG_OK(nlh, len)      ((len) >= (int)sizeof(struct nlmsghdr) && \
                                 (nlh)->nlmsg_len >= sizeof(struct nlmsghdr) && \
                                 (nlh)->nlmsg_len <= (len))

/* RTA macros (stubs) */
#define RTA_ALIGNTO             4U
#define RTA_ALIGN(len)          (((len) + RTA_ALIGNTO - 1) & ~(RTA_ALIGNTO - 1))
#define RTA_LENGTH(len)         (RTA_ALIGN(sizeof(struct rtattr)) + (len))
#define RTA_SPACE(len)          RTA_ALIGN(RTA_LENGTH(len))
#define RTA_DATA(rta)           ((void*)(((char*)(rta)) + RTA_LENGTH(0)))
#define RTA_NEXT(rta, attrlen)  ((attrlen) -= RTA_ALIGN((rta)->rta_len), \
                                 (struct rtattr*)(((char*)(rta)) + RTA_ALIGN((rta)->rta_len)))
#define RTA_OK(rta, len)        ((len) >= (int)sizeof(struct rtattr) && \
                                 (rta)->rta_len >= sizeof(struct rtattr) && \
                                 (rta)->rta_len <= (len))

/* IFA macros (stubs) */
#define IFA_RTA(r)              ((struct rtattr*)(((char*)(r)) + NLMSG_ALIGN(sizeof(struct ifaddrmsg))))
#define IFA_PAYLOAD(n)          NLMSG_PAYLOAD(n, sizeof(struct ifaddrmsg))

#define NLMSG_PAYLOAD(nlh, len) ((nlh)->nlmsg_len - NLMSG_SPACE((len)))

/**
 * Find IPv6 address for an interface (macOS implementation using getifaddrs)
 *
 * @param ifname    The interface name to search
 * @param in6_out   Output buffer for the IPv6 address
 * @return true if found, false otherwise
 */
static inline bool netlink_find_ipv6_addr(const char* ifname, struct in6_addr* in6_out)
{
  struct ifaddrs *ifaddr, *ifa;
  bool            found = false;

  if (getifaddrs(&ifaddr) == -1) {
    return false;
  }

  for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
    if (ifa->ifa_addr == NULL) {
      continue;
    }

    /* Check if this is the interface we're looking for and it's IPv6 */
    if (strcmp(ifa->ifa_name, ifname) == 0 && ifa->ifa_addr->sa_family == AF_INET6) {
      struct sockaddr_in6* sin6 = (struct sockaddr_in6*)ifa->ifa_addr;

      /* Check if it's a link-local address (fe80::) */
      if (IN6_IS_ADDR_LINKLOCAL(&sin6->sin6_addr)) {
        memcpy(in6_out, &sin6->sin6_addr, sizeof(struct in6_addr));
        found = true;
        break;
      }
    }
  }

  freeifaddrs(ifaddr);
  return found;
}

/**
 * Delete IPv6 address from interface (macOS implementation)
 *
 * On macOS, we use the `ifconfig` command or SIOCPROTODETACH/SIOCPROTOATTACH ioctls.
 * For simplicity, we use a system() call to ifconfig.
 *
 * @param ifname The interface name
 * @param in6p   The IPv6 address to delete
 * @return 0 on success, -1 on error
 */
static inline int netlink_del_ipv6_addr(const char* ifname, struct in6_addr* in6p)
{
  char addr_str[INET6_ADDRSTRLEN];
  char cmd[256];

  if (inet_ntop(AF_INET6, in6p, addr_str, sizeof(addr_str)) == NULL) {
    return -1;
  }

  /* Use ifconfig to delete the address */
  snprintf(cmd, sizeof(cmd), "/sbin/ifconfig %s inet6 %s delete 2>/dev/null", ifname, addr_str);
  return system(cmd);
}

/**
 * Add IPv6 address to interface (macOS implementation)
 *
 * @param ifname     The interface name
 * @param in6p       The IPv6 address to add
 * @param prefixlen  The prefix length (e.g., 64)
 * @return 0 on success, -1 on error
 */
static inline int netlink_add_ipv6_addr(const char* ifname, struct in6_addr* in6p, int prefixlen)
{
  char addr_str[INET6_ADDRSTRLEN];
  char cmd[256];

  if (inet_ntop(AF_INET6, in6p, addr_str, sizeof(addr_str)) == NULL) {
    return -1;
  }

  /* Use ifconfig to add the address */
  snprintf(cmd, sizeof(cmd), "/sbin/ifconfig %s inet6 %s prefixlen %d", ifname, addr_str, prefixlen);
  return system(cmd);
}

/**
 * Set IPv4 address on interface (macOS implementation)
 *
 * @param ifname  The interface name
 * @param addr    The IPv4 address (in network byte order)
 * @param netmask The netmask (in network byte order)
 * @return 0 on success, -1 on error
 */
static inline int netlink_set_ipv4_addr(const char* ifname, uint32_t addr, uint32_t netmask)
{
  struct ifreq ifr;
  int          sock;

  sock = socket(AF_INET, SOCK_DGRAM, 0);
  if (sock < 0) {
    return -1;
  }

  memset(&ifr, 0, sizeof(ifr));
  strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);

  /* Set the IP address */
  struct sockaddr_in* sin = (struct sockaddr_in*)&ifr.ifr_addr;
  sin->sin_family         = AF_INET;
  sin->sin_addr.s_addr    = addr;

  if (ioctl(sock, SIOCSIFADDR, &ifr) < 0) {
    close(sock);
    return -1;
  }

  /* Set the netmask */
  sin                  = (struct sockaddr_in*)&ifr.ifr_addr;
  sin->sin_family      = AF_INET;
  sin->sin_addr.s_addr = netmask;

  if (ioctl(sock, SIOCSIFNETMASK, &ifr) < 0) {
    close(sock);
    return -1;
  }

  close(sock);
  return 0;
}

/**
 * Get interface index by name (macOS implementation)
 *
 * @param ifname The interface name
 * @return The interface index, or 0 on error
 */
static inline unsigned int netlink_if_nametoindex(const char* ifname)
{
  return if_nametoindex(ifname);
}

#else /* Linux */

#include <linux/netlink.h>
#include <linux/rtnetlink.h>

/**
 * Find IPv6 address for an interface (Linux implementation using netlink)
 *
 * This is a simplified wrapper - the actual implementation in gw.cc is more complete.
 *
 * @param ifname    The interface name to search
 * @param in6_out   Output buffer for the IPv6 address
 * @return true if found, false otherwise
 */
static inline bool netlink_find_ipv6_addr(const char* ifname, struct in6_addr* in6_out)
{
  /* On Linux, use the full netlink implementation in gw.cc */
  /* This is just a stub for the header - real implementation is in gw.cc */
  (void)ifname;
  (void)in6_out;
  return false;
}

/**
 * Delete IPv6 address from interface (Linux stub - actual impl in gw.cc)
 */
static inline int netlink_del_ipv6_addr(const char* ifname, struct in6_addr* in6p)
{
  (void)ifname;
  (void)in6p;
  return -1;
}

/**
 * Add IPv6 address to interface (Linux stub - actual impl in gw.cc)
 */
static inline int netlink_add_ipv6_addr(const char* ifname, struct in6_addr* in6p, int prefixlen)
{
  (void)ifname;
  (void)in6p;
  (void)prefixlen;
  return -1;
}

/**
 * Set IPv4 address on interface (Linux implementation)
 */
static inline int netlink_set_ipv4_addr(const char* ifname, uint32_t addr, uint32_t netmask)
{
  struct ifreq ifr;
  int          sock;

  sock = socket(AF_INET, SOCK_DGRAM, 0);
  if (sock < 0) {
    return -1;
  }

  memset(&ifr, 0, sizeof(ifr));
  strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);

  struct sockaddr_in* sin = (struct sockaddr_in*)&ifr.ifr_addr;
  sin->sin_family         = AF_INET;
  sin->sin_addr.s_addr    = addr;

  if (ioctl(sock, SIOCSIFADDR, &ifr) < 0) {
    close(sock);
    return -1;
  }

  sin                  = (struct sockaddr_in*)&ifr.ifr_addr;
  sin->sin_family      = AF_INET;
  sin->sin_addr.s_addr = netmask;

  if (ioctl(sock, SIOCSIFNETMASK, &ifr) < 0) {
    close(sock);
    return -1;
  }

  close(sock);
  return 0;
}

/**
 * Get interface index by name
 */
static inline unsigned int netlink_if_nametoindex(const char* ifname)
{
  return if_nametoindex(ifname);
}

#endif /* __APPLE__ */

#endif /* SRSRAN_NETLINK_COMPAT_H */
