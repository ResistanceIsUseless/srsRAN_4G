/**
 * SCTP stub implementation for macOS
 *
 * macOS doesn't have kernel SCTP support, so we provide stub functions
 * that return ENOTSUP to satisfy link requirements.
 */

#ifdef __APPLE__

#include <errno.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

/* Stub SCTP functions that return "not supported" */
int sctp_bindx(int sd, struct sockaddr* addrs, int addrcnt, int flags)
{
  (void)sd;
  (void)addrs;
  (void)addrcnt;
  (void)flags;
  errno = ENOTSUP;
  return -1;
}

int sctp_connectx(int sd, struct sockaddr* addrs, int addrcnt, void* id)
{
  (void)sd;
  (void)addrs;
  (void)addrcnt;
  (void)id;
  errno = ENOTSUP;
  return -1;
}

ssize_t sctp_sendmsg(int s,
                     const void* msg,
                     size_t len,
                     struct sockaddr* to,
                     socklen_t tolen,
                     uint32_t ppid,
                     uint32_t flags,
                     uint16_t stream_no,
                     uint32_t timetolive,
                     uint32_t context)
{
  (void)s;
  (void)msg;
  (void)len;
  (void)to;
  (void)tolen;
  (void)ppid;
  (void)flags;
  (void)stream_no;
  (void)timetolive;
  (void)context;
  errno = ENOTSUP;
  return -1;
}

ssize_t sctp_recvmsg(int s,
                     void* msg,
                     size_t len,
                     struct sockaddr* from,
                     socklen_t* fromlen,
                     void* sinfo,
                     int* msg_flags)
{
  (void)s;
  (void)msg;
  (void)len;
  (void)from;
  (void)fromlen;
  (void)sinfo;
  (void)msg_flags;
  errno = ENOTSUP;
  return -1;
}

int sctp_send(int s, const void* msg, size_t len, const void* sinfo, int flags)
{
  (void)s;
  (void)msg;
  (void)len;
  (void)sinfo;
  (void)flags;
  errno = ENOTSUP;
  return -1;
}

#endif /* __APPLE__ */
