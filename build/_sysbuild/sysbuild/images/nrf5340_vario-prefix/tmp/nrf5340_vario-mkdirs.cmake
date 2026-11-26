# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "D:/NRF_prjetcts/nrf5340_vario")
  file(MAKE_DIRECTORY "D:/NRF_prjetcts/nrf5340_vario")
endif()
file(MAKE_DIRECTORY
  "D:/NRF_prjetcts/nrf5340_vario/build/nrf5340_vario"
  "D:/NRF_prjetcts/nrf5340_vario/build/_sysbuild/sysbuild/images/nrf5340_vario-prefix"
  "D:/NRF_prjetcts/nrf5340_vario/build/_sysbuild/sysbuild/images/nrf5340_vario-prefix/tmp"
  "D:/NRF_prjetcts/nrf5340_vario/build/_sysbuild/sysbuild/images/nrf5340_vario-prefix/src/nrf5340_vario-stamp"
  "D:/NRF_prjetcts/nrf5340_vario/build/_sysbuild/sysbuild/images/nrf5340_vario-prefix/src"
  "D:/NRF_prjetcts/nrf5340_vario/build/_sysbuild/sysbuild/images/nrf5340_vario-prefix/src/nrf5340_vario-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/NRF_prjetcts/nrf5340_vario/build/_sysbuild/sysbuild/images/nrf5340_vario-prefix/src/nrf5340_vario-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/NRF_prjetcts/nrf5340_vario/build/_sysbuild/sysbuild/images/nrf5340_vario-prefix/src/nrf5340_vario-stamp${cfgdir}") # cfgdir has leading slash
endif()
