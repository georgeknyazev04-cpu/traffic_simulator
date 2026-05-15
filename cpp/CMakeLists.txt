cmake_minimum_required(VERSION 3.10)
project(TrafficSimulator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Принудительное использование компилятора GCC
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(WARNING "Рекомендуется использовать компилятор GCC (текущий: ${CMAKE_CXX_COMPILER_ID})")
endif()

add_executable(traffic_sim main.cpp)

