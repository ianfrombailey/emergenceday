add_executable(emergenceday
    Src/FullScreenMovieBink.cpp
    Src/LaunchEngineLoop.cpp
    Src/Main.cpp
    Src/SplashScreen.cpp
    Src/SystemMemory.cpp
)
target_include_directories(emergenceday PRIVATE Inc)
if(VITA)
    include("${VITASDK}/share/vita.cmake" REQUIRED)
    target_link_libraries(emergenceday PRIVATE
        # whole archives, so the game's static objects are kept even though nothing references them
        -Wl,--whole-archive Common Core -Wl,--no-whole-archive
        -Wl,--start-group OnlineSubsystemLive UnrealScriptTest WarfareGame Engine XeAudio XeDrv Bink PortHost PortGfx Port -Wl,--end-group
        # whole, so libstdc++ sees pthread and its threads and mutexes work instead of being no-ops
        -Wl,--whole-archive pthread -Wl,--no-whole-archive)
    # stdout and stderr go to the port's log (VitaLog.cpp); the headroom is for the sce data vita-elf-create adds
    target_link_options(emergenceday PRIVATE -Wl,--wrap=_write_r -Wl,--wrap=abort -Wl,--wrap=_ZSt20__throw_system_errori -Wl,--wrap=_malloc_r -Wl,--undefined=__wrap__malloc_r -Wl,--wrap=_calloc_r -Wl,--undefined=__wrap__calloc_r -Wl,--wrap=_realloc_r -Wl,--undefined=__wrap__realloc_r -Wl,--wrap=_free_r -Wl,--undefined=__wrap__free_r -Wl,--wrap=_memalign_r -Wl,--undefined=__wrap__memalign_r -Wl,--wrap=update_scissor_test -Wl,--wrap=glViewport -Wl,--wrap=pthread_create -Wl,--wrap=pte_osSemaphoreCancellablePend -Wl,--wrap=pte_osSemaphorePost -Wl,--wrap=pte_osSemaphoreCreate -Wl,--wrap=pte_osSemaphoreDelete -Wl,--wrap=__sfp -Wl,--wrap=_close_r -Wl,--wrap=sceGxmSetVertexProgram -Wl,--wrap=sceGxmSetFragmentProgram -Wl,--wrap=sceGxmSetVertexStream -Wl,--wrap=sceGxmSetFragmentTexture -Wl,--wrap=sceGxmBeginScene -Wl,--wrap=sceGxmEndScene -Wl,--wrap=sceGxmShaderPatcherCreateFragmentProgram -Wl,--wrap=shark_compile_shader_extended -Wl,--undefined=__wrap_shark_compile_shader_extended -Wl,--undefined=__wrap_sceGxmBeginScene -Wl,--defsym,__sce_headroom=0x2000)
    # gxm states set to what they are already are left out (VitaGxmFilter.cpp)
    foreach(name sceGxmSetFrontDepthFunc sceGxmSetBackDepthFunc sceGxmSetFrontDepthWriteEnable sceGxmSetBackDepthWriteEnable sceGxmSetFrontStencilRef sceGxmSetBackStencilRef
            sceGxmSetFrontPolygonMode sceGxmSetBackPolygonMode sceGxmSetCullMode sceGxmSetFrontStencilFunc sceGxmSetBackStencilFunc sceGxmSetFrontDepthBias sceGxmSetBackDepthBias
            sceGxmSetViewport sceGxmSetRegionClip sceGxmDraw sceGxmShaderPatcherForceUnregisterProgram sceGxmShaderPatcherCreateVertexProgram)
        target_link_options(emergenceday PRIVATE -Wl,--wrap=${name})
    endforeach()
    if(EDAY_CENSUS)
        target_link_options(emergenceday PRIVATE -Wl,--wrap=sceGxmCreateContext)
    endif()
    target_compile_definitions(Port PRIVATE EDAY_GXM_STATES)
    # the larger memory budget: 365 MB of main memory instead of 256
    set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d ATTRIBUTE2=12")
    # neon loads and stores without alignment hints: the console faults on one whose object lies on 8 (tools/neon_no_align.py)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_command(TARGET emergenceday POST_BUILD
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/neon_no_align.py ${CMAKE_OBJDUMP} $<TARGET_FILE:emergenceday>
        VERBATIM)
    vita_create_self(eboot.bin emergenceday UNSAFE)
    # the compiled shaders, when there are any (VitaGfx.cpp unpacks them)
    set(EDAY_SHADER_PACK "" CACHE FILEPATH "a pack of compiled shaders for the vpk")
    set(VPK_FILES)
    if(EDAY_SHADER_PACK)
        set(VPK_FILES FILE ${EDAY_SHADER_PACK} shaders.pack)
    endif()
    # what the levels' path nodes see, made ahead (UnBakeTour.h): a folder of bake-*.bin
    set(EDAY_BAKE_DIR "" CACHE PATH "the levels' baked files for the vpk")
    if(EDAY_BAKE_DIR)
        file(GLOB BAKED CONFIGURE_DEPENDS ${EDAY_BAKE_DIR}/bake-*.bin)
        foreach(FILE ${BAKED})
            get_filename_component(NAME ${FILE} NAME)
            list(APPEND VPK_FILES FILE ${FILE} bake/${NAME})
        endforeach()
    endif()
    # the thinned lists of the levels' meshes (UnMeshResources.cpp): thin.pack
    set(EDAY_THIN_PACK "" CACHE FILEPATH "the thinned index lists for the vpk")
    if(EDAY_THIN_PACK)
        list(APPEND VPK_FILES FILE ${EDAY_THIN_PACK} thin.pack)
    endif()
    # bubble and livearea, palette pngs as the vita requires
    set(LIVEAREA ${CMAKE_SOURCE_DIR}/src/Port/Vita/LiveArea)
    list(APPEND VPK_FILES
        FILE ${LIVEAREA}/icon0.png sce_sys/icon0.png
        FILE ${LIVEAREA}/bg.png sce_sys/livearea/contents/bg.png
        FILE ${LIVEAREA}/startup.png sce_sys/livearea/contents/startup.png
        FILE ${LIVEAREA}/template.xml sce_sys/livearea/contents/template.xml)
    vita_create_vpk(emergenceday.vpk EDAY00001 eboot.bin VERSION 01.00 NAME "Emergence Day" ${VPK_FILES})
    return()
endif()
# whole archives, so the game's static objects are kept even though nothing references them
target_link_libraries(emergenceday PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Core>")
target_link_libraries(emergenceday PRIVATE OnlineSubsystemLive UnrealScriptTest WarfareGame XeAudio XeDrv Bink PortHost PortGfx)
