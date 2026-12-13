include(CMakeFindDependencyMacro)

find_dependency(Protobuf 3.20)
find_dependency(Boost COMPONENTS filesystem)
find_dependency(fmt)

include("${CMAKE_CURRENT_LIST_DIR}/is-msgsTargets.cmake")
