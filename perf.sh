#!/bin/bash
set -euo pipefail

# 路径
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" &> /dev/null && pwd)"
PROJECT_ROOT="$SCRIPT_DIR"

SQL_FILES_DIR="sql_tests"
SERVER_PID=""
RMDB_BINARY="build/bin/rmdb"
CLIENT_BINARY="rmdb_client/build/rmdb_client"
LOAD_SQL="$SQL_FILES_DIR/load.sql"

# 颜色
GREEN='\033[0;32m'; RED='\033[0;31m'; YELLOW='\033[1;33m'; BLUE='\033[0;34m'; NC='\033[0m'
log_info(){ echo -e "${GREEN}[INFO]${NC} $1"; }
log_warn(){ echo -e "${YELLOW}[WARN]${NC} $1"; }
log_error(){ echo -e "${RED}[ERROR]${NC} $1"; }

# 编译
compile_project() {
    log_info "编译主项目中..."
    cd "$SCRIPT_DIR"
    if bash rebuild.sh > run_compile.log 2>&1; then
        log_info "主项目编译完成"
    else
        log_error "主项目编译失败"; cat run_compile.log; return 1
    fi
}

# 启动服务端
start_server() {
    log_info "启动 rmdb 服务端..."
    cd "$SCRIPT_DIR/build"
    if [ ! -x "bin/rmdb" ]; then chmod +x "bin/rmdb"; fi
    "./bin/rmdb" test > /dev/null 2> rmdb_error.log &
    SERVER_PID=$!
    sleep 1.5
    if kill -0 "$SERVER_PID" 2>/dev/null; then
        log_info "服务端已启动 (PID: $SERVER_PID)"
    else
        log_error "服务端启动失败"; cat rmdb_error.log; return 1
    fi
}

# 停止服务端
stop_server() {
    if [ -n "${SERVER_PID:-}" ] && kill -0 "$SERVER_PID" 2>/dev/null; then
        kill "$SERVER_PID" || true
        wait "$SERVER_PID" 2>/dev/null || true
        pkill -f "./bin/rmdb" 2>/dev/null || true
        log_info "服务端已停止"
    fi
}

cleanup(){ stop_server; }
trap cleanup EXIT INT TERM

# 时间戳(ms)
get_timestamp_ms() {
    if command -v gdate >/dev/null 2>&1; then gdate +%s%3N; else date +%s%3N; fi
}

# 整体跑（保持原行为）
run_load_sql() {
    local sql_path="$SCRIPT_DIR/$LOAD_SQL"
    if [ ! -f "$sql_path" ]; then log_error "load.sql 不存在: $LOAD_SQL"; return 1; fi

    log_info "执行 load.sql ..."
    cd "$SCRIPT_DIR/rmdb_client/build"
    local start_time=$(get_timestamp_ms)
    local output
    output=$({ cat "$sql_path"; echo "exit;"; } | "./rmdb_client" 2>&1)
    local end_time=$(get_timestamp_ms); local duration=$((end_time - start_time))

    echo "$output" | tee "$SCRIPT_DIR/load_sql_output.log" >/dev/null
    if echo "$output" | grep -q "\[ERROR\]"; then
        log_error "load.sql 执行过程中出现错误，请查看 load_sql_output.log"; return 1
    fi
    echo -e "${BLUE}load.sql 执行耗时: ${duration} ms${NC}"
}

# 切分 SQL：有分号→按分号；否则→按非空行。输出以 NUL 分隔。
split_sqls() {
    local sql_file="$1"
    if grep -q ";" "$sql_file"; then
        tr -d '\r' < "$sql_file" | awk '
          BEGIN { RS=";"; ORS="\0" }
          {
            gsub(/\r/,"");
            gsub(/^[ \t]*[A-Za-z_]+>[ \t]*/,"");         # 去提示符 e.g. Rucbase>
            gsub(/--[^\n]*\n/,"\n");                      # 行注释
            gsub(/\/\*([^*]|\*+[^*\/])*\*\//,"");         # 块注释
            gsub(/^[ \t\r\n]+|[ \t\r\n]+$/,"");           # trim
            if (length($0) > 0) print $0;
          }'
    else
        tr -d '\r' < "$sql_file" | awk '
          BEGIN { ORS="\0" }
          {
            line=$0;
            sub(/^[ \t]*[A-Za-z_]+>[ \t]*/,"", line);     # 提示符
            sub(/--[^\n]*$/, "", line);                   # 行注释
            sub(/^[ \t]+/,"", line); sub(/[ \t]+$/,"", line);
            if (length(line) > 0) print line;
          }'
    fi
}

# 用 xctrace 对单条 SQL 采样
profile_one_sql() {
    local sql_stmt="$1"
    local outdir="$2"
    mkdir -p "$outdir"

    # 末尾补分号，防止客户端不执行
    [[ "$sql_stmt" == *";" ]] || sql_stmt="${sql_stmt};"

    local clean=$(echo "$sql_stmt" | tr -d '\n' | sed 's/^[ \t\r\n]*//; s/[ \t\r\n]*$//')
    local short=$(echo "$clean" | cut -c1-60 | tr ' /:*?"<>|()' '_' )
    local ts=$(date +%Y%m%d-%H%M%S)
    local tag="${ts}_${short}"

    local trace_path="${outdir}/${tag}.trace"
    local log_path="${outdir}/${tag}.xctrace.log"
    local sql_txt="${outdir}/${tag}.sql.txt"
    local TL="${SQL_TRACE_SECS:-8}"  # 每条 SQL 采样秒数，可用环境变量覆盖

    echo "$sql_stmt" > "$sql_txt"
    log_info "Profiling SQL (${TL}s): ${clean}"

    # 启动采样（Time Profiler），固定时长，等待自然结束以确保落盘
    xctrace record \
      --template 'Time Profiler' \
      --pid "${SERVER_PID}" \
      --output "${trace_path}" \
      --time-limit "${TL}s" \
      --format trace \
      >"$log_path" 2>&1 &

    local XCPID=$!
    sleep 0.2

    # 执行单条 SQL（随后 exit）
    pushd "$SCRIPT_DIR/rmdb_client/build" >/dev/null
    printf '%s\nexit;\n' "$sql_stmt" | ./rmdb_client >/dev/null 2>&1 || true
    popd >/dev/null

    # 等待采样结束
    wait "$XCPID" || true

    # 校验结果
    if [ -d "$trace_path" ] || [ -f "$trace_path" ]; then
        log_info "Trace OK: $trace_path   (log: $log_path)"
    else
        log_error "未生成 trace：$trace_path"
        log_warn  "请查看日志：$log_path"
    fi
}

# 逐句采样跑 load.sql
profile_load_sql() {
    local sql_path="$SCRIPT_DIR/$LOAD_SQL"
    if [ ! -f "$sql_path" ]; then log_error "load.sql 不存在: $LOAD_SQL"; return 1; fi
    if ! command -v xctrace >/dev/null 2>&1; then
        log_error "未找到 xctrace。先执行：xcode-select --install"; return 1
    fi
    if ! xctrace list templates | grep -q '^ *Time Profiler *$'; then
        log_error "未找到模板 'Time Profiler'（请安装/打开 Xcode）"
        xctrace list templates | sed 's/^/[TEMPLATE]/'; return 1
    fi
    log_info "若提示权限，请到 系统设置 → 隐私与安全 → 开发者工具，勾选你的终端（Terminal/iTerm/VSCode），重启终端。"

    local OUTDIR="$SCRIPT_DIR/perf_sql"
    mkdir -p "$OUTDIR"

    log_info "逐句切分 load.sql 并用 xctrace 逐句采样（Time Profiler）..."
    local count=0
    while IFS= read -r -d '' stmt; do
        local clean=$(echo "$stmt" | sed 's/^[ \t\r\n]*//; s/[ \t\r\n]*$//')
        [[ -z "$clean" ]] && continue
        count=$((count+1))
        profile_one_sql "$clean" "$OUTDIR"
    done < <(split_sqls "$sql_path")

    log_info "共处理 SQL 条数：$count"
    log_info "全部 .trace 在: $OUTDIR ；用 Instruments 打开查看 Call Tree/Heaviest Stack。"
}

# 主流程
main() {
    local mode="${1:-run}"   # run | profile
    if compile_project && start_server; then
        if [ "$mode" = "profile" ]; then
            profile_load_sql
        else
            run_load_sql
        fi
    else
        log_error "某一阶段失败，终止流程"; exit 1
    fi
}

main "$@"
