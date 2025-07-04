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
RECORD_NUM = 300000
# 随机抽取的查询条数，仅作性能测试
QUERY_SAMPLE_SIZE = 200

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
    id2attrs = {}
    sqls = [
        "drop table warehouse;",
        "create table warehouse (w_id int, name char(8), flo float, capacity int, location char(16));"
    ]
    for i in range(1, record_num + 1):
        name = ''.join(random.choices("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789", k=8))
        flo = float(i)
        capacity = random.randint(1, 1000)
        location = random.choice(["North", "South", "East", "West", "Central"])
        id2attrs[i] = (flo, capacity, location)
        sqls.append(f"insert into warehouse values({i}, '{name}', {flo:.6f}, {capacity}, '{location}');")
    return "\n".join(sqls), id2attrs

def generate_query_ids(record_num: int, sample_size: int) -> list:
    ids = set([1, 2, 3,
               record_num//2 - 1, record_num//2, record_num//2 + 1,
               record_num - 2, record_num - 1, record_num])
    ids.update(random.sample(range(4, record_num - 3), sample_size))
    return sorted(ids)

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
            print(f"[ERROR] Insert failed:\n{res.stderr}", file=sys.stderr)
            return
        print("   ✅ Insert successful")

        query_ids = generate_query_ids(RECORD_NUM, QUERY_SAMPLE_SIZE)
        query_sql = "\n".join([
            f"select * from warehouse where flo = {id2attrs[wid][0]:.6f} and w_id = {wid} and capacity = {id2attrs[wid][1]} and location = '{id2attrs[wid][2]}';"
            for wid in query_ids
        ])

        print(">> Executing queries without index...")
        t1, out1 = measure_query(query_sql)
        print(f"   ⏱️ No-index query time: {t1:.4f}s")

        print(">> Creating complex indexes...")
        index_statements = [
            "create index warehouse(w_id, flo, capacity);"
        ]
        for stmt in index_statements:
            res = run_client(stmt)
            if res.returncode != 0:
                print(f"[ERROR] Create index failed:\n{res.stderr}", file=sys.stderr)
                return
        print("   ✅ Indexes created")

        print(">> Executing queries with indexes...")
        t2, out2 = measure_query(query_sql)
        print(f"   ⏱️ Indexed query time: {t2:.4f}s")

        print(">> Comparing results...")
        if out1 == out2:
            print("   ✅ Results match")
        else:
            print("   ❗ Results differ, diff:")
            for line in difflib.unified_diff(
                out1.splitlines(), out2.splitlines(),
                fromfile="before_index", tofile="after_index", lineterm=""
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
