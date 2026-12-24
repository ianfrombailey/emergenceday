file(GLOB PHYSX_NP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Src/*.cpp)
add_library(PhysXNp STATIC ${PHYSX_NP_SOURCES})
target_include_directories(PhysXNp PUBLIC Inc)
target_link_libraries(PhysXNp PUBLIC PhysXLow PhysXCore PhysXCooking PhysXQuickLoad)
