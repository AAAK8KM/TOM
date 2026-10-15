include(FetchContent)
FetchContent_Declare(
  geographiclib
  GIT_REPOSITORY https://github.com/geographiclib/geographiclib
  GIT_TAG v2.7
  GIT_SHALLOW ON
  SYSTEM)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_BOTH_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
set(BUILD_MANPAGES OFF CACHE BOOL "" FORCE)
set(USE_BOOST ${ORBMECH_USE_BOOST} CACHE BOOL "" FORCE)
set(CONVERT_WARNINGS_TO_ERRORS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(geographiclib)
