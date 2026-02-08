#
# Copyright 2013-2023 Software Radio Systems Limited
#
# This file is part of srsRAN
#
# srsRAN is free software: you can redistribute it and/or modify
# it under the terms of the GNU Affero General Public License as
# published by the Free Software Foundation, either version 3 of
# the License, or (at your option) any later version.
#
# srsRAN is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU Affero General Public License for more details.
#
# A copy of the GNU Affero General Public License can be found in
# the LICENSE file in the top-level directory of this distribution
# and at http://www.gnu.org/licenses/.
#

# - Try to find sctp (or usrsctp on macOS)
#
# Once done this will define
#  SCTP_FOUND        - System has sctp
#  SCTP_INCLUDE_DIRS - The sctp include directories
#  SCTP_LIBRARIES    - The sctp library

FIND_PACKAGE(PkgConfig REQUIRED)

# Try kernel SCTP first
PKG_CHECK_MODULES(PC_SCTP sctp)

FIND_PATH(
    SCTP_INCLUDE_DIRS
    NAMES netinet/sctp.h
    HINTS ${PC_SCTP_INCLUDEDIR}
          ${CMAKE_INSTALL_PREFIX}/include
    PATHS /usr/local/include
          /usr/include
)

FIND_LIBRARY(
    SCTP_LIBRARIES
    NAMES sctp
    HINTS ${PC_SCTP_LIBDIR}
          ${CMAKE_INSTALL_PREFIX}/lib
          ${CMAKE_INSTALL_PREFIX}/lib64
    PATHS /usr/local/lib
          /usr/local/lib64
          /usr/lib
          /usr/lib64
          /usr/lib/x86_64-linux-gnu/
)

# If not found, try usrsctp (userspace SCTP for macOS)
if(NOT SCTP_LIBRARIES)
    PKG_CHECK_MODULES(PC_USRSCTP usrsctp)

    FIND_PATH(
        SCTP_INCLUDE_DIRS
        NAMES usrsctp.h
        HINTS ${PC_USRSCTP_INCLUDEDIR}
              /opt/homebrew/include
              ${CMAKE_INSTALL_PREFIX}/include
        PATHS /usr/local/include
              /usr/include
    )

    FIND_LIBRARY(
        SCTP_LIBRARIES
        NAMES usrsctp
        HINTS ${PC_USRSCTP_LIBDIR}
              /opt/homebrew/lib
              ${CMAKE_INSTALL_PREFIX}/lib
        PATHS /usr/local/lib
              /usr/lib
    )
endif()

message(STATUS "SCTP LIBRARIES: " ${SCTP_LIBRARIES})
message(STATUS "SCTP INCLUDE DIRS: " ${SCTP_INCLUDE_DIRS})

# On macOS without kernel SCTP, use a stub library
if(APPLE AND NOT SCTP_LIBRARIES)
    message(STATUS "SCTP not found on macOS - using stub implementation")
    # The sctp_stub target will be defined in lib/src/common/CMakeLists.txt
    # We can't reference it yet (it hasn't been built), but we'll set it here
    # and lib/src/common/CMakeLists.txt will create the actual target
    set(SCTP_LIBRARIES "sctp_stub")
    set(SCTP_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/lib/include/srsran/common")
    set(SCTP_FOUND TRUE)
else()
    INCLUDE(FindPackageHandleStandardArgs)
    FIND_PACKAGE_HANDLE_STANDARD_ARGS(SCTP DEFAULT_MSG SCTP_LIBRARIES SCTP_INCLUDE_DIRS)
endif()

# Don't mark as advanced on macOS with stub, since it's a target name not a path
if(NOT APPLE OR SCTP_LIBRARIES MATCHES "^/")
    MARK_AS_ADVANCED(SCTP_LIBRARIES SCTP_INCLUDE_DIRS)
endif()
