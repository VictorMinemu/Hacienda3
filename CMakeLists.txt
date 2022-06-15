cmake_minimum_required(VERSION 3.16.3)
project(Hacienda3)

set(CMAKE_CXX_STANDARD 20)

add_compile_options(-m64)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/Include)

## Rest-CPP INTX & RAPIDJSON

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Include/rest-cpp/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Include/rapidjson)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Include/baseconverter)





add_executable(Hacienda3 main.cpp
        Include/rest-cpp/src/ChunkedReaderImpl.cpp Include/rest-cpp/src/ChunkedWriterImpl.cpp Include/rest-cpp/src/ConnectionImpl.h Include/rest-cpp/src/ConnectionPoolImpl.cpp Include/rest-cpp/src/DataReaderStream.cpp Include/rest-cpp/src/IoReaderImpl.cpp Include/rest-cpp/src/IoWriterImpl.cpp Include/rest-cpp/src/NoBodyReaderImpl.cpp Include/rest-cpp/src/PlainReaderImpl.cpp Include/rest-cpp/src/PlainWriterImpl.cpp Include/rest-cpp/src/ReplyImpl.cpp Include/rest-cpp/src/ReplyImpl.h Include/rest-cpp/src/RequestBodyFileImpl.cpp Include/rest-cpp/src/RequestBodyStringImpl.cpp Include/rest-cpp/src/RequestImpl.cpp Include/rest-cpp/src/RestClientImpl.cpp Include/rest-cpp/src/SocketImpl.h Include/rest-cpp/src/TlsSocketImpl.h Include/rest-cpp/src/TlsSocketImpl.h Include/rest-cpp/src/Url.cpp Include/rest-cpp/src/url_encode.cpp
        Include/baseconverter/baseconverter.cpp Include/baseconverter/baseconverter.h

        Utils/PolyHex.cpp Utils/PolyHex.h Utils/WS/WebSocket.cpp Utils/WS/WebSocket.h Controllers/Excahnge/Excahnge_base.h Controllers/Excahnge/smart_contract/Uniswap.cpp Controllers/Excahnge/smart_contract/Uniswap.h Controllers/PairData/PairData.cpp Controllers/PairData/PairData.h Structs/Pair.h Structs/Path.h Controllers/WebSocket/wsHandler.cpp Controllers/WebSocket/wsHandler.h Controllers/Config/Config.cpp Controllers/Config/Config.h Controllers/Http/Http.cpp Controllers/Http/Http.h Structs/Global.h Structs/Transaction.h Utils/StringConverter/StringConverter.cpp Utils/StringConverter/StringConverter.h global.h Utils/SafeQueue/SafeQueue.h Controllers/Transactions/Transactions.cpp Controllers/Transactions/Transactions.h Controllers/PairServer/PairServer.h Controllers/PairServer/PairServer.cpp Controllers/Wallet/Wallet.cpp Controllers/Wallet/Wallet.h Utils/DataSaver/DataSaver.h Utils/ArrayHelper.h Controllers/Gas/Gas.cpp Controllers/Gas/Gas.h Controllers/Attack/Attack.cpp Controllers/Attack/Attack.h Controllers/Heartbeat/Heartbeat.cpp Controllers/Heartbeat/Heartbeat.h)






#Windows
if(CMAKE_HOST_WIN32)
    set(Boost_USE_STATIC_LIBS ON)
    set(Boost_USE_MULTITHREADED ON)
    set(Boost_USE_STATIC_RUNTIME ON)
    find_package(Boost COMPONENTS random filesystem regex coroutine system thread)

    if(Boost_FOUND)
        include_directories(${Boost_INCLUDE_DIRS})
        #add_executable(Hacienda3 main.cpp flow.cpp WebSocket.cpp)
        #target_link_libraries(Hacienda3 )
    endif()

   # find_package(jsoncpp CONFIG REQUIRED)
    find_package(websocketpp CONFIG REQUIRED)
    find_package(OpenSSL REQUIRED)



    #MPIR:
    INCLUDE_DIRECTORIES(C:/src/vcpkg/packages/mpir_x86-windows/include)
    LINK_DIRECTORIES(C:/src/vcpkg/packages/mpir_x86-windows/lib)

    file(GLOB LIBRARIES "C:/src/vcpkg/packages/mpir_x86-windows/lib/*.lib")
    message("LIBRARIES = ${LIBRARIES}")




    target_link_libraries(Hacienda3 PRIVATE websocketpp::websocketpp ${Boost_LIBRARIES} OpenSSL::SSL OpenSSL::Crypto ${LIBRARIES})

    #Otros
    #Añade OpenSSL
elseif(CMAKE_HOST_APPLE)


    ## Boost
    INCLUDE_DIRECTORIES(/usr/local/Cellar/boost/1.78.0_1/include)
    LINK_DIRECTORIES(/usr/local/Cellar/boost/1.78.0_1/lib)

    file(GLOB LIBRARIES "/usr/local/Cellar/boost/1.78.0_1/lib/*.dylib")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})

    ## WebSocket++
    INCLUDE_DIRECTORIES(/usr/local/Cellar/websocketpp/0.8.2/include)
    LINK_DIRECTORIES(/usr/local/Cellar/websocketpp/0.8.2/lib)

    file(GLOB LIBRARIES "/usr/local/Cellar/websocketpp/0.8.2/lib/*.dylib")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})

    ## OpenSSL
    INCLUDE_DIRECTORIES(/usr/local/opt/openssl@3/include)
    LINK_DIRECTORIES(/usr/local/opt/openssl@3/lib)

    file(GLOB LIBRARIES "/usr/local/opt/openssl@3/lib/*.dylib")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})

    ## MPIR
    INCLUDE_DIRECTORIES(/usr/local/Cellar/mpir/3.0.0/include)
    LINK_DIRECTORIES(/usr/local/Cellar/mpir/3.0.0/lib)

    file(GLOB LIBRARIES "/usr/local/Cellar/mpir/3.0.0/lib/*.dylib")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})
elseif(CMAKE_HOST_UNIX)

    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release)
    endif()

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS} -g")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS} -O3")

    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")


    ## Boost
    INCLUDE_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/boost/1.78.0_1/include)
    LINK_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/boost/1.78.0_1/lib)

    file(GLOB LIBRARIES "/home/linuxbrew/.linuxbrew/Cellar/boost/1.78.0_1/lib/*.so")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})

    ## WebSocket++
    INCLUDE_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/websocketpp/0.8.2/include)
    LINK_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/websocketpp/0.8.2/lib)

    file(GLOB LIBRARIES "/home/linuxbrew/.linuxbrew/Cellar/websocketpp/0.8.2/lib/*.so")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})


    ## OpenSSL
    INCLUDE_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/openssl@3/3.0.3/include)
    LINK_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/openssl@3/3.0.3/lib)

    file(GLOB LIBRARIES "/home/linuxbrew/.linuxbrew/Cellar/openssl@3/3.0.3/lib/*.so")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})

    ##GMP

    INCLUDE_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/mpir/3.0.0/include)
    LINK_DIRECTORIES(/home/linuxbrew/.linuxbrew/Cellar/mpir/3.0.0/lib)

    file(GLOB LIBRARIES "/home/linuxbrew/.linuxbrew/Cellar/mpir/3.0.0/lib/*.so")
    message("LIBRARIES = ${LIBRARIES}")

    TARGET_LINK_LIBRARIES(Hacienda3 ${LIBRARIES})
endif()
