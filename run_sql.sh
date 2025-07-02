#!/bin/bash

# 配置
PROJECT_ROOT="/root/sqldb/db"
SQL_FILES_DIR="$PROJECT_ROOT/sql_tests"
SERVER_PID=""

# 颜色定义
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m'

# 日志函数
log_info() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 编译项目
compile_project() {
    log_info "开始编译项目..."
    cd "$PROJECT_ROOT"
    
    if bash run.sh > /dev/null 2>&1; then
        log_info "编译完成"
        return 0
    else
        log_error "编译失败"
        return 1
    fi
}

# 启动服务端
start_server() {
    log_info "启动服务端..."
    cd "$PROJECT_ROOT/build"
    
    ./bin/rmdb test > /dev/null 2>&1 &
    SERVER_PID=$!
    
    # 等待服务端启动
    sleep 3
    
    if kill -0 $SERVER_PID 2>/dev/null; then
        log_info "服务端启动成功 (PID: $SERVER_PID)"
        return 0
    else
        log_error "服务端启动失败"
        return 1
    fi
}

# 停止服务端
stop_server() {
    if [ ! -z "$SERVER_PID" ] && kill -0 $SERVER_PID 2>/dev/null; then
        kill $SERVER_PID 2>/dev/null
        wait $SERVER_PID 2>/dev/null
        log_info "服务端已停止"
    fi
}

# 执行单个SQL文件
run_sql_file() {
    local sql_file=$1
    local filename=$(basename "$sql_file")
    
    echo
    echo "============================================================"
    echo -e "${BLUE}执行文件: $filename${NC}"
    echo "============================================================"
    
    # 显示SQL内容
    echo -e "${YELLOW}SQL内容:${NC}"
    echo "----------------------------------------"
    cat "$sql_file"
    echo "----------------------------------------"
    
    # 执行SQL
    echo -e "${YELLOW}执行结果:${NC}"
    cd "$PROJECT_ROOT/rmdb_client/build"
    
    # 修复：使用更兼容的方式添加exit命令并执行
    {
        cat "$sql_file"
        echo "exit;"
    } | ./rmdb_client 2>&1
    
    echo
}

# 逐行执行SQL文件
execute_sql_file_line_by_line() {
    local sql_file=$1
    local filename=$(basename "$sql_file")
    
    echo
    echo "============================================================"
    echo -e "${BLUE}逐行执行文件: $filename${NC}"
    echo "============================================================"
    
    # 读取并执行SQL文件中的语句
    while IFS= read -r line || [[ -n "$line" ]]; do
        # 移除前后空格
        line=$(echo "$line" | xargs)
        # 跳过空行和注释行
        if [ -n "$line" ] && [[ ! "$line" =~ ^-- ]]; then
            echo -e "${YELLOW}执行语句:${NC} $line"
            echo "$line" | "$PROJECT_ROOT/rmdb_client/build/rmdb_client" --sql
            # 添加0.1秒延迟确保命令完成处理
            sleep 0.1
        fi
    done < "$sql_file"
    
    echo "============================================================"
    echo -e "${GREEN}文件 $filename 执行完成!${NC}"
    echo "============================================================"
}

# 运行所有SQL文件
run_all_sql_files() {
    if [ ! -d "$SQL_FILES_DIR" ]; then
        log_error "SQL文件目录不存在: $SQL_FILES_DIR"
        return 1
    fi
    
    # 修复：使用更兼容的方式获取SQL文件列表
    local sql_files=""
    sql_files=$(find "$SQL_FILES_DIR" -name "*.sql" -type f | sort)
    
    if [ -z "$sql_files" ]; then
        log_error "在目录 $SQL_FILES_DIR 中未找到SQL文件"
        return 1
    fi
    
    # 计算文件数量
    local file_count=0
    for file in $sql_files; do
        file_count=$((file_count + 1))
    done
    
    log_info "找到 $file_count 个SQL文件"
    
    local count=1
    for sql_file in $sql_files; do
        echo -e "\n${GREEN}[${count}/${file_count}]${NC}"
        run_sql_file "$sql_file"
        count=$((count + 1))
        
        # 文件间稍作停顿
        if [ $count -le $file_count ]; then
            sleep 1
        fi
    done
    
    echo "============================================================"
    echo -e "${GREEN}所有SQL文件执行完成!${NC}"
    echo "============================================================"
}

# 运行单个指定的SQL文件
run_single_sql_file() {
    local filename=$1
    local sql_file="$SQL_FILES_DIR/$filename"
    
    if [ ! -f "$sql_file" ]; then
        log_error "文件不存在: $sql_file"
        return 1
    fi
    
    run_sql_file "$sql_file"
}

# 清理函数
cleanup() {
    stop_server
}

# 信号处理
trap cleanup EXIT INT TERM

# 显示帮助
show_help() {
    echo "简单SQL评测机"
    echo
    echo "用法:"
    echo "  $0                # 运行所有SQL文件"
    echo "  $0 filename.sql   # 运行指定SQL文件"
    echo "  $0 -h|--help      # 显示帮助"
    echo
    echo "配置:"
    echo "  项目根目录: $PROJECT_ROOT"
    echo "  SQL文件目录: $SQL_FILES_DIR"
}

# 主函数
main() {
    case "$1" in
        -h|--help)
            show_help
            exit 0
            ;;
        "")
            # 运行所有文件
            if compile_project && start_server; then
                run_all_sql_files
            fi
            ;;
        *)
            # 运行指定文件
            if compile_project && start_server; then
                run_single_sql_file "$1"
            fi
            ;;
    esac
}

main "$@"