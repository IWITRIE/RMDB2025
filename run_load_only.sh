#!/bin/bash

# 项目配置
PROJECT_ROOT="/Users/wangyumeng/db"
SQL_FILES_DIR="$PROJECT_ROOT/sql_tests"
SERVER_PID=""
GENERATE_SRC="$PROJECT_ROOT/generate_data/generate_data_file.cpp"
GENERATE_BINARY="$PROJECT_ROOT/build/bin/generate_data"
RMDB_BINARY="$PROJECT_ROOT/build/bin/rmdb"
CLIENT_BINARY="$PROJECT_ROOT/rmdb_client/build/rmdb_client"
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
    cd "$PROJECT_ROOT"
    if bash run.sh >run_compile.log 2>&1; then
        log_info "主项目编译完成"
        return 0
    else
        log_error "主项目编译失败"
        cat run_compile.log
        return 1
    fi
}

# 编译 generate_data_file.cpp 单独生成
compile_generate_data() {
    log_info "编译 generate_data_file.cpp ..."
    mkdir -p "$PROJECT_ROOT/build/bin"

    g++ \
        "$PROJECT_ROOT/generate_data/generate_data_file.cpp" \
        "$PROJECT_ROOT/generate_data/random.cpp" \
        "$PROJECT_ROOT/generate_data/clock.cpp" \
        -o "$PROJECT_ROOT/build/bin/generate_data" \
        -std=c++17 \
        -I"$PROJECT_ROOT/generate_data" \
        > generate_compile.log 2>&1

    if [ $? -eq 0 ]; then
        log_info "generate_data 编译完成"
        return 0
    else
        log_error "generate_data 编译失败"
        cat generate_compile.log
        return 1
    fi
}

# 生成 CSV 数据
generate_data() {
    log_info "运行 generate_data..."
    cd "$PROJECT_ROOT/build"
    if [ ! -f "$GENERATE_BINARY" ]; then
        log_error "未找到生成器: $GENERATE_BINARY"
        return 1
    fi
    if "$GENERATE_BINARY" > generate_data.log 2>&1; then
        log_info "数据生成成功"
        return 0
    else
        log_error "数据生成失败"
        cat generate_data.log
        return 1
    fi
}

# 启动服务端
start_server() {
    log_info "启动 rmdb 服务端..."
    cd "$PROJECT_ROOT/build"
    if [ ! -x "$RMDB_BINARY" ]; then
        chmod +x "$RMDB_BINARY"
    fi
    "$RMDB_BINARY" test > /dev/null 2>rmdb_error.log &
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

# 执行 load.sql
run_load_sql() {
    if [ ! -f "$LOAD_SQL" ]; then
        log_error "load.sql 不存在: $LOAD_SQL"
        return 1
    fi

    log_info "执行 load.sql ..."
    cd "$PROJECT_ROOT/rmdb_client/build"

    local start_time=$(gdate +%s%3N)

    # 执行并收集输出
    local output
    output=$( 
        {
            cat "$LOAD_SQL"
            echo "exit;"
        } | "$CLIENT_BINARY" 2>&1
    )

    local end_time=$(gdate +%s%3N)
    local duration=$((end_time - start_time))

    # 输出到终端
    echo "$output"

    # 保存日志
    echo "$output" > "$PROJECT_ROOT/load_sql_output.log"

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
    if compile_project && compile_generate_data && generate_data && start_server; then
        run_load_sql
    else
        log_error "某一阶段失败，终止流程"
        exit 1
    fi
}

main "$@"
