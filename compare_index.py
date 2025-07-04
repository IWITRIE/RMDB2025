#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import os
import subprocess
import signal
import sys
import time
import random
import difflib

ROOT_DIR = os.path.dirname(os.path.abspath(__file__))
SERVER_BIN = os.path.join(ROOT_DIR, "build", "bin", "rmdb")
CLIENT_BIN = os.path.join(ROOT_DIR, "rmdb_client", "build", "rmdb_client")
SERVER_WAIT = 1.0

# 与示例中 3000 条数据保持一致
RECORD_NUM = 3000
# 随机抽取的查询条数，仅作性能测试
QUERY_SAMPLE_SIZE = 2000

def run_client(sql: str) -> subprocess.CompletedProcess:
    sql = sql.strip()
    if not sql.endswith(";"):
        sql += ";"
    sql += "\nexit;\n"
    # 保存 SQL 方便调试
    with open("last_sql.txt", "w", encoding="utf-8") as f:
        f.write(sql)
    return subprocess.run(
        [CLIENT_BIN],
        input=sql,
        capture_output=True,
        text=True,
        cwd=os.path.dirname(CLIENT_BIN)
    )

def generate_insert_sql(record_num: int):
    """
    生成建表和 INSERT 语句，返回 (完整 SQL 文本, id->flo 映射)。
    这里我们让 flo = w_id，保证后续查询时能精确匹配。
    """
    id2flo = {}
    sqls = ["drop table warehouse;",
        "create table warehouse (w_id int, name char(8), flo float);"
    ]
    for i in range(1, record_num + 1):
        name = ''.join(random.choices("0123456789", k=8))
        flo = float(i)            # flo 与 w_id 一一对应
        id2flo[i] = flo
        sqls.append(f"insert into warehouse values({i}, '{name}', {flo:.6f});")
    return "\n".join(sqls), id2flo

def generate_query_ids(record_num: int, sample_size: int) -> list:
    # 保证取到几条典型边界值，再随机取若干条
    ids = list(set([
        1, 2, 3,
        record_num//2 - 1, record_num//2, record_num//2 + 1,
        record_num - 2, record_num - 1, record_num
    ] + random.sample(range(4, record_num - 3), sample_size)))
    return sorted(ids)

def measure_query(sql: str):
    start = time.time()
    res = run_client(sql)
    elapsed = time.time() - start
    if res.returncode != 0:
        print(f"[ERROR] 查询失败：\n{res.stderr}", file=sys.stderr)
        sys.exit(1)
    return elapsed, res.stdout

def main():
    print(">> 启动 RMDB 服务端 …")
    server = subprocess.Popen([SERVER_BIN, "test"], cwd=os.path.dirname(SERVER_BIN))
    time.sleep(SERVER_WAIT)

    try:
        # 1. 构造并执行插入语句
        print(">> 构造插入语句并执行 …")
        insert_sql, id2flo = generate_insert_sql(RECORD_NUM)
        res_insert = run_client(insert_sql)
        if res_insert.returncode != 0:
            print(f"[ERROR] 插入失败：\n{res_insert.stderr}", file=sys.stderr)
            return
        print("   ✅ 数据插入成功")

        # 2. 生成带 flo 的查询语句
        query_ids = generate_query_ids(RECORD_NUM, QUERY_SAMPLE_SIZE)
        query_sql = "\n".join([
            f"select * from warehouse where w_id = {wid} and flo = {id2flo[wid]:.6f};"
            for wid in query_ids
        ])

        # 3. 无索引查询
        print(">> 进行无索引查询 …")
        t1, out1 = measure_query(query_sql)
        print(f"   ⏱️ 无索引查询耗时: {t1:.4f} 秒")

        # 4. 创建联合索引 (w_id, flo)
        print(">> 构建联合索引 warehouse(w_id,flo) …")
        index_sql = "create index warehouse(w_id,name,flo);"
        res_index = run_client(index_sql)
        if res_index.returncode != 0:
            print(f"[ERROR] 创建索引失败：\n{res_index.stderr}", file=sys.stderr)
            return
        print("   ✅ 索引创建成功")

        # 5. 有索引查询
        print(">> 进行有索引查询 …")
        t2, out2 = measure_query(query_sql)
        print(f"   ⏱️ 有索引查询耗时: {t2:.4f} 秒")

        # 6. 比较两次查询输出是否一致
        print("\n>> 比较查询结果 …")
        if out1 == out2:
            print("   ✅ 查询输出一致")
        else:
            print("   ❗ 查询结果有差异，显示 diff：")
            for line in difflib.unified_diff(
                out1.splitlines(), out2.splitlines(),
                fromfile="before_index", tofile="after_index", lineterm=""
            ):
                print(line)

        # 7. 清理：删除表
        print("\n>> 清理表结构 …")
        run_client("drop table warehouse;")
        print("   ✅ 表已删除")

        # 8. 输出汇总
        print("\n===== 查询性能对比 =====")
        print(f"无索引耗时: {t1:.4f} 秒")
        print(f"有索引耗时: {t2:.4f} 秒")
        if t2 > 0:
            print(f"加速比: {t1/t2:.2f}×")
        else:
            print("索引查询耗时为 0，无法计算加速比")

    finally:
        print(">> 关闭服务端 …")
        server.send_signal(signal.SIGINT)
        server.wait()

if __name__ == "__main__":
    main()
