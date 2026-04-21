cmake_minimum_required(VERSION 3.18.1)

project(bspatch C)

include(FetchContent)

# Fetch bzip2 source
FetchContent_Declare(
  bzip2
  URL https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz
  URL_HASH SHA256=ab5a03176ee106d3f0fa90e381da478ddae405918153cca248e682cd0c4a2269
)
FetchContent_MakeAvailable(bzip2)

# Build bzip2 decompression as a static library (only the files needed)
add_library(bz2_decompress STATIC
    ${bzip2_SOURCE_DIR}/blocksort.c
    ${bzip2_SOURCE_DIR}/huffman.c
    ${bzip2_SOURCE_DIR}/crctable.c
    ${bzip2_SOURCE_DIR}/randtable.c
    ${bzip2_SOURCE_DIR}/compress.c
    ${bzip2_SOURCE_DIR}/decompress.c
    ${bzip2_SOURCE_DIR}/bzlib.c
)
target_include_directories(bz2_decompress PUBLIC ${bzip2_SOURCE_DIR})
target_compile_definitions(bz2_decompress PRIVATE BZ_NO_STDIO)

# Build bspatch shared library (JNI)
add_library(bspatch SHARED
    bspatch.c
    bspatch_jni.c
)
target_include_directories(bspatch PRIVATE ${bzip2_SOURCE_DIR})
target_link_libraries(bspatch PRIVATE bz2_decompress log)
