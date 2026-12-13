project(EpicsVars LANGUAGES CXX)
cmake_minimum_required(VERSION 3.17)

file(GLOB SRC
  src/*.cxx
)
file(GLOB INC
  include/*.h
)
set(CMAKE_CXX_STANDARD 11)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/")
#----------------------------------------------------------------------------
# EPICS library
#
find_package(EPICS REQUIRED COMPONENTS
    Com ca 
)
message("EPICS_CA_LIBRARY = ${EPICS_CA_LIBRARY},  EPICS_CAS_LIBRARY = ${EPICS_CAS_LIBRARY}")
add_library(${PROJECT_NAME} SHARED ${SRC})
target_link_libraries(${PROJECT_NAME} PUBLIC
	EPICS::Com
	EPICS::ca

)
target_include_directories(${PROJECT_NAME} PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${EPICS_INCLUDE_DIR}
  ${EPICS_INCLUDE_DIR}/os/Linux
  ${EPICS_INCLUDE_DIR}/compiler/gcc
)


#----------------------------------------------------------------------------
# Remex library Python Bindings
#
add_binding_dep(${PROJECT_NAME} EpicsVar.py ${CMAKE_CURRENT_SOURCE_DIR} ${PYTHON_LIBRARY_DIR})
