cmake_minimum_required(VERSION 3.16)

project(PacketSniffer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/ui")
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

# Ruta a las bibliotecas de Npcap (soporta .lib para MSVC y lib*.a para MinGW)
set(NPCAP_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Libraries/npcap-sdk-1.13/Lib/x64")
find_library(WPCAP_LIB NAMES wpcap libwpcap PATHS "${NPCAP_LIB_DIR}" NO_DEFAULT_PATH REQUIRED)
find_library(PACKET_LIB NAMES Packet libPacket PATHS "${NPCAP_LIB_DIR}" NO_DEFAULT_PATH REQUIRED)
set(PCAP_LIBS ${WPCAP_LIB} ${PACKET_LIB})

# Archivos fuente
set(PROJECT_SOURCES
    src/main.cpp
    src/packet.cpp
    src/packet_capture_worker.cpp
    src/packet_table_model.cpp
    src/packets_window.cpp
    include/packet.h
    include/packet_capture_worker.h
    include/packet_table_model.h
    include/packets_window.h
    ui/packets_window.ui
    resources/resources.qrc
)


if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(PacketSniffer
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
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

# Rutas a los encabezados del proyecto y de Npcap
target_include_directories(PacketSniffer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/npcap-sdk-1.13/Include
)

# Enlazar con la librería Npcap y Qt
target_link_libraries(PacketSniffer PRIVATE ${PCAP_LIBS} Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Network)
if(WIN32)
    target_link_libraries(PacketSniffer PRIVATE ws2_32)
endif()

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
