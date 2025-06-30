# sql_test 使用文档

## 简介

`run_sql.sh` 是一个用于自动化执行 SQL 测试文件的脚本。它会自动编译项目、启动服务端，并依次执行指定目录下的所有 SQL 文件，适用于团队协作和批量测试。

## 使用方法

在 `/root/sqldb/db` 目录下，运行以下命令：

- 执行所有 SQL 文件：

  ```bash
  ./run_sql.sh
  ```

- 执行指定 SQL 文件（如 `test1.sql`）：

  ```bash
  ./run_sql.sh test1.sql
  ```

- 查看帮助信息：

  ```bash
  ./run_sql.sh -h
  ```

## 配置说明

- 项目根目录：`/root/sqldb/db`
- SQL 文件目录：`/root/sqldb/db/sql_tests`
- SQL 文件需以 `.sql` 结尾，放在 `sql_tests` 目录下

## 注意事项

- 脚本会自动编译项目并启动/关闭服务端，无需手动操作。
- 每个 SQL 文件执行后会自动添加 `exit;` 命令，确保客户端正常退出。
- 若有编译或服务端启动失败，脚本会自动停止并提示错误信息。

## 常见问题

- **找不到 SQL 文件目录**：请确保 `sql_tests` 目录存在且有可执行的 `.sql` 文件。
- **权限问题**：如遇权限不足，请为脚本添加执行权限：`chmod +x run_sql.sh`
