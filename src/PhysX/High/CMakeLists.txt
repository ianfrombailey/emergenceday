file(GLOB PHYSX_HIGH_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Src/*.cpp)
add_library(PhysXHigh STATIC ${PHYSX_HIGH_SOURCES})
target_include_directories(PhysXHigh PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Inc)
target_link_libraries(PhysXHigh PUBLIC Common PhysXCooking)
