cmake_minimum_required(VERSION 3.16)
project(DialogBot CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Dependencies via FetchContent
include(FetchContent)

# nlohmann/json
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

# tgbot-cpp
FetchContent_Declare(
    tgbot
    GIT_REPOSITORY https://github.com/reo7sp/tgbot-cpp.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(tgbot)

find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Boost REQUIRED COMPONENTS system)
find_package(Threads REQUIRED)

add_executable(dialog_bot
    src/main.cpp
    src/openai_client.cpp
    src/dialog_analyzer.cpp
    src/bot_handler.cpp
)

target_include_directories(dialog_bot PRIVATE
    include
    ${CURL_INCLUDE_DIRS}
)

target_link_libraries(dialog_bot PRIVATE
    TgBot
    nlohmann_json::nlohmann_json
    ${CURL_LIBRARIES}
    OpenSSL::SSL
    OpenSSL::Crypto
    Boost::system
    Threads::Threads
)
