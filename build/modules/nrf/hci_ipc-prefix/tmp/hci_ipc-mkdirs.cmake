# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/ncs/v3.4.0/zephyr/samples/bluetooth/hci_ipc")
  file(MAKE_DIRECTORY "C:/ncs/v3.4.0/zephyr/samples/bluetooth/hci_ipc")
endif()
file(MAKE_DIRECTORY
  "D:/NRF_prjetcts/nrf5340_vario/build/hci_ipc"
  "D:/NRF_prjetcts/nrf5340_vario/build/modules/nrf/hci_ipc-prefix"
  "D:/NRF_prjetcts/nrf5340_vario/build/modules/nrf/hci_ipc-prefix/tmp"
  "D:/NRF_prjetcts/nrf5340_vario/build/modules/nrf/hci_ipc-prefix/src/hci_ipc-stamp"
  "D:/NRF_prjetcts/nrf5340_vario/build/modules/nrf/hci_ipc-prefix/src"
  "D:/NRF_prjetcts/nrf5340_vario/build/modules/nrf/hci_ipc-prefix/src/hci_ipc-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/NRF_prjetcts/nrf5340_vario/build/modules/nrf/hci_ipc-prefix/src/hci_ipc-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/NRF_prjetcts/nrf5340_vario/build/modules/nrf/hci_ipc-prefix/src/hci_ipc-stamp${cfgdir}") # cfgdir has leading slash
endif()
