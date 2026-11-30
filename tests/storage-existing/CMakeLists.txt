cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(mender_existing_storage_test)
if(NOT CONFIG_BOARD_NATIVE_SIM)
  message(FATAL_ERROR "Destructive simulated fixtures: native_sim only")
endif()
if(NOT MENDER_TEST_CJSON_INCLUDE AND DEFINED ZEPHYR_CJSON_MODULE_DIR)
  set(MENDER_TEST_CJSON_INCLUDE ${ZEPHYR_CJSON_MODULE_DIR}/cJSON)
endif()
if(NOT EXISTS "${MENDER_TEST_CJSON_INCLUDE}/cJSON.c")
  message(FATAL_ERROR "Select an existing cJSON checkout; do not download dependencies")
endif()
get_filename_component(mender_root ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
target_sources(app PRIVATE src/main.c
  ${mender_root}/src/platform/storage/zephyr/nvs/storage.c
  ${mender_root}/src/core/deployment-data.c
  ${mender_root}/src/core/alloc.c
  ${MENDER_TEST_CJSON_INCLUDE}/cJSON.c)
target_include_directories(app PRIVATE ${mender_root}/include
  ${mender_root}/src/include ${MENDER_TEST_CJSON_INCLUDE})
# Explicit fixture config: the module's full product Kconfig is not exercised.
target_compile_definitions(app PRIVATE
  CONFIG_MENDER_STORAGE_PARTITION_STORAGE_PARTITION=1
  CONFIG_MENDER_STORAGE_NVS_SECTOR_COUNT=2
  CONFIG_MENDER_STORAGE_NVS_MOUNT_EXISTING_ONLY=1
  CONFIG_MENDER_DEPLOYMENT_LOGS=1
  CONFIG_MENDER_STORAGE_DEPLOYMENT_LOGS_SECTORS=2
  CONFIG_MENDER_STORAGE_DEPLOYMENT_DATA_CRC=1
  CONFIG_MENDER_LOG_LEVEL=0)
