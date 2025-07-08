```markdown
# RMDB编译指令总结

## 环境配置
```bash
sudo apt-get install build-essential  # 安装gcc、g++、make等
sudo apt-get install cmake            # 安装cmake
sudo apt-get install flex bison       # 安装flex和bison
sudo apt-get install libreadline-dev  # 安装readline
# 检查cmake版本
cmake --version
# 若cmake版本低于3.16，需从官网下载3.16以上版本并手动安装
```

## 项目下载
- RMDB位于DB2024仓库中

## 服务端编译
```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make rmdb -j16
```

## 客户端编译
```bash
cd rmdb_client
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make rmdb_client -j16
```

## 运行
### 服务端
```bash
cd build
./bin/rmdb test  # 加载或创建数据库
# 关闭服务端：Ctrl+C
```

### 客户端
```bash
cd rmdb_client/build
./rmdb_client
# 关闭客户端
RMDB> exit;
```

### 删除数据库或表
```bash
# 删除数据库：在build文件夹下删除数据库同名目录
# 删除表：在build文件夹下数据库同名目录中删除表文件
```

## 单元测试
```bash
cd build
make unit_test
./bin/unit_test
```

## flex & bison文件修改
```bash
flex --header-file=lex.yy.hpp -o lex.yy.cpp lex.l
bison --defines=yacc.tab.hpp -o yacc.tab.cpp yacc.y

```




## 启动客户端加服务端
1. 先启动服务端
用调试启动服务端

如果不跑调试，直接运行,注意这个是**无编译**的
```bash
cd build
./bin/rmdb test
```

2. 再启动客户端
```bash
cd rmdb_client/build
./rmdb_client
```



## 服务端编译
```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make rmdb -j16
```
