# 2023/07/04 15:47:47 (c) Aleksandr Shevchenko e-mail : Sasha7b9@tut.by
project (Linia2)

set(CMAKE_UNITY_BUILD ON)

set(CMAKE_UNITY_BUILD_BATCH_SIZE 20)

if(WIN32)

    include_directories(
        src
        arm64_plugs
        linux_plugs
        ../ThirdParty/wxWidgets/include
        ../ThirdParty/rapidjson/include
        ../generated/ThirdParty/lib/vc_x64_lib/mswu
    )

    link_directories(../generated/ThirdParty/lib/vc_x64_lib)

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -MP -Wall -std:c++23preview")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:WINDOWS /STACK:10000000")

    add_compile_options(
        # Обязательные
        /wd4265    # class has virtual functions, but its non-trivial destructor is not virtual
        /wd4355    # 'this' : used in base member initializer list
        /wd4514    # unreferenced inline function has been removed
        /wd4625    # copy constructor was implicitly defined as deleted
        /wd4623    # default constructor was implicitly defined as deleted
        /wd4626    # assignment operator was implicitly defined as deleted
        /wd4710    # function xxx not inlined
        /wd4711    # function xxx selected for automatic inline expansion
        /wd4820    # 'N' bytes padding added after data member
        /wd4865    # '<unnamed-enum-XXX>': the underlying type will change from 'int' to '__int64' when '/Zc:enumTypes' is specified on the command line
        /wd4868    # compiler may not enforce left-to-right evaluation order in a brace enclosed initializer list
        /wd5026    # move constructor was implicitly defined as deleted
        /wd5027    # move assignment operator was implicitly defined as deleted
        /wd5045    # Compiler will insert Spectre mitigation for memory load if /Qspectre switch specified
        /wd5039    # pointer or reference to potentially throwing function passed to extern C function under -EHc. Undefined behavor may occur if this function throws an exception
        /wd5204    # 'xxx': class has virtual functions, but its trivial destructor is not virtual
    )

else()

    include_directories(
         ./src
        ../ThirdParty/wxWidgets/include
        ../ThirdParty/rapidjson/include
        ../generated/wxWidgets/lib/wx/include/gtk3-unicode-static-3.3
    )

    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
        include_directories(
            ../generated/wxWidgets/lib/wx/include/gtk3-unicode-static-3.3
        )
    else()
        include_directories(
            arm64_plugs
        )
    endif()

    link_directories(
        ../generated/wxWidgets/lib
    )

    add_definitions(-D__WXGTK__ -D__WXGTK3__ -D_FILE_OFFSET_BITS=64)

endif()

add_definitions(-DOPT_GENERIC)

file(GLOB RESOURCES                     resources/*.*)
file(GLOB SRC                           src/*.h src/*.cpp)
file(GLOB COMMUNICATOR                  src/Communicator/*.*)
file(GLOB COMMUNICATOR_CLIENTHTTP       src/Communicator/ClientHTTP/*.*)
file(GLOB COMMUNICATOR_COMPORT          src/Communicator/ComPort/*.*)
file(GLOB COMMUNICATOR_GPIO             src/Communicator/GPIO/*.*)
file(GLOB COMMUNICATOR_SPI              src/Communicator/SPI/*.*)
file(GLOB COMMUNICATOR_UART             src/Communicator/UART/*.*)
file(GLOB DATA                          src/Data/*.*)
file(GLOB IPPP                          src/IPPP/*.*)
file(GLOB IPPP_EMULATOR                 src/IPPP/Emulator/*.*)
file(GLOB IPPP_KEYBOARD                 src/IPPP/Keyboard/*.*)
file(GLOB IPPP_REAL                     src/IPPP/Real/*.*)
file(GLOB IPPP_SCPI                     src/IPPP/SCPI/*.*)
file(GLOB GUI_CONTROLS                  src/GUI/Controls/*.*)
file(GLOB GUI_DIALOGS                   src/GUI/Dialogs/*.*)
file(GLOB GUI_ARCHIVE                   src/GUI/PageArchive/*.*)
file(GLOB GUI_DEBUG                     src/GUI/PageDebug/*.*)
file(GLOB GUI_DEBUG_NOTEBOOK            src/GUI/PageDebug/Notebook/*.*)
file(GLOB GUI_MEAS                      src/GUI/PageMeasures/*.*)
file(GLOB GUI_MEAS_GRAPHICS             src/GUI/PageMeasures/Graphics/*.*)
file(GLOB GUI_MEAS_GRID                 src/GUI/PageMeasures/Grid/*.*)
file(GLOB GUI_REPORTS                   src/GUI/PageReports/*.*)
file(GLOB GUI_SETTINGS                  src/GUI/PageSettings/*.*)
file(GLOB GUI_SETTINGS_MYCOMPUTER       src/GUI/PageSettings/MyComputer/*.*)
file(GLOB GUI_TABLES                    src/GUI/PageTables/*.*)
file(GLOB GUI_TESTS                     src/GUI/PageTests/*.*)
file(GLOB GUI_TESTS_ENTITIES            src/GUI/PageTests/Entities/*.*)
file(GLOB GUI_TESTS_ENTITIES_OSTT       src/GUI/PageTests/Entities/OStT/*.*)
file(GLOB SETTINGS                      src/Settings/*.*)
file(GLOB SETTINGS_TESTS                src/Settings/Tests/*.*)
file(GLOB SETTINGS_TESTS_LIBRARY        src/Settings/Tests/Library/*.*)
file(GLOB TESTS                         src/Tests/*.*)
file(GLOB TESTS_COMMUNICATION           src/Tests/Communication/*.*)
file(GLOB TESTS_DATA                    src/Tests/Data/*.*)
file(GLOB TESTS_FILE_OPERATIONS         src/Tests/FileOperations/*.*)
file(GLOB TESTS_GUI                     src/Tests/GUI/*.*)
file(GLOB TESTS_SCPI                    src/Tests/SCPI/*.*)
file(GLOB TESTS_UNITS                   src/Tests/Units/*.*)
file(GLOB STORAGE                       src/Storage/*.*)
file(GLOB SYSTEM                        src/System/*.*)
file(GLOB UTILS                         src/Utils/*.*)
file(GLOB WINDOWS                       src/Windows/*.*)

if(WIN32)                                                           # Эти заглушки включаем для Windows
    file(GLOB PLUGS_ARM64               arm64_plugs/*.*
                                        arm64_plugs/linux/spi/*.*)
    file(GLOB PLUGS_LINUX               linux_plugs/*.*
                                        linux_plugs/sys/*.*
                                        linux_plugs/libssh/*.*)
else()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
    else()                                                          # Эти заглушки включаем для Ubuntu x64
        file(GLOB PLUGS_ARM64           arm64_plugs/*.*
                                        arm64_plugs/linux/spi/*.*)
    endif()
endif()

source_group(Resources                        FILES ${RESOURCES})
source_group(src                              FILES ${SRC})
source_group(Communicator                     FILES ${COMMUNICATOR})
source_group(Communicator/ClientHTTP          FILES ${COMMUNICATOR_CLIENTHTTP})
source_group(Communicator/ComPort             FILES ${COMMUNICATOR_COMPORT})
source_group(Communicator/GPIO                FILES ${COMMUNICATOR_GPIO})
source_group(Communicator/SPI                 FILES ${COMMUNICATOR_SPI})
source_group(Communicator/UART                FILES ${COMMUNICATOR_UART})
source_group(Data                             FILES ${DATA})
source_group(IPPP                             FILES ${IPPP})
source_group(IPPP/Emulator                    FILES ${IPPP_EMULATOR})
source_group(IPPP/Keyboard                    FILES ${IPPP_KEYBOARD})
source_group(IPPP/Real                        FILES ${IPPP_REAL})
source_group(IPPP/SCPI                        FILES ${IPPP_SCPI})
source_group(GUI/Controls                     FILES ${GUI_CONTROLS})
source_group(GUI/Dialogs                      FILES ${GUI_DIALOGS})
source_group(GUI/PageArchive                  FILES ${GUI_ARCHIVE})
source_group(GUI/PageDebug                    FILES ${GUI_DEBUG})
source_group(GUI/PageDebug/Notebook           FILES ${GUI_DEBUG_NOTEBOOK})
source_group(GUI/PageMeasures                 FILES ${GUI_MEAS})
source_group(GUI/PageMeasures/Graphics        FILES ${GUI_MEAS_GRAPHICS})
source_group(GUI/PageMeasures/Grid            FILES ${GUI_MEAS_GRID})
source_group(GUI/PageReports                  FILES ${GUI_REPORTS})
source_group(GUI/PageSettings                 FILES ${GUI_SETTINGS})
source_group(GUI/PageSettings/MyComputer      FILES ${GUI_SETTINGS_MYCOMPUTER})
source_group(GUI/PageTables                   FILES ${GUI_TABLES})
source_group(GUI/PageTests                    FILES ${GUI_TESTS})
source_group(GUI/PageTests/Entities           FILES ${GUI_TESTS_ENTITIES})
source_group(GUI/PageTests/Entities/OStT      FILES ${GUI_TESTS_ENTITIES_OSTT})
source_group(Settings                         FILES ${SETTINGS})
source_group(Settings/Tests                   FILES ${SETTINGS_TESTS})
source_group(Settings/Tests/Library           FILES ${SETTINGS_TESTS_LIBRARY})
source_group(Tests                            FILES ${TESTS})
source_group(Tests/Communication              FILES ${TESTS_COMMUNICATION})
source_group(Tests/Data                       FILES ${TESTS_DATA})
source_group(Tests/FileOperations             FILES ${TESTS_FILE_OPERATIONS})
source_group(Tests/GUI                        FILES ${TESTS_GUI})
source_group(Tests/SCPI                       FILES ${TESTS_SCPI})
source_group(Tests/Units                      FILES ${TESTS_UNITS})
source_group(Storage                          FILES ${STORAGE})
source_group(System                           FILES ${SYSTEM})
source_group(Utils                            FILES ${UTILS})
source_group(Windows                          FILES ${WINDOWS})
source_group(Plugs/Arm64                      FILES ${PLUGS_ARM64})
source_group(Plugs/linux                      FILES ${PLUGS_LINUX})

set_source_files_properties(
    src/IPPP/Real/RealDevice.cpp                    # Иначе не компилируется std::ofstream binaryFile;
    PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON
)

add_executable(${PROJECT_NAME}
    ${RESOURCES}
    ${SRC}
    ${COMMUNICATOR}
    ${COMMUNICATOR_CLIENTHTTP}
    ${COMMUNICATOR_COMPORT}
    ${COMMUNICATOR_GPIO}
    ${COMMUNICATOR_SPI}
    ${COMMUNICATOR_UART}
    ${DATA}
    ${IPPP}
    ${IPPP_EMULATOR}
    ${IPPP_KEYBOARD}
    ${IPPP_REAL}
    ${IPPP_SCPI}
    ${MAIN_PANEL}
    ${GUI_CONTROLS}
    ${GUI_DIALOGS}
    ${GUI_ARCHIVE}
    ${GUI_DEBUG}
    ${GUI_DEBUG_NOTEBOOK}
    ${GUI_MEAS}
    ${GUI_MEAS_GRAPHICS}
    ${GUI_MEAS_GRID}
    ${GUI_REPORTS}
    ${GUI_SETTINGS}
    ${GUI_SETTINGS_MYCOMPUTER}
    ${GUI_TABLES}
    ${GUI_TESTS}
    ${GUI_TESTS_ENTITIES}
    ${GUI_TESTS_ENTITIES_OSTT}
    ${SETTINGS}
    ${SETTINGS_TESTS}
    ${SETTINGS_TESTS_LIBRARY}
    ${TESTS}
    ${TESTS_COMMUNICATION}
    ${TESTS_DATA}
    ${TESTS_FILE_OPERATIONS}
    ${TESTS_GUI}
    ${TESTS_SCPI}
    ${TESTS_UNITS}
    ${STORAGE}
    ${SYSTEM}
    ${UTILS}
    ${WINDOWS}
    ${PLUGS_ARM64}
    ${PLUGS_LINUX}
)


# --- Проверка наличия UTF-8 BOM во всех исходниках ---
get_target_property(ALL_SOURCES ${PROJECT_NAME} SOURCES)

set(SOURCE_EXTS ".c" ".cc" ".cpp" ".cxx" ".h" ".hh" ".hpp" ".hxx")

# Файлы/пути, которые НЕ проверяются (resource.h несовместим с rc.exe в UTF-8 BOM)
set(SKIP_NAMES "resource.h")
set(SKIP_EXTS  ".rc" ".rc2" ".rc3")

set(FILES_TO_CHECK "")
foreach(src ${ALL_SOURCES})
    get_filename_component(ext  "${src}" EXT)
    get_filename_component(name "${src}" NAME)

    if(NOT ext IN_LIST SOURCE_EXTS)
        continue()
    endif()

    if(name IN_LIST SKIP_NAMES)
        continue()
    endif()

    if(ext IN_LIST SKIP_EXTS)
        continue()
    endif()

    list(APPEND FILES_TO_CHECK "${src}")
endforeach()

# Проверяем каждый файл на BOM (EF BB BF)
foreach(src ${FILES_TO_CHECK})
    get_filename_component(abs_src "${src}" ABSOLUTE)
    if(NOT EXISTS "${abs_src}")
        message(FATAL_ERROR "Файл не существует: ${abs_src}")
    endif()

    file(READ "${abs_src}" FIRST_BYTES LIMIT 3 HEX)
    string(TOUPPER "${FIRST_BYTES}" FIRST_BYTES_UPPER)

    if(NOT FIRST_BYTES_UPPER STREQUAL "EFBBBF")
        message(FATAL_ERROR
            "Файл не в UTF-8 with signature (BOM отсутствует): ${abs_src}\n"
            "Все исходники должны быть сохранены как 'UTF-8 with signature (BOM)'.\n"
            "Исключения: resource.h, *.rc."
        )
    endif()
endforeach()
# --- Конец проверки ---


set_source_files_properties(
    src/version.cpp
    PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON
)


if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        wxbase33u
        wxmsw33u_core
        wxbase33u_net
        wxzlib
        wxpng
        Ws2_32
        Comctl32
        Rpcrt4
        Setupapi
        Iphlpapi
    )

    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)

    # Копируем в рабочий каталог
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND copy $(OutputPath)\\$(PROJECT_NAME) . /Y)
else()
    find_package(PkgConfig REQUIRED)

    pkg_check_modules(GTK3 REQUIRED gtk+-3.0)

    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
        pkg_check_modules(GPIOD REQUIRED libgpiod)

        if(NOT GPIOD_FOUND)
            message(FATAL_ERROR "libgpiod is required for ARM64 builds but was not found! Install with: sudo apt-get install libgpiod-dev")
        endif()
        
        target_compile_definitions(${PROJECT_NAME} PRIVATE ARM64)
        target_link_libraries(${PROJECT_NAME} ${GPIOD_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PRIVATE ${GPIOD_INCLUDE_DIRS})
        target_compile_options(${PROJECT_NAME} PRIVATE ${GPIOD_CFLAGS_OTHER})
    else()
        message(STATUS "Non-ARM64 platform detected (${CMAKE_SYSTEM_PROCESSOR}) - skipping libgpiod search")
    endif()

    target_link_libraries(${PROJECT_NAME}
        wx_gtk3u_core-3.3
        wx_baseu-3.3
        wx_baseu_net-3.3
        X11
        xkbcommon
        png
        ssh
        ${GTK3_LIBRARIES}
        wayland-client
        SM
        ICE
    )

    target_include_directories(${PROJECT_NAME} PRIVATE ${GTK3_INCLUDE_DIRS})
    target_compile_options(${PROJECT_NAME} PRIVATE ${GTK3_CFLAGS_OTHER})

endif()
