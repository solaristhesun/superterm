cmake_minimum_required(VERSION 3.16)

project(superterm)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find includes in corresponding build directories
set(CMAKE_INCLUDE_CURRENT_DIR ON)
# Instruct CMake to run moc automatically when needed
set(CMAKE_AUTOMOC ON)
# Create code from a list of Qt designer ui files
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Core Gui Widgets Network SerialPort LinguistTools REQUIRED)

# Populate a CMake variable with the sources
set(superterm_SRCS
	contrib/waitingspinnerwidget/waitingspinnerwidget.cpp
	contrib/singleapplication/singleapplication.cpp
    src/session/session.cpp
    src/session/serializableobject.cpp
    src/ipc/message.cpp
	src/ipc/messagecodec.cpp
	src/ui/widgets/clickablelabel.cpp
	src/ui/widgets/colorswatchbutton.cpp
	src/ui/consoletabbar.cpp
	src/ui/consoletabmenu.cpp
	src/ui/consoleview/consoleview.cpp
	src/ui/consoleview/consolelineitemdelegate.cpp
	src/ui/statusbarframe.ui
	src/ui/logfilepanel.cpp
	src/ui/renametabframe.ui
	src/ui/consoletabfactory.cpp
	src/ui/connectionbar.cpp
	src/ui/portscombobox.cpp
	src/ui/consoletab.cpp
	src/ui/statusbarframe.cpp
	src/ui/mainwindow.ui
	src/ui/consoletab.ui
	src/ui/consoleview/consoleview.ui
	src/ui/portitemdelegate.cpp
	src/ui/portitemview.cpp
	src/ui/portitemview.ui
	src/ui/notificationbar.ui
	src/ui/notificationbar.cpp
	src/ui/highlightingsframe.cpp
	src/ui/highlightingitemdelegate.cpp
	src/ui/renametabframe.cpp
	src/ui/connectionbar.ui
	src/ui/logfilepanel.ui
	src/ui/consoletabwidget.cpp
	src/ui/mainwindow.cpp
	src/ui/highlightingsframe.ui
	src/misc/defaultsettings.cpp
	src/misc/globals.cpp
	src/misc/softwareversion.cpp
	src/misc/updatechecker.cpp
	src/misc/uniqueidentifier.cpp
	src/main.cpp
	src/serial/portenumerator.cpp
	src/serial/portendpoint.cpp
	src/serial/serialportinfo.cpp
	src/serial/portapplication.cpp
	src/serial/mockportapp.cpp
	src/serial/portobserver.cpp
	src/models/consolelinebuffer.cpp
	src/models/consoleline.cpp
	src/models/highlightingsmodel.cpp
	src/models/highlightingpresets.cpp
	superterm.qrc
	superterm.qss
)
execute_process(
    COMMAND git rev-list --count HEAD
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE REVISION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE GIT_RESULT
    ERROR_QUIET
)
if(NOT GIT_RESULT EQUAL 0 OR REVISION STREQUAL "")
    set(REVISION 0)
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/superterm.pro")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/superterm.pro" version_line
    REGEX "^SUPERTERM_VERSION[ \t]*=" LIMIT_COUNT 1)
if(NOT version_line)
    message(FATAL_ERROR "SUPERTERM_VERSION is missing from superterm.pro")
endif()
string(REGEX REPLACE "^SUPERTERM_VERSION[ \t]*=[ \t]*" "" SUPERTERM_VERSION "${version_line}")

add_executable(superterm WIN32 ${superterm_SRCS})
target_include_directories(superterm PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} src contrib)
target_compile_definitions(superterm PRIVATE
    REVISION=${REVISION}
    SUPERTERM_VERSION=${SUPERTERM_VERSION}
    QAPPLICATION_CLASS=QApplication
)
target_link_libraries(superterm PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network Qt6::SerialPort
)
if(WIN32)
    target_sources(superterm PRIVATE superterm.rc)
endif()
qt_add_translations(superterm TS_FILES languages/superterm_de.ts RESOURCE_PREFIX "/i18n")
