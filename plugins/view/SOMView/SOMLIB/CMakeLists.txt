FILE(GLOB LIB_SRCS "*.cpp")

ADD_LIBRARY(som STATIC ${LIB_SRCS})
# allow the static library to be used to build shared libs
SET_TARGET_PROPERTIES(som PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(som PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
TARGET_LINK_LIBRARIES(som ${LibTulipOGLName})
