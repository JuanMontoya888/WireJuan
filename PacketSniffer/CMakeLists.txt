cmake_minimum_required(VERSION 3.16)

project(PacketSniffer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

# Ruta a los archivos de encabezado de Npcap
include_directories(${CMAKE_SOURCE_DIR}/Libraries/npcap-sdk-1.13/Include)

# Ruta a las bibliotecas de Npcap (ajusta dependiendo de la arquitectura: x86 o x64)
set(PCAP_LIBS
    ${CMAKE_SOURCE_DIR}/Libraries/npcap-sdk-1.13/Lib/x64/wpcap.lib
    ${CMAKE_SOURCE_DIR}/Libraries/npcap-sdk-1.13/Lib/x64/Packet.lib
)

# Archivos fuente
set(PROJECT_SOURCES
    main.cpp
    resources.hpp
    capture_packets.h capture_packets.cpp
    packet.h packet.cpp
    packets_window.h packets_window.cpp packets_window.ui
    print_packets.h print_packets.cpp
)


if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(PacketSniffer
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        resources.hpp
        capture_packets.h capture_packets.cpp
        packet.h packet.cpp
        packets_window.h packets_window.cpp packets_window.ui
        print_packets.h print_packets.cpp
        resources.qrc
    )
else()
    if(ANDROID)
        add_library(PacketSniffer SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(PacketSniffer
            ${PROJECT_SOURCES}
        )
    endif()
endif()

# Enlazar con la librería Npcap y Qt
target_link_libraries(PacketSniffer PRIVATE ${PCAP_LIBS} Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Network)

# Propiedades adicionales para macOS/Windows
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.PacketSniffer)
endif()
set_target_properties(PacketSniffer PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS PacketSniffer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(PacketSniffer)
endif()
