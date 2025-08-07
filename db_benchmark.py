#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
db_benchmark.py
========================================
• generate      —— 依据 CSV 采样 (w_id,d_id) 并输出填充好的 SQL
• evaluate      —— 直接用 CSV 快照做三条业务规则校验
• evaluate-db   —— 调用 rmdb_client 对实时数据库做同样校验

依赖：pandas  (pip install pandas)
环境变量 RMDB_CLIENT_BIN 可覆盖客户端路径
"""

from __future__ import annotations
import argparse
import os
import re
import subprocess
import sys
import random
from pathlib import Path
from typing import Dict, List, Tuple, Any

import pandas as pd

pd.options.mode.chained_assignment = None  # silence SettingWithCopyWarning

# ───────────────────────── SQL 模板 ───────────────────────── #
TEMPLATES: List[str] = [
    # 第 1 组
    "select d_next_o_id from district where d_w_id=:w_id and d_id=:d_id;",
    "select MAX(o_id)  as max_o_id  from orders      where o_w_id=:w_id and o_d_id=:d_id;",
    "select MAX(no_o_id) as max_no_o_id from new_orders where no_w_id=:w_id and no_d_id=:d_id;",
    # 第 2 组
    "select COUNT(no_o_id) as count_no_o_id from new_orders where no_w_id=:w_id and no_d_id=:d_id;",
    "select MAX(no_o_id)   as max_no_o_id   from new_orders where no_w_id=:w_id and no_d_id=:d_id;",
    "select MIN(no_o_id)   as min_no_o_id   from new_orders where no_w_id=:w_id and no_d_id=:d_id;",
    # 第 3 组
    "select SUM(o_ol_cnt)  as sum_ol_cnt  from orders      where o_w_id=:w_id and o_d_id=:d_id;",
    "select COUNT(ol_o_id) as count_ol_o_id from order_line where ol_w_id=:w_id and ol_d_id=:d_id;",
]
PLACEHOLDER_RE = re.compile(r":([A-Za-z0-9_]+)")

# ───────────────────────── RMDB 客户端 ───────────────────────── #
SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_BIN = SCRIPT_DIR / "rmdb_client" / "build" / "rmdb_client"
CLIENT_BIN = Path(os.getenv("RMDB_CLIENT_BIN", DEFAULT_BIN))


def run_client(sql: str) -> subprocess.CompletedProcess:
    """
    调用 rmdb_client，返回 subprocess.CompletedProcess
    （参照 compare_index.py 实现风格）
    """
    sql = sql.strip()
    if not sql.endswith(";"):
        sql += ";"
    sql += "\nexit;\n"

    return subprocess.run(
        [str(CLIENT_BIN)],
        input=sql,
        capture_output=True,
        text=True,
        cwd=CLIENT_BIN.parent,  # 保证运行目录一致
    )


# ───────────────────────── 通用工具 ───────────────────────── #
def fill_template(tmpl: str, mapping: Dict[str, Any]) -> str:
    def repl(m):
        key = m.group(1)
        if key not in mapping:
            raise KeyError(f"模板占位符 :{key} 缺少替换值")
        return str(mapping[key])

    return PLACEHOLDER_RE.sub(repl, tmpl)


def load_csv_tables(data_dir: str) -> Dict[str, pd.DataFrame]:
    tables: Dict[str, pd.DataFrame] = {}
    for file in Path(data_dir).glob("*.csv"):
        tables[file.stem] = pd.read_csv(file)
    needed = {"district", "orders", "new_orders", "order_line"}
    miss = needed - tables.keys()
    if miss:
        raise FileNotFoundError("缺少表格 CSV：" + ", ".join(miss))
    return tables


def extract_pairs(tables: Dict[str, pd.DataFrame]) -> pd.DataFrame:
    df = tables["district"][["d_w_id", "d_id"]].drop_duplicates()
    for tab, w, d in [
        ("orders", "o_w_id", "o_d_id"),
        ("new_orders", "no_w_id", "no_d_id"),
        ("order_line", "ol_w_id", "ol_d_id"),
    ]:
        df = df.merge(
            tables[tab][[w, d]].drop_duplicates(),
            left_on=["d_w_id", "d_id"],
            right_on=[w, d],
            how="inner",
        )
    df = df[["d_w_id", "d_id"]].drop_duplicates()
    df.rename(columns={"d_w_id": "w_id"}, inplace=True)
    return df.sort_values(["w_id", "d_id"]).reset_index(drop=True)


# ───────────────────────── generate ───────────────────────── #
def generate_sql(data_dir: str, output: str, limit: int | None, seed: int | None):
    if seed is not None:
        random.seed(seed)
    tables = load_csv_tables(data_dir)
    pairs = extract_pairs(tables)
    if limit is not None:
        pairs = pairs.head(limit)

    with open(output, "w", encoding="utf-8") as fp:
        for _, row in pairs.iterrows():
            mapping = row.to_dict()
            for tmpl in TEMPLATES:
                fp.write(fill_template(tmpl, mapping) + "\n")
            fp.write("\n")
    print(f"✅ 生成 {len(pairs)} 组 × {len(TEMPLATES)} 条 SQL → {output}")


# ───────────────────────── evaluate（离线 CSV） ───────────────────────── #
def evaluate_once(w_id: int, d_id: int, t: Dict[str, pd.DataFrame]) -> List[str]:
    fail: List[str] = []
    dist = t["district"].query("d_w_id == @w_id and d_id == @d_id")
    if dist.empty:
        fail.append("district 行缺失")
        return fail
    d_next_o_id = int(dist["d_next_o_id"].iloc[0])

    ords = t["orders"].query("o_w_id  == @w_id and o_d_id  == @d_id")
    new = t["new_orders"].query("no_w_id == @w_id and no_d_id == @d_id")
    line = t["order_line"].query("ol_w_id == @w_id and ol_d_id == @d_id")

    max_o_id = int(ords["o_id"].max()) if not ords.empty else None
    max_no_id = int(new["no_o_id"].max()) if not new.empty else None
    if not (d_next_o_id - 1 == max_o_id == max_no_id):
        fail.append(
            f"规则1失败: d_next_o_id={d_next_o_id}, max_o_id={max_o_id}, max_no_o_id={max_no_id}"
        )

    cnt_no = int(new["no_o_id"].count()) if not new.empty else None
    min_no = int(new["no_o_id"].min()) if not new.empty else None
    if cnt_no is None or min_no is None or max_no_id is None:
        fail.append("规则2失败: new_orders 数据缺失")
    elif cnt_no != (max_no_id - min_no + 1):
        fail.append(f"规则2失败: COUNT={cnt_no}, max-min={max_no_id-min_no}")

    sum_cnt = int(ords["o_ol_cnt"].sum()) if not ords.empty else None
    cnt_ol = int(line["ol_o_id"].count()) if not line.empty else None
    if sum_cnt != cnt_ol:
        fail.append(f"规则3失败: SUM(o_ol_cnt)={sum_cnt}, COUNT(ol_o_id)={cnt_ol}")
    return fail


def evaluate_csv(data_dir: str):
    tables = load_csv_tables(data_dir)
    pairs = extract_pairs(tables)
    bad: List[Tuple[int, int, List[str]]] = []
    for _, r in pairs.iterrows():
        w_id, d_id = int(r["w_id"]), int(r["d_id"])
        fails = evaluate_once(w_id, d_id, tables)
        if fails:
            bad.append((w_id, d_id, fails))
    if not bad:
        print(f"🎉 离线 CSV：{len(pairs)} 组全部通过")
    else:
        print(f"❌ 离线 CSV：{len(bad)} 组不满足规则")
        for w, d, fs in bad:
            print(f"  (w_id={w}, d_id={d})")
            for f in fs:
                print("    -", f)


# ───────────────────────── evaluate-db（在线 RMDB） ───────────────────────── #
VALUE_RE = re.compile(r"[-+]?\d+(?:\.\d+)?")


def fetch_scalar(sql: str) -> int | None:
    res = run_client(sql)
    if res.returncode != 0:
        print("[ERROR] SQL 执行失败：", res.stderr, file=sys.stderr)
        sys.exit(1)
    m = VALUE_RE.search(res.stdout)
    return int(float(m.group(0))) if m else None


def evaluate_db(pairs: List[Tuple[int, int]]):
    bad: List[Tuple[int, int, List[str]]] = []
    for w_id, d_id in pairs:
        fail: List[str] = []

        d_next_o_id = fetch_scalar(
            f"select d_next_o_id from district where d_w_id={w_id} and d_id={d_id};"
        )
        max_o_id = fetch_scalar(
            f"select MAX(o_id) from orders where o_w_id={w_id} and o_d_id={d_id};"
        )
        max_no_id = fetch_scalar(
            f"select MAX(no_o_id) from new_orders where no_w_id={w_id} and no_d_id={d_id};"
        )
        if d_next_o_id is None or max_o_id is None or max_no_id is None:
            fail.append(
                f"规则1失败: d_next_o_id={d_next_o_id}, max_o_id={max_o_id}, max_no_o_id={max_no_id}"
            )
        elif not (d_next_o_id - 1 == max_o_id == max_no_id):
            fail.append(
                f"规则1失败: d_next_o_id={d_next_o_id}, max_o_id={max_o_id}, max_no_o_id={max_no_id}"
            )

        cnt_no = fetch_scalar(
            f"select COUNT(no_o_id) from new_orders where no_w_id={w_id} and no_d_id={d_id};"
        )
        min_no = fetch_scalar(
            f"select MIN(no_o_id) from new_orders where no_w_id={w_id} and no_d_id={d_id};"
        )
        if cnt_no is None or min_no is None or max_no_id is None:
            fail.append("规则2失败: new_orders 数据缺失")
        elif cnt_no != (max_no_id - min_no + 1):
            fail.append(f"规则2失败: COUNT={cnt_no}, max-min={max_no_id-min_no}")

        sum_cnt = fetch_scalar(
            f"select SUM(o_ol_cnt) from orders where o_w_id={w_id} and o_d_id={d_id};"
        )
        cnt_ol = fetch_scalar(
            f"select COUNT(ol_o_id) from order_line where ol_w_id={w_id} and ol_d_id={d_id};"
        )
        if sum_cnt != cnt_ol:
            fail.append(f"规则3失败: SUM(o_ol_cnt)={sum_cnt}, COUNT(ol_o_id)={cnt_ol}")

        if fail:
            bad.append((w_id, d_id, fail))
            print(f"❌ 规则校验失败 (w_id={w_id}, d_id={d_id}):")
            for f in fail:
                print("  -", f)

    if not bad:
        print(f"🎉 在线 DB：{len(pairs)} 组全部通过")
    else:
        print(f"❌ 在线 DB：{len(bad)} 组不满足规则")
        for w, d, fs in bad:
            print(f"  (w_id={w}, d_id={d})")
            for f in fs:
                print("    -", f)


# ───────────────────────── CLI ───────────────────────── #
def build_cli() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(description="RMDB 评测脚本")
    sub = p.add_subparsers(dest="cmd", required=True)

    g = sub.add_parser("generate", help="根据 CSV 生成填充 SQL")
    g.add_argument("--data-dir", required=True)
    g.add_argument("--output", required=True)
    g.add_argument("--limit", type=int, default=None)
    g.add_argument("--seed", type=int, default=None)

    e = sub.add_parser("evaluate", help="使用 CSV 快照做一致性校验")
    e.add_argument("--data-dir", required=True)

    db = sub.add_parser("evaluate-db", help="调用 rmdb_client 做实时校验")
    db.add_argument(
        "--pairs-file", type=str, help="CSV，包含 w_id,d_id 列；若省略则随机采样"
    )
    db.add_argument(
        "--limit",
        type=int,
        default=100,
        help="未指定 pairs-file 时从 district 随机抽样多少组",
    )

    return p


def main():
    cli = build_cli().parse_args()
    if cli.cmd == "generate":
        generate_sql(cli.data_dir, cli.output, cli.limit, cli.seed)
    elif cli.cmd == "evaluate":
        evaluate_csv(cli.data_dir)
    elif cli.cmd == "evaluate-db":
        if cli.pairs_file:
            df = pd.read_csv(cli.pairs_file)[["w_id", "d_id"]]
            pairs = list(map(tuple, df.values))
        else:
            # 用 run_client 随机取 district 里的组合
            sql = f"select d_w_id, d_id from district order by random() limit {cli.limit};"
            res = run_client(sql)
            pairs = []
            for line in res.stdout.splitlines():
                m = VALUE_RE.findall(line)
                if len(m) >= 2:
                    pairs.append((int(m[0]), int(m[1])))
        evaluate_db(pairs)
    else:
        raise RuntimeError("未知子命令")


if __name__ == "__main__":
    main()
