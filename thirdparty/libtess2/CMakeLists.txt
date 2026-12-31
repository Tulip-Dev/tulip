SET(libtess2_SRCS
    Source/bucketalloc.c
    Source/dict.c
    Source/geom.c
    Source/mesh.c
    Source/priorityq.c
    Source/sweep.c
    Source/tess.c)

ADD_LIBRARY(${Tess2Library} OBJECT ${libtess2_SRCS})
# allow the object files to be used to build shared libs
SET_TARGET_PROPERTIES(${Tess2Library} PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(${Tess2Library} PRIVATE -w)
target_include_directories(${Tess2Library} PUBLIC ${Tess2Include} )

IF(WIN32)
  TARGET_COMPILE_DEFINITIONS(${Tess2Library} PUBLIC "DLL_TESS2")
ENDIF(WIN32)
