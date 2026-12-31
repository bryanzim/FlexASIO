# /std:c++latest and /std:clatest are the newest modes MSVC and this clang-cl share.
# Named /std:c++23 is ignored by clang-cl 22, and MSVC has no /std:c23 or /std:c++26.

include_guard(GLOBAL)

if(NOT MSVC)
    return()
endif()

set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(
    "$<$<COMPILE_LANGUAGE:C>:/std:clatest>"
    "$<$<COMPILE_LANGUAGE:CXX>:/std:c++latest>"
    "$<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>"
)

message(STATUS "FlexASIO C standard: /std:clatest")
message(STATUS "FlexASIO C++ standard: /std:c++latest")
