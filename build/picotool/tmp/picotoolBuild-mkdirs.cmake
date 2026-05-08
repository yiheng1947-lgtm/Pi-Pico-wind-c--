# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/_deps/picotool-src")
  file(MAKE_DIRECTORY "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/_deps/picotool-src")
endif()
file(MAKE_DIRECTORY
  "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/_deps/picotool-build"
  "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/_deps"
  "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/picotool/tmp"
  "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/picotool/src/picotoolBuild-stamp"
  "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/picotool/src"
  "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/picotool/src/picotoolBuild-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/picotool/src/picotoolBuild-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/001_AI Code workshop/001_Three mode handheld measuring instrument/01_Programme/Pi Pico_omron_c++/build/picotool/src/picotoolBuild-stamp${cfgdir}") # cfgdir has leading slash
endif()
