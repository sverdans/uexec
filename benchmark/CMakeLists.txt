set(BOOST_INCLUDE_LIBRARIES asio program_options)
FetchContent_Declare(boost SYSTEM
    URL https://github.com/boostorg/boost/releases/download/boost-1.90.0/boost-1.90.0-cmake.zip
    URL_HASH SHA256=89dc8dbdd61b0212dfff5286a07227cc40d0243f344037739b7c7f7f4a6c3584
    DOWNLOAD_EXTRACT_TIMESTAMP ON)
FetchContent_MakeAvailable(boost)

#-----------------------------
# asio
#-----------------------------

add_library(asio_epoll INTERFACE)

target_link_libraries(asio_epoll INTERFACE Boost::asio)

add_library(asio_uring INTERFACE)

target_compile_definitions(asio_uring INTERFACE BOOST_ASIO_HAS_IO_URING BOOST_ASIO_DISABLE_EPOLL)

target_link_libraries(asio_uring INTERFACE Boost::asio uring::uring)

#-----------------------------
# benchmark_common
#-----------------------------

add_library(benchmark_common INTERFACE)

find_package(Threads REQUIRED)

target_include_directories(benchmark_common INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(benchmark_common INTERFACE
    Threads::Threads
    Boost::program_options
    uexec)

#-----------------------------
# generator
#-----------------------------

add_executable(benchmark tcp_generator_asio.cpp)

target_include_directories(benchmark PRIVATE "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(benchmark PRIVATE benchmark_common asio_epoll)

#-----------------------------
# tcp_echo_uexec
#-----------------------------

add_executable(tcp_echo_uexec tcp_echo_uexec.cpp)

target_link_libraries(tcp_echo_uexec PRIVATE benchmark_common asio_epoll)

#-----------------------------
# tcp_echo_asio
#-----------------------------

add_executable(tcp_echo_asio_epoll tcp_echo_asio.cpp)

target_link_libraries(tcp_echo_asio_epoll PRIVATE benchmark_common asio_epoll)

add_executable(tcp_echo_asio_uring tcp_echo_asio.cpp)

target_link_libraries(tcp_echo_asio_uring PRIVATE benchmark_common asio_uring)
