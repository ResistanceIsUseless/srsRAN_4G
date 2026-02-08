# srsUE macOS Port Status

## Completed ✅

### 1. TUN/TAP Interface Support
- **File**: `lib/include/srsran/common/tun_compat.h`
- **Status**: Complete
- **Implementation**: 
  - Uses macOS `utun` devices via SYSPROTO_CONTROL sockets
  - `open_tun_device()` wrapper for Linux compatibility
  - Automatic unit number assignment or explicit selection
  - Non-blocking mode support

### 2. Netlink Compatibility Layer
- **File**: `lib/include/srsran/common/netlink_compat.h`  
- **Status**: Complete
- **Implementation**:
  - Stub definitions for netlink structures (nlmsghdr, ifaddrmsg, rtattr)
  - macOS network config via getifaddrs(), ioctl(), and ifconfig
  - `netlink_find_ipv6_addr()` using getifaddrs
  - `netlink_del_ipv6_addr()` using ifconfig command
  - `netlink_add_ipv6_addr()` using ifconfig command
  - `netlink_set_ipv4_addr()` using ioctl(SIOCSIFADDR/SIOCSIFNETMASK)

### 3. Gateway (gw.cc) macOS Port
- **File**: `srsue/src/stack/upper/gw.cc`
- **Status**: Complete
- **Changes**:
  - `init_if()`: Uses `open_tun_device()` on macOS instead of `/dev/net/tun`
  - `setup_if_addr4()`: macOS-specific netmask setting via separate ifreq
  - `setup_if_addr6()`: Uses ifconfig command for IPv6 on macOS
  - `find_ipv6_addr()`: getifaddrs implementation for macOS
  - `del_ipv6_addr()`: ifconfig-based IPv6 deletion on macOS
  - All Linux-specific headers (#ifdef __APPLE__ guards)

### 4. SCTP Stub Implementation
- **File**: `lib/src/common/sctp_stub.c`
- **Status**: Complete
- **Implementation**: Stub functions returning ENOTSUP for all SCTP calls

### 5. CMake Build System Fixes
- **mbedtls@2 detection**: Uses PKG_CONFIG_PATH
- **Boost 1.89+ compatibility**: Removed `system` component requirement on macOS
- **libconfig**: Installed and detected

## In Progress 🔄

### SCTP CMake Integration
- **Issue**: Multiple subdirectories call `find_package(SCTP)` and cache SCTP_LIBRARIES as NOTFOUND
- **Affected tests**: ngap_test, e2ap_test, rrc_nr_core_test
- **Solution Options**:
  1. Disable SCTP-dependent tests on macOS (recommended)
  2. Create INTERFACE library for sctp_stub
  3. Patch each test's CMakeLists.txt to conditionally link SCTP

## Pending 📋

### Runtime Testing
- [ ] Test utun device creation
- [ ] Test IPv4/IPv6 address assignment
- [ ] Test srsUE connection to srsENB (ZMQ mode)
- [ ] Verify PDN connectivity

### Documentation
- [ ] Update main MACOS_PORT.md with srsUE section
- [ ] Add srsUE build instructions
- [ ] Document limitations (SCTP features unavailable)

## Known Limitations

1. **SCTP**: Not available on macOS (all SCTP functions return ENOTSUP)
2. **Namespace (netns)**: `setns()` stubbed out (not supported on macOS)
3. **Some tests disabled**: Tests requiring SCTP will need to be skipped on macOS

## Build Instructions

```bash
cd srsRAN_4G
rm -rf build && mkdir build && cd build

PKG_CONFIG_PATH="/opt/homebrew/opt/mbedtls@2/lib/pkgconfig:$PKG_CONFIG_PATH" \
cmake .. \
  -DENABLE_WERROR=OFF \
  -DENABLE_SRSEPC=OFF \
  -DENABLE_UE=ON

# Note: Currently fails at CMake generation due to SCTP_LIBRARIES issue
# Workaround: Disable ngap_test, e2ap_test, rrc_nr_core_test

make srsue -j4
```

## Next Steps

1. **Fix SCTP CMake integration** - Add conditional test building
2. **Test build** - Verify srsue binary builds successfully  
3. **Runtime validation** - Test with actual utun devices
4. **Update documentation** - Merge into main MACOS_PORT.md

