file(GLOB PHYSX_LOW_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Src/*.cpp)
add_library(PhysXLow STATIC ${PHYSX_LOW_SOURCES})
target_include_directories(PhysXLow PUBLIC Inc)
target_link_libraries(PhysXLow PUBLIC Common)
