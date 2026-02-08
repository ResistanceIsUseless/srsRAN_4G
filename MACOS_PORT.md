# srsRAN 4G macOS Port

This document describes all the changes made to port srsRAN 4G to macOS (Apple Silicon).

## Build Requirements

- macOS 12+ (tested on Apple Silicon)
- Homebrew packages: `uhd`, `fftw`, `mbedtls@2`, `boost@1.85`, `soapysdr`, `zeromq`, `libconfig`
- Important: Use `mbedtls@2`, NOT the latest `mbedtls` (4.x removed APIs that srsRAN uses)
  ```bash
  brew install uhd fftw mbedtls@2 boost@1.85 soapysdr zeromq libconfig
  brew unlink mbedtls  # if installed, to avoid conflicts with mbedtls@2
  ```

## CMake Configuration

```bash
mkdir build && cd build
cmake .. -DENABLE_WERROR=OFF -DENABLE_SRSEPC=OFF
make cell_search usrp_capture usrp_capture_sync cell_search_nbiot usrp_capture_sync_nbiot -j4
```

Note: srsEPC is disabled due to extensive Linux-specific dependencies (TUN/TAP, netlink).

## Summary of Changes

### 1. SCTP Compatibility Layer
**Files:** `cmake/modules/FindSCTP.cmake`, `lib/include/srsran/common/network_utils.h`, `lib/src/common/network_utils.cc`

macOS lacks kernel SCTP support. Created stub implementations:
- Created `sctp_compat.h` with stub structures (`sctp_sndrcvinfo`, `sctp_initmsg`, `sctp_notification`, etc.)
- Added `#ifndef __APPLE__` guards around SCTP function implementations
- Added stub implementations for `sctp_recvmsg()` and `sctp_sendmsg()` that return ENOTSUP

### 2. Timerfd/Epoll Compatibility (kqueue)
**Files:** `lib/include/srsran/common/epoll_helper.h`, `lib/include/srsran/common/macos_compat.h`

Linux uses `timerfd` and `epoll` for event-driven I/O. macOS uses `kqueue`:
- Created `macos_compat.h` with timerfd emulation using kqueue
- Added `signalfd` emulation
- Modified `epoll_helper.h` to use kqueue on macOS

### 3. Architecture Detection for Apple Silicon
**File:** `lib/src/common/arch_select.cc`

Added ARM64 NEON detection for Apple Silicon:
```cpp
#if defined(__aarch64__) && defined(__APPLE__)
  // Apple Silicon with NEON support
  return srsran_function_version_neon;
#endif
```

### 4. System Metrics for macOS
**File:** `lib/src/srslog/sys_metrics_processor.cc`

Linux uses `/proc/stat` and `/proc/meminfo`. macOS uses different APIs:
- Used `mach/mach.h` for memory statistics
- Used `mach/processor_info.h` for CPU statistics
- Added macOS-specific implementations for `get_cpu_count()`, `read_cpu_idle_time()`, `calculate_cpu_usage()`, and `get_memory_usage()`

### 5. pthread_setname_np Signature
**File:** `lib/include/srsran/common/threads.h`

macOS `pthread_setname_np` takes 1 argument (sets current thread's name), Linux takes 2:
```cpp
#ifdef __APPLE__
  pthread_setname_np(name.c_str());
#else
  pthread_setname_np(pthread_self(), name.c_str());
#endif
```

### 6. Chrono/Time Formatting
**File:** `lib/src/srslog/formatters/text_formatter.cpp`

macOS uses `int` for `tv_usec`, Linux uses `long`:
```cpp
#ifdef __APPLE__
  unsigned usec = current_time.tv_usec;
#else
  unsigned long usec = current_time.tv_usec;
#endif
```

### 7. pthread_self() Cast
**File:** `lib/src/srslog/event_trace.cpp`

64-bit pointer cannot be cast to `unsigned`:
```cpp
(unsigned long)(uintptr_t)::pthread_self()
```

### 8. Template Keyword Fixes
**Files:** `lib/include/srsran/adt/circular_map.h`, `lib/include/srsran/adt/bounded_bitset.h`

Removed unnecessary `template` keywords that Clang rejected:
```cpp
// Changed from:
buffer[idx].template emplace(other.get_obj_(idx));
// To:
buffer[idx].emplace(other.get_obj_(idx));
```

### 9. CPU Affinity Stubs
**File:** `lib/src/common/threads.c`

macOS doesn't support `pthread_setaffinity_np`:
```c
#ifdef __APPLE__
typedef struct { uint64_t bits[CPU_SETSIZE / 64]; } cpu_set_t;
#define CPU_ZERO(set) memset((set), 0, sizeof(cpu_set_t))
#define CPU_SET(cpu, set) ((set)->bits[(cpu) / 64] |= (1ULL << ((cpu) % 64)))
static inline int pthread_attr_setaffinity_np(...) { return 0; }
#endif
```

### 10. RUSAGE_THREAD Fallback
**File:** `lib/test/srslog/benchmarks/frontend_latency.cpp`

```c
#ifndef RUSAGE_THREAD
#define RUSAGE_THREAD RUSAGE_SELF
#endif
```

### 11. IP Header Compatibility
**File:** `srsenb/src/stack/upper/gtpu.cc`

Linux uses `linux/ip.h` with `struct iphdr`, macOS uses `netinet/ip.h` with BSD-style `struct ip`:
```c
#ifdef __APPLE__
#include <netinet/ip.h>
struct iphdr { ... };  // Linux-compatible definition
#else
#include <linux/ip.h>
#endif
```

### 12. UDP Header Compatibility
**File:** `lib/src/common/pcap.c`

BSD uses `uh_sport/uh_dport/uh_ulen/uh_sum`, Linux uses `source/dest/len/check`:
```c
#ifdef __APPLE__
#include <netinet/udp.h>
#define dest   uh_dport
#define source uh_sport
#define len    uh_ulen
#define check  uh_sum
#else
#include <linux/udp.h>
#endif
```

### 13. Byte Order Macros
**Files:** `lib/src/mac/pdu.cc`, `lib/src/mac/mac_sch_pdu_nr.cc`

macOS uses `OSByteOrder.h` instead of `endian.h`:
```c
#ifdef __APPLE__
#include <libkern/OSByteOrder.h>
#define htole16(x) OSSwapHostToLittleInt16(x)
#define htole32(x) OSSwapHostToLittleInt32(x)
#define htole64(x) OSSwapHostToLittleInt64(x)
#define le16toh(x) OSSwapLittleToHostInt16(x)
#define le32toh(x) OSSwapLittleToHostInt32(x)
#define le64toh(x) OSSwapLittleToHostInt64(x)
#endif
```

### 14. IPv6 Header Compatibility
**File:** `lib/include/srsran/upper/ipv6.h`

macOS uses `netinet/ip6.h`, Linux uses `linux/in6.h`:
```c
#ifdef __APPLE__
#include <netinet/in.h>
#include <netinet/ip6.h>
struct ipv6hdr { ... };  // Linux-compatible definition
#else
#include <linux/in6.h>
#include <linux/ipv6.h>
#endif
```

### 15. RF Plugin Extension
**File:** `lib/src/phy/rf/rf_dev.h`

macOS uses `.dylib`, Linux uses `.so`:
```c
#ifdef __APPLE__
#define SRSRAN_RF_PLUGIN_EXT ".dylib"
#else
#define SRSRAN_RF_PLUGIN_EXT ".so"
#endif
```

### 16. getopt Argument Parsing Fix
**Files:** `lib/examples/usrp_capture.c`, `lib/examples/usrp_capture_sync.c`, `lib/examples/usrp_capture_sync_nbiot.c`

Fixed incorrect use of `argv[optind]` instead of `optarg` for option arguments, and added colons to option strings to indicate options that take arguments:
```c
// Changed from:
while ((opt = getopt(argc, argv, "agrnvfoA")) != -1)
  output_file_name = argv[optind];
// To:
while ((opt = getopt(argc, argv, "a:g:r:n:vf:o:A:")) != -1)
  output_file_name = optarg;
```

## Built Tools

The following tools have been successfully built and tested on macOS:
- `cell_search` - LTE cell search utility
- `cell_search_nbiot` - NB-IoT cell search utility
- `usrp_capture` - RF capture utility
- `usrp_capture_sync` - Synchronized RF capture
- `usrp_capture_sync_nbiot` - NB-IoT synchronized capture

## srsUE Status

srsUE requires additional porting work due to:
- TUN/TAP interface (`linux/if_tun.h`) - requires macOS `utun` support
- Netlink sockets (`linux/netlink.h`, `linux/rtnetlink.h`) - requires macOS network configuration APIs
- These are in `srsue/src/stack/upper/gw.cc`

## License

srsRAN 4G is licensed under AGPL-3.0. These modifications maintain the same license.
