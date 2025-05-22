# 1. 创建并进入build目录
mkdir build
cd build

# 2. 运行cmake配置 (选择一种构建类型)
# 调试模式:
cmake .. -DCMAKE_BUILD_TYPE=Debug
# 或发布模式:
cmake .. -DCMAKE_BUILD_TYPE=Release

# 3. 编译项目
# 使用4个线程编译:
make rmdb -j4
# 或使用8个线程编译(如果您的CPU有更多核心):
make rmdb -j8

# 单元测试
cd build
make unit_test
./bin/unit_test