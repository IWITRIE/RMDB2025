set(SOURCES 
        disk_manager.cpp 
        buffer_pool_manager.cpp 
        ../replacer/replacer.h 
        ../replacer/lru_replacer.cpp
        ../replacer/lruk_replacer.cpp
        ../replacer/HashLRU.cpp
        ../replacer/ARC_Hash.cpp
)
add_library(storage STATIC ${SOURCES})
