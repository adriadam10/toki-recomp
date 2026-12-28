cmake_minimum_required(VERSION 3.22)
project(toki-recomp C CXX)
include(arcade/arcade.cmake)

# The same program still writing to the board's memory (arcade/setup/translate.sh --chips), to compare: `live-chips` makes the picture
# as the chips did (tests/picture/compare.sh)
file(GLOB chips CONFIGURE_DEPENDS generated-chips/native_*.cpp)
if(chips)
  add_executable(live-chips EXCLUDE_FROM_ALL ${chips} arcade/board/machine.cpp runtime/board/board.cpp runtime/picture/drawings.cpp
                 tests/picture/chips.cpp arcade/tests/run/live.cpp)
  target_link_libraries(live-chips PRIVATE cpu)
  target_include_directories(live-chips PRIVATE runtime/board runtime/picture arcade/board arcade/tests/run tests/run)
  target_compile_definitions(live-chips PRIVATE TOKI_CHIPS)
  target_compile_options(live-chips PRIVATE -O1 -w)
endif()
