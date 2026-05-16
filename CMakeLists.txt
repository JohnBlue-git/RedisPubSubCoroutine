cmake_minimum_required(VERSION 3.24) # Requires 3.24+ for FetchContent dependency providers
project(RedisVarlinkSystem CXX)

# Force modern C++20 for Coroutine support
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
include(ExternalProject)
find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)

# 1. ATTEMPT TO FIND LOCAL BOOST FIRST
find_package(Boost 1.82.0 QUIET COMPONENTS system)

# 2. AUTOMATIC INSTALLATION: If Boost is not found, fetch it from GitHub
if(NOT Boost_FOUND)
    message(STATUS "Boost not found on host. Downloading and installing via FetchContent...")
    
    # Fetch official Boost source archive and use it as header-only includes.
    # This avoids relying on platform-specific preinstalled Boost packages.
    FetchContent_Declare(
        boost
        URL https://archives.boost.io/release/1.85.0/source/boost_1_85_0.tar.gz
    )
    
    FetchContent_MakeAvailable(boost)
endif()

# 2b. ATTEMPT TO FIND LOCAL REDIS SERVER; OTHERWISE BUILD IT LOCALLY
find_program(REDIS_SERVER_EXECUTABLE redis-server)

if(REDIS_SERVER_EXECUTABLE)
    message(STATUS "Found redis-server on host: ${REDIS_SERVER_EXECUTABLE}")
else()
    message(STATUS "redis-server not found on host. Building Redis via ExternalProject...")

    ExternalProject_Add(
        redis_external
        URL https://download.redis.io/releases/redis-7.2.5.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        CONFIGURE_COMMAND ""
        BUILD_IN_SOURCE 1
        BUILD_COMMAND make MALLOC=libc
        INSTALL_COMMAND ""
    )

    ExternalProject_Get_Property(redis_external SOURCE_DIR)
    set(REDIS_SERVER_EXECUTABLE ${SOURCE_DIR}/src/redis-server)

    add_custom_target(redis_server_build
        DEPENDS redis_external
    )
endif()

add_custom_target(run_redis
    COMMAND ${REDIS_SERVER_EXECUTABLE} --port 6379
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    USES_TERMINAL
    COMMENT "Starting Redis server on port 6379"
)

if(TARGET redis_server_build)
    add_dependencies(run_redis redis_server_build)
endif()

# 3. CONFIGURE BINARY TARGETS

# --- Producer Target ---
add_executable(producer producer.cpp)
target_link_libraries(producer PRIVATE Threads::Threads OpenSSL::SSL OpenSSL::Crypto)
if(TARGET Boost::system)
    # If system Boost provides a compiled system target, link it.
    target_link_libraries(producer PRIVATE Boost::system)
endif()
if(Boost_FOUND)
    target_include_directories(producer PRIVATE ${Boost_INCLUDE_DIRS})
else()
    target_include_directories(producer PRIVATE ${boost_SOURCE_DIR})
endif()

# --- Consumer Target ---
add_executable(consumer consumer.cpp)
target_link_libraries(consumer PRIVATE Threads::Threads OpenSSL::SSL OpenSSL::Crypto)
if(TARGET Boost::system)
    target_link_libraries(consumer PRIVATE Boost::system)
endif()
if(Boost_FOUND)
    target_include_directories(consumer PRIVATE ${Boost_INCLUDE_DIRS})
else()
    target_include_directories(consumer PRIVATE ${boost_SOURCE_DIR})
endif()

# 4. EXECUTABLE STATUS MESSAGE
message(STATUS "Configured Targets: producer, consumer, run_redis")
