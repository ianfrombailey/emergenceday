file(GLOB PHYSX_CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Src/*.cpp)
add_library(PhysXCore STATIC ${PHYSX_CORE_SOURCES})
target_include_directories(PhysXCore PUBLIC Inc)
target_link_libraries(PhysXCore PUBLIC PhysXLow PhysXCooking PhysXHigh)
