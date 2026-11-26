
# there we can add subdirs for project
#

add_executable(testdrag testdrag.cpp)
target_compile_options(testdrag PRIVATE ${COMPILE_FLAGS})
target_link_libraries(testdrag PRIVATE orbmech_lib GeographicLib::GeographicLib)


add_executable(geolib geolib.cpp)
target_compile_options(geolib PRIVATE ${COMPILE_FLAGS})
target_link_libraries(geolib PRIVATE orbmech_lib GeographicLib::GeographicLib)

add_executable(testdump testdump.cpp)
target_compile_options(testdump PRIVATE ${COMPILE_FLAGS})
target_link_libraries(testdump PRIVATE orbmech_lib GeographicLib::GeographicLib)

add_executable(geolibdmp geolibdmp.cpp)
target_compile_options(geolibdmp PRIVATE ${COMPILE_FLAGS})
target_link_libraries(geolibdmp PRIVATE orbmech_lib GeographicLib::GeographicLib)
