## 编译 RMDB

### 环境配置

RMDB 需要以下依赖环境库：

- gcc 7.1及以上版本（需支持C++17）
- cmake 3.16及以上版本
- flex
- bison
- readline

以 Debian/Ubuntu 为例，安装命令如下：

```bash
sudo apt-get update
sudo apt-get install build-essential cmake flex bison libreadline-dev
```

### 项目下载

请从 DB2024 仓库下载 RMDB 项目。

### 编译服务端

```bash
mkdir build
cd build
cmake .. [-DCMAKE_BUILD_TYPE=Debug]  # 可选Debug或Release
make rmdb -j4                        # -j4可根据CPU核数调整
```

### 编译客户端

```bash
cd rmdb_client
mkdir build
cd build
cmake .. [-DCMAKE_BUILD_TYPE=Debug]
make rmdb_client -j4
```

### 运行

#### 启动服务端

```bash
cd build
./bin/rmdb <database_name>
```

#### 启动客户端

```bash
cd rmdb_client/build
./rmdb_client
```

客户端输入 `exit` 退出，服务端用 `Ctrl+C` 关闭。

### 单元测试

```bash
cd build
make unit_test
./bin/unit_test
```

### flex & bison 文件修改后重新生成

```bash
cd parser
flex --header-file=lex.yy.hpp -o lex.yy.cpp lex.l
bison --defines=yacc.tab.hpp -o yacc.tab.cpp yacc.y
```

> **注意**：如需删除数据库，请在 build 目录下删除对应数据库目录。删除表文件请进入数据库目录后手动删除表文件。