# the host the game runs on. Host fills the console calls of each library, Gfx those of the graphics device,
# and the folder of the platform has the window, the graphics backend and the sound output.
add_library(Port STATIC
    Audio/I3DL2Reverb.cpp
    Audio/Xma.cpp
)
target_include_directories(Port PUBLIC Inc Audio)
target_link_libraries(Port PUBLIC Common)

if(APPLE)
    enable_language(OBJCXX)
    target_sources(Port PRIVATE
        Mac/HlslToMsl.cpp
        Mac/MacApp.mm
        Mac/MacAudio.cpp
        Mac/MetalGfx.mm
        Mac/XenosShader.cpp
    )
    target_compile_options(Port PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    target_link_libraries(Port PUBLIC
        "-framework Cocoa" "-framework Metal" "-framework QuartzCore" "-framework GameController" "-framework AudioToolbox")
elseif(VITA)
    file(GLOB VITA_SOURCES CONFIGURE_DEPENDS Vita/*.cpp)
    target_sources(Port PRIVATE ${VITA_SOURCES})
    # the shipped programs hold for one text of the translator, whatever tree or day it was built in
    set(TRANSLATOR ${CMAKE_CURRENT_SOURCE_DIR}/Vita/XenosCg.cpp ${CMAKE_CURRENT_SOURCE_DIR}/Vita/XenosCg.h)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${TRANSLATOR})
    set(TRANSLATOR_HASH "")
    foreach(source IN LISTS TRANSLATOR)
        # (comments and spacing do not change what it writes)
        file(READ ${source} text)
        string(REGEX REPLACE "//[^\n]*" "" text "${text}")
        string(REGEX REPLACE "[ \t\r\n]+" " " text "${text}")
        string(SHA256 hash "${text}")
        string(APPEND TRANSLATOR_HASH ${hash})
    endforeach()
    set_source_files_properties(Vita/XenosCg.cpp PROPERTIES COMPILE_DEFINITIONS "TRANSLATOR_HASH=\"${TRANSLATOR_HASH}\"")
    # (the compiler would turn the loops of memset and memcpy into calls of themselves)
    set_source_files_properties(Vita/VitaMemory.cpp PROPERTIES COMPILE_OPTIONS "-fno-builtin;-fno-tree-loop-distribute-patterns;-fno-tree-vectorize;-fno-lto")
    # the sdk's own structs are built with short enums
    target_compile_options(Port PRIVATE -fshort-enums)
    set(EDAY_VITAGL vitaGL CACHE STRING "vitaGL library to link: a name or the path of a libvitaGL.a")
    target_link_libraries(Port PUBLIC
        ${EDAY_VITAGL} vitashark SceShaccCgExt mathneon taihen_stub SceShaccCg_stub SceKernelDmacMgr_stub SceGxm_stub
        SceDisplay_stub SceCommonDialog_stub SceAppMgr_stub SceCtrl_stub SceTouch_stub SceAudio_stub ScePower_stub
        SceSysmodule_stub SceRtc_stub SceNet_stub SceNetCtl_stub z m)
else()
    message(FATAL_ERROR "this platform has no port yet")
endif()

# the console calls that are not graphics
add_library(PortHost STATIC
    Host/HostAudio.cpp
    Host/HostFile.cpp
    Host/HostMemory.cpp
    Host/HostNet.cpp
    Host/HostThread.cpp
    Host/HostUser.cpp
    Host/HostVita.cpp
    Host/HostVitaMemory.cpp
)
target_include_directories(PortHost PRIVATE Host)
target_link_libraries(PortHost PUBLIC Port WarfareGame OnlineSubsystemLive XeAudio XeDrv XeVoice Bink)

# the graphics device the engine asks for, on top of the backend
add_library(PortGfx STATIC
    Gfx/GfxDevice.cpp
    Gfx/GfxDraw.cpp
    Gfx/GfxTexture.cpp
)
target_include_directories(PortGfx PRIVATE Gfx)
target_link_libraries(PortGfx PUBLIC Port Engine)
