# the host the game runs on. Host fills the console calls of each library, Gfx those of the graphics device,
# and the folder of the platform has the window, the graphics backend and the sound output.
add_library(Port STATIC
    Audio/I3DL2Reverb.cpp
    Audio/Xma.cpp
)
target_include_directories(Port PUBLIC Inc Audio)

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
