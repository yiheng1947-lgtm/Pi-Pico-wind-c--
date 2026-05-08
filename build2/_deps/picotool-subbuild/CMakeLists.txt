# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.17.2)

# We name the project and the target for the ExternalProject_Add() call
# to something that will highlight to the user what we are working on if
# something goes wrong and an error message is produced.

project(picotool-populate NONE)

include(ExternalProject)
ExternalProject_Add(picotool-populate
                     "GIT_REPOSITORY" "https://github.com/raspberrypi/picotool.git" "GIT_TAG" "2.2.0"
                    SOURCE_DIR          "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build2/_deps/picotool-src"
                    BINARY_DIR          "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build2/_deps/picotool-build"
                    CONFIGURE_COMMAND   ""
                    BUILD_COMMAND       ""
                    INSTALL_COMMAND     ""
                    TEST_COMMAND        ""
                    USES_TERMINAL_DOWNLOAD  YES
                    USES_TERMINAL_UPDATE    YES
)
