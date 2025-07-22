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

# 与示例中保持一致
RECORD_NUM = 3000
QUERY_SAMPLE_SIZE = 200


def measure_query_list(sql_list):
    outputs = []
    for sql in sql_list:
        elapsed, out = measure_query(sql)
        outputs.append(out.strip())
    return outputs


def run_client(sql: str) -> subprocess.CompletedProcess:
    sql = sql.strip()
    if not sql.endswith(";"):
        sql += ";"
    sql += "\nexit;\n"
    with open("last_sql.txt", "w", encoding="utf-8") as f:
        f.write(sql)
    return subprocess.run(
        [CLIENT_BIN],
        input=sql,
        capture_output=True,
        text=True,
        cwd=os.path.dirname(CLIENT_BIN),
    )


def generate_insert_sql(record_num: int):
    id2attrs = {}
    sqls = [
        "drop table warehouse;",
        "create table warehouse (w_id int, name char(8), flo float, capacity int, location char(16));",
    ]
    for i in range(1, record_num + 1):
        name = "".join(random.choices("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789", k=8))
        flo = float(i)
        capacity = random.randint(1, 1000)
        location = random.choice(["North", "South", "East", "West", "Central"])
        id2attrs[i] = (flo, capacity, location)
        sqls.append(
            f"insert into warehouse values({i}, '{name}', {flo:.6f}, {capacity}, '{location}');"
        )
    return "\n".join(sqls), id2attrs


def generate_query_sql(id2attrs: dict, sample_size: int) -> str:
    ids = list(id2attrs.keys())
    sample_ids = random.sample(ids, sample_size)
    queries = []
    ops = ["=", ">", "<", ">=", "<=", "!="]
    for wid in sorted(sample_ids):
        flo, cap, loc = id2attrs[wid]
        # 基础索引扫描条件：总是包含主键等于
        conds = [f"w_id = {wid}"]
        # 选择额外的两个基础比较条件
        # 数值字段 flo 或 capacity
        for _ in range(2):
            field = random.choice(["flo", "capacity"])
            op = random.choice(ops)
            if field == "flo":
                val = flo + random.uniform(-5, 5)
                conds.append(f"{field} {op} {val:.6f}")
            else:
                val = cap + random.randint(-50, 50)
                conds.append(f"{field} {op} {val}")
        # 可选加入 location 不等比较
        if random.random() < 0.3:
            op = random.choice(["=", "!="])
            conds.append(f"location {op} '{loc}'")
        where_clause = " and ".join(conds)
        queries.append(f"select * from warehouse where {where_clause};")
    return "\n".join(queries)


def measure_query(sql: str):
    start = time.time()
    res = run_client(sql)
    elapsed = time.time() - start
    if res.returncode != 0:
        print(f"[ERROR] Query failed:\n{res.stderr}", file=sys.stderr)
        sys.exit(1)
    return elapsed, res.stdout


def main():
    print(">> Starting RMDB server...")
    server = subprocess.Popen([SERVER_BIN, "test"], cwd=os.path.dirname(SERVER_BIN))
    time.sleep(SERVER_WAIT)

    try:
        print(">> Generating and executing insert statements...")
        insert_sql, id2attrs = generate_insert_sql(RECORD_NUM)
        res = run_client(insert_sql)
        if res.returncode != 0:
            print(f"[ERROR] Insert failed:\n{res.stderr}")
            return
        print("   ✅ Insert successful")

        print(">> Generating queries with basic comparisons...")
        query_sql = generate_query_sql(id2attrs, QUERY_SAMPLE_SIZE)

        sql_list = query_sql.splitlines()

        print(">> Executing queries without index...")
        t1, out1 = measure_query(query_sql)
        out1_list = measure_query_list(sql_list)
        print(f"   ⏱️ No-index query time: {t1:.4f}s")

        print(">> Creating complex indexes...")
        index_statements = [
            "create index warehouse(w_id, flo);",
            "create index warehouse(capacity, flo);",
            "create index warehouse(location, capacity, flo);",
            "create index warehouse(flo, capacity, w_id);",
        ]
        for stmt in index_statements:
            res = run_client(stmt)
            if res.returncode != 0:
                print(f"[ERROR] Create index failed:\n{res.stderr}")
                return
        print("   ✅ Indexes created")

        print(">> Executing queries with indexes...")
        t2, out2 = measure_query(query_sql)
        out2_list = measure_query_list(sql_list)
        print(f"   ⏱️ Indexed query time: {t2:.4f}s")

        print(">> Comparing results...")
        for idx, (out1, out2) in enumerate(zip(out1_list, out2_list)):
            if out1 != out2:
                print("   --- Current indexes: ---")
                for stmt in index_statements:
                    print(f"      {stmt}")
                print(f"   ❗ Results differ for SQL:\n{sql_list[idx]}")
                for line in difflib.unified_diff(
                    out1.splitlines(),
                    out2.splitlines(),
                    fromfile="before_index",
                    tofile="after_index",
                    lineterm="",
                ):
                    print(line)

        print(">> Cleaning up...")
        run_client("drop table warehouse;")
        print("   ✅ Cleanup done")

        print("\n===== Performance Summary =====")
        print(f"No-index time: {t1:.4f}s")
        print(f"Indexed time: {t2:.4f}s")
        print(f"Speedup: {t1/t2:.2f}×" if t2 > 0 else "Cannot compute speedup")

    finally:
        print(">> Stopping RMDB server...")
        server.send_signal(signal.SIGINT)
        server.wait()


if __name__ == "__main__":
    main()
