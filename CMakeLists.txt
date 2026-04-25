cmake_minimum_required(VERSION 3.20)
project(UniquePtr LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(my_unique_ptr src/main.cpp)

target_include_directories(my_unique_ptr PRIVATE include)

string(REGEX REPLACE "/W[0-4]" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

target_compile_options(my_unique_ptr PRIVATE
	$<$<CXX_COMPILER_ID:MSVC>:/W4;/WX;/EHsc;/utf-8>	
	$<$<CXX_COMPILER_ID:GNU>:-Wall;-Wextra;-Werror;-pedantic>
	$<$<CXX_COMPILER_ID:Clang>:-Wall;-Wextra;-Werror;-pedantic>

	$<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>:/fsanitize=address>
	$<$<AND:$<CXX_COMPILER_ID:GNU>,$<CONFIG:Debug>>:-fsanitize=address;-fsanitize=undefined>
	$<$<AND:$<CXX_COMPILER_ID:Clang>,$<CONFIG:Debug>>:-fsanitize=address;-fsanitize=undefined>
)

if(MSVC)
	target_compile_definitions(my_unique_ptr PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()