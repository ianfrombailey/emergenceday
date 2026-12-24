file(GLOB PHYSX_QUICKLOAD_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Src/*.cpp)
add_library(PhysXQuickLoad STATIC ${PHYSX_QUICKLOAD_SOURCES})
target_include_directories(PhysXQuickLoad PUBLIC Inc)
target_link_libraries(PhysXQuickLoad PUBLIC PhysXCooking)
