
# there we can add subdirs for project
#

add_executable(geolib geolib.cpp)
target_compile_options(geolib PRIVATE ${COMPILE_FLAGS})
target_link_libraries(geolib PRIVATE orbmech_lib GeographicLib::GeographicLib)
