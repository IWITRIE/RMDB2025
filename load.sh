#!/bin/bash

# 获取脚本所在目录的绝对路径
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" &> /dev/null && pwd)"
PROJECT_ROOT="$SCRIPT_DIR"

# 项目配置使用相对路径
SQL_FILES_DIR="sql_tests"
SERVER_PID=""
GENERATE_SRC="generate_data/generate_data_file.cpp"
GENERATE_BINARY="build/bin/generate_data"
RMDB_BINARY="build/bin/rmdb"
CLIENT_BINARY="rmdb_client/build/rmdb_client"
LOAD_SQL="$SQL_FILES_DIR/load.sql"

# 颜色
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log_info() {
    echo -e "${GREEN}[INFO]${NC} $1"
}
log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 编译主项目
compile_project() {
    log_info "编译主项目中..."
    cd "$SCRIPT_DIR"
    if bash rebuild.sh >run_compile.log 2>&1; then
        log_info "主项目编译完成"
        return 0
    else
        log_error "主项目编译失败"
        cat run_compile.log
        return 1
    fi
}


# 启动服务端
start_server() {
    log_info "启动 rmdb 服务端..."
    cd "$SCRIPT_DIR/build"
    if [ ! -x "bin/rmdb" ]; then
        chmod +x "bin/rmdb"
    fi
    "./bin/rmdb" test > /dev/null 2>rmdb_error.log &
    SERVER_PID=$!
    sleep 2
    if kill -0 $SERVER_PID 2>/dev/null; then
        log_info "服务端已启动 (PID: $SERVER_PID)"
        return 0
    else
        log_error "服务端启动失败"
        cat rmdb_error.log
        return 1
    fi
}

# 获取当前时间戳（毫秒），兼容 macOS 和 Linux
get_timestamp_ms() {
    if command -v gdate >/dev/null 2>&1; then
        gdate +%s%3N
    else
        date +%s%3N
    fi
}

# 执行 load.sql
run_load_sql() {
    if [ ! -f "$SCRIPT_DIR/$SQL_FILES_DIR/load.sql" ]; then
        log_error "load.sql 不存在: $SQL_FILES_DIR/load.sql"
        return 1
    fi

    log_info "执行 load.sql ..."
    cd "$SCRIPT_DIR/rmdb_client/build"

    local start_time=$(get_timestamp_ms)

    # 执行并收集输出
    local output
    output=$( 
        {
            cat "$SCRIPT_DIR/$SQL_FILES_DIR/load.sql"
            echo "exit;"
        } | "./rmdb_client" 2>&1
    )

    local end_time=$(get_timestamp_ms)
    local duration=$((end_time - start_time))

    # 输出到终端
    echo "$output"

    # 保存日志
    echo "$output" > "$SCRIPT_DIR/load_sql_output.log"

    # 可选：自动检测是否含有 [ERROR] 或其他错误标志
    if echo "$output" | grep -q "\[ERROR\]"; then
        log_error "load.sql 执行过程中出现错误，请查看 load_sql_output.log"
        return 1
    fi

    echo -e "${BLUE}load.sql 执行耗时: ${duration} ms${NC}"
}

# 停止服务端
stop_server() {
    if [ ! -z "$SERVER_PID" ] && kill -0 "$SERVER_PID" 2>/dev/null; then
        kill "$SERVER_PID"
        wait "$SERVER_PID" 2>/dev/null
        # 杀死所有 rmdb 相关进程（可选，防止残留）
        pkill -f "./bin/rmdb" 2>/dev/null
        log_info "服务端已停止"
    fi
}

# 自动清理
cleanup() {
    stop_server
}
trap cleanup EXIT INT TERM

# 主流程
main() {
    if compile_project && start_server; then
        run_load_sql
    else
        log_error "某一阶段失败，终止流程"
        exit 1
    fi
}

main "$@"
