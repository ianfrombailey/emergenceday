file(GLOB PHYSX_COOKING_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Src/*.cpp)
add_library(PhysXCooking STATIC ${PHYSX_COOKING_SOURCES})
target_include_directories(PhysXCooking PUBLIC Inc)
target_link_libraries(PhysXCooking PUBLIC PhysXLow)
