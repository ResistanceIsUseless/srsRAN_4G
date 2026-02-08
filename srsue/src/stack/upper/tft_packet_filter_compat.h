/**
 * TFT packet filter macOS compatibility
 */

#ifndef SRSUE_TFT_PACKET_FILTER_COMPAT_H
#define SRSUE_TFT_PACKET_FILTER_COMPAT_H

#ifdef __APPLE__
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>

/* macOS uses struct ip instead of iphdr */
struct iphdr {
  unsigned int  ihl : 4;
  unsigned int  version : 4;
  uint8_t       tos;
  uint16_t      tot_len;
  uint16_t      id;
  uint16_t      frag_off;
  uint8_t       ttl;
  uint8_t       protocol;
  uint16_t      check;
  uint32_t      saddr;
  uint32_t      daddr;
};

/* BSD uses different field name for IPv6 addresses */
#define in6_u __u6_addr

/* Helper functions to access TCP/UDP ports consistently across platforms */
static inline uint16_t get_tcp_source(const struct tcphdr* tcp) {
#ifdef __APPLE__
  return tcp->th_sport;
#else
  return tcp->source;
#endif
}

static inline uint16_t get_tcp_dest(const struct tcphdr* tcp) {
#ifdef __APPLE__
  return tcp->th_dport;
#else
  return tcp->dest;
#endif
}

static inline uint16_t get_udp_source(const struct udphdr* udp) {
#ifdef __APPLE__
  return udp->uh_sport;
#else
  return udp->source;
#endif
}

static inline uint16_t get_udp_dest(const struct udphdr* udp) {
#ifdef __APPLE__
  return udp->uh_dport;
#else
  return udp->dest;
#endif
}

#else
#include <linux/ip.h>
#include <linux/tcp.h>
#include <linux/udp.h>

/* On Linux, use direct field access */
static inline uint16_t get_tcp_source(const struct tcphdr* tcp) {
  return tcp->source;
}

static inline uint16_t get_tcp_dest(const struct tcphdr* tcp) {
  return tcp->dest;
}

static inline uint16_t get_udp_source(const struct udphdr* udp) {
  return udp->source;
}

static inline uint16_t get_udp_dest(const struct udphdr* udp) {
  return udp->dest;
}
#endif

#endif /* SRSUE_TFT_PACKET_FILTER_COMPAT_H */
