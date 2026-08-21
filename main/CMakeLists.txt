

# spiffs_create_partition_image(storage ../spiffs FLASH_IN_PROJECT)


# SET(SOURCES screens/ui_Screen1.c
#     ui.c
#     ui_helpers.c)

# add_library(ui ${SOURCES})


#set(COMPONENT_ADD_INCLUDEDIRS .)

# ESP-IDF evaluates component CMake files once in script mode to discover
# requirements. CONFIGURE_DEPENDS is unavailable there, but should be enabled
# for the real configure so source additions/removals after a branch switch are
# detected automatically.
if(CMAKE_SCRIPT_MODE_FILE)
    file(GLOB_RECURSE SOURCES_C "*.c")
    file(GLOB_RECURSE SOURCES_CPP "*.cpp")
else()
    file(GLOB_RECURSE SOURCES_C CONFIGURE_DEPENDS "*.c")
    file(GLOB_RECURSE SOURCES_CPP CONFIGURE_DEPENDS "*.cpp")
endif()

idf_component_register(
    SRCS ${SOURCES_C} ${SOURCES_CPP} 
    INCLUDE_DIRS "."
    EMBED_FILES "logo_rgb565.bin" "wake_prompt.g711a" )

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fPIC -Wno-unused-variable -Wfatal-errors -Wno-incompatible-pointer-types -Wno-int-conversion -Wno-format -Wno-implicit-function-declaration -Wno-pointer-sign -Wno-double-promotion  -Wno-unused-value -Wno-switch -Wno-return-type -g -O3")  

    
# spiffs_create_partition_image(storage ../spiffs FLASH_IN_PROJECT)

# 添加包含路径
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/volc_rtc_sdk/include)
