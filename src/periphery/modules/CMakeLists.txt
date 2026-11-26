#
# Copyright (c) 2022 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

target_sources(app PRIVATE
	       ${CMAKE_CURRENT_SOURCE_DIR}/audio_i2s.c
)

# if (CONFIG_AUDIO_DFU_ENABLE)
# 	target_sources(app PRIVATE
# 			    ${CMAKE_CURRENT_SOURCE_DIR}/dfu_entry.c
# 	)
# endif()
