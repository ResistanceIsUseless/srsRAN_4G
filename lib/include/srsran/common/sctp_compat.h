/**
 * SCTP compatibility header for srsRAN
 *
 * Provides SCTP support on Linux and stub definitions on macOS
 * where kernel SCTP is not available.
 */

#ifndef SRSRAN_SCTP_COMPAT_H
#define SRSRAN_SCTP_COMPAT_H

#ifndef __APPLE__
#include <netinet/sctp.h>
#else

/* macOS doesn't have native SCTP support in kernel - provide minimal defines */
#include <stdint.h>

#ifndef IPPROTO_SCTP
#define IPPROTO_SCTP 132
#endif

#ifndef SOL_SCTP
#define SOL_SCTP 132
#endif

/* SCTP socket options */
#define SCTP_RTOINFO        0
#define SCTP_INITMSG        1
#define SCTP_NODELAY        2
#define SCTP_EVENTS         3

/* SCTP notification types */
#define SCTP_ASSOC_CHANGE           1
#define SCTP_PEER_ADDR_CHANGE       2
#define SCTP_SHUTDOWN_EVENT         3
#define SCTP_SEND_FAILED            4
#define SCTP_REMOTE_ERROR           5

/* Association change states */
#define SCTP_COMM_UP        0
#define SCTP_COMM_LOST      1
#define SCTP_RESTART        2
#define SCTP_SHUTDOWN_COMP  3
#define SCTP_CANT_STR_ASSOC 4

/* Peer address change states */
#define SCTP_ADDR_AVAILABLE     0
#define SCTP_ADDR_UNREACHABLE   1
#define SCTP_ADDR_REMOVED       2
#define SCTP_ADDR_ADDED         3
#define SCTP_ADDR_MADE_PRIM     4

/* Message flags */
#define MSG_NOTIFICATION 0x1000

/* sctp_sndrcvinfo structure */
struct sctp_sndrcvinfo {
  uint16_t sinfo_stream;
  uint16_t sinfo_ssn;
  uint16_t sinfo_flags;
  uint32_t sinfo_ppid;
  uint32_t sinfo_context;
  uint32_t sinfo_timetolive;
  uint32_t sinfo_tsn;
  uint32_t sinfo_cumtsn;
  uint32_t sinfo_assoc_id;
};

/* sctp_initmsg structure */
struct sctp_initmsg {
  uint16_t sinit_num_ostreams;
  uint16_t sinit_max_instreams;
  uint16_t sinit_max_attempts;
  uint16_t sinit_max_init_timeo;
};

/* sctp_rtoinfo structure */
struct sctp_rtoinfo {
  uint32_t srto_assoc_id;
  uint32_t srto_initial;
  uint32_t srto_max;
  uint32_t srto_min;
};

/* sctp_event_subscribe structure */
struct sctp_event_subscribe {
  uint8_t sctp_data_io_event;
  uint8_t sctp_association_event;
  uint8_t sctp_address_event;
  uint8_t sctp_send_failure_event;
  uint8_t sctp_peer_error_event;
  uint8_t sctp_shutdown_event;
  uint8_t sctp_partial_delivery_event;
  uint8_t sctp_adaptation_layer_event;
  uint8_t sctp_authentication_event;
  uint8_t sctp_sender_dry_event;
};

/* SCTP notification header */
struct sctp_tlv {
  uint16_t sn_type;
  uint16_t sn_flags;
  uint32_t sn_length;
};

/* Association change notification */
struct sctp_assoc_change {
  uint16_t sac_type;
  uint16_t sac_flags;
  uint32_t sac_length;
  uint16_t sac_state;
  uint16_t sac_error;
  uint16_t sac_outbound_streams;
  uint16_t sac_inbound_streams;
  uint32_t sac_assoc_id;
  uint8_t  sac_info[0];
};

/* Peer address change notification */
struct sctp_paddr_change {
  uint16_t spc_type;
  uint16_t spc_flags;
  uint32_t spc_length;
  struct sockaddr_storage spc_aaddr;
  uint32_t spc_state;
  uint32_t spc_error;
  uint32_t spc_assoc_id;
};

/* Shutdown event notification */
struct sctp_shutdown_event {
  uint16_t sse_type;
  uint16_t sse_flags;
  uint32_t sse_length;
  uint32_t sse_assoc_id;
};

/* Remote error notification */
struct sctp_remote_error {
  uint16_t sre_type;
  uint16_t sre_flags;
  uint32_t sre_length;
  uint16_t sre_error;
  uint32_t sre_assoc_id;
  uint8_t  sre_data[0];
};

/* Union for notification access - matches Linux kernel definition */
union sctp_notification {
  struct sctp_tlv sn_header;
  struct sctp_assoc_change sn_assoc_change;
  struct sctp_paddr_change sn_paddr_change;
  struct sctp_shutdown_event sn_shutdown_event;
};

/* Stub function for sctp_recvmsg - always fails on macOS */
#include <sys/socket.h>
#include <errno.h>

static inline ssize_t sctp_recvmsg(int s, void *msg, size_t len,
                                    struct sockaddr *from, socklen_t *fromlen,
                                    struct sctp_sndrcvinfo *sinfo, int *msg_flags)
{
  (void)s; (void)msg; (void)len; (void)from; (void)fromlen; (void)sinfo; (void)msg_flags;
  errno = ENOTSUP;
  return -1;
}

/* Stub function for sctp_sendmsg - always fails on macOS */
static inline ssize_t sctp_sendmsg(int s, const void *msg, size_t len,
                                    struct sockaddr *to, socklen_t tolen,
                                    uint32_t ppid, uint32_t flags,
                                    uint16_t stream_no, uint32_t timetolive,
                                    uint32_t context)
{
  (void)s; (void)msg; (void)len; (void)to; (void)tolen;
  (void)ppid; (void)flags; (void)stream_no; (void)timetolive; (void)context;
  errno = ENOTSUP;
  return -1;
}

#endif /* __APPLE__ */

#endif /* SRSRAN_SCTP_COMPAT_H */
