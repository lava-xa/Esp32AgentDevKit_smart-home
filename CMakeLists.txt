# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.5)

add_definitions(-DLV_MEM_SIZE=52000)
add_definitions(-DCONFIG_LV_MEM_POOL_ALLOC=malloc)

# if(EXISTS ${CMAKE_SOURCE_DIR}/QMSD-ESP32-BSP)
#     set(ENV{QMSD_8MS_PATH} ${CMAKE_SOURCE_DIR}/QMSD-ESP32-BSP)
# elseif(NOT DEFINED ENV{QMSD_8MS_PATH})
set(ENV{QMSD_8MS_PATH} ./qmsd-esp32-bsp)
# endif()

if(NOT DEFINED ENV{ADF_PATH})
    set(ENV{ADF_PATH} "~/esp/esp-adf")
endif()

include($ENV{ADF_PATH}/CMakeLists.txt)
include($ENV{QMSD_8MS_PATH}/component.cmake)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(Esp32AgentDevKit)

# MultiNet6/7 command tables are packed into the speech-model partition. Keep
# the local Home Assistant/timer grammar here instead of modifying global ESP-ADF
# installation, then repack the generated model image before build/flash.
if(TARGET srmodels_bin)
    idf_build_get_property(timer_model_build_dir BUILD_DIR)
    set(timer_commands_file
        "${CMAKE_SOURCE_DIR}/main/timer_commands_cn.txt")
    set(timer_model_image
        "${timer_model_build_dir}/srmodels/srmodels.bin")
    set(timer_model_stamp
        "${timer_model_build_dir}/srmodels/timer_commands.stamp")
    set(timer_model_packer
        "$ENV{ADF_PATH}/components/esp-sr/model/pack_model.py")

    add_custom_command(
        OUTPUT "${timer_model_stamp}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${timer_commands_file}"
                "${timer_model_build_dir}/srmodels/fst/commands_cn.txt"
        COMMAND ${PYTHON} "${timer_model_packer}"
                -m "${timer_model_build_dir}/srmodels"
                -o srmodels.bin
        COMMAND ${CMAKE_COMMAND} -E touch "${timer_model_stamp}"
        DEPENDS srmodels_bin "${timer_model_image}" "${timer_commands_file}"
        COMMENT "Packing local 1-60 minute MultiNet commands"
        VERBATIM)
    add_custom_target(timer_srmodels ALL DEPENDS "${timer_model_stamp}")
    add_dependencies(flash timer_srmodels)
endif()
