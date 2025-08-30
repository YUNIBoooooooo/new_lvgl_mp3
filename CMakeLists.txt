# For more information about build system see
# https://docs.espressif.com/projects/esp-idf/en/latest/api-guides/build-system.html
# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(new_lvgl_mp3)

# 创建SPIFFS分区镜像，包含spiffs目录中的所有文件
# 注意：路径相对于项目根目录
spiffs_create_partition_image(storage spiffs FLASH_IN_PROJECT)

