include_directories(${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(analyze)
add_subdirectory(record)
add_subdirectory(index)
add_subdirectory(system)
add_subdirectory(execution)
add_subdirectory(parser)
add_subdirectory(optimizer)
add_subdirectory(storage)
add_subdirectory(common)
add_subdirectory(replacer)
add_subdirectory(transaction)
add_subdirectory(recovery)
add_subdirectory(test)


target_link_libraries(parser execution pthread)

add_executable(rmdb rmdb.cpp)
target_link_libraries(rmdb parser execution readline pthread planner analyze common)

# unit_test
add_executable(unit_test unit_test.cpp)
target_link_libraries(unit_test storage lru_replacer record gtest_main)  # add gtest

# index_test
# 添加索引测试
add_executable(test_index test_index.cpp)

# 链接必要的库 - 修复库名称
target_link_libraries(test_index 
    gtest 
    gtest_main 
    pthread
    record
    storage
    lru_replacer
    common
)

# 设置包含目录
target_include_directories(test_index PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# # 指定 Homebrew 安装的 bison 路径
# set(BISON_EXECUTABLE "/opt/homebrew/opt/bison/bin/bison")