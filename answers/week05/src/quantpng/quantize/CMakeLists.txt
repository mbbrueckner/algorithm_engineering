add_library(quantize  STATIC  blur.c
                              kmeans.c 
                              libimagequant.c 
                              mediancut.c 
                              mempool.c 
                              nearest.c 
                              pam.c)
target_include_directories(quantize PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

find_package(OpenMP REQUIRED)
target_link_libraries(quantize PUBLIC OpenMP::OpenMP_C)