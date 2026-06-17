#!/usr/bin/env bash
#
# 一键编译脚本 — ChatServer + ChatClient
# 用法:
#   ./build.sh           # 配置并编译
#   ./build.sh --clean   # 清除构建缓存后重新编译
#

set -euo pipefail

# ---------- 颜色 ----------
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'   # 复原

# ---------- 项目根目录 ----------
PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"
BIN_DIR="${PROJECT_DIR}/bin"

# ---------- 参数 ----------
CLEAN_MODE=0
if [[ "${1:-}" == "--clean" ]]; then
    CLEAN_MODE=1
fi

# ---------- 函数 ----------
print_ok()    { echo -e "${GREEN}[  OK  ]${NC} $*"; }
print_warn()  { echo -e "${YELLOW}[ WARN ]${NC} $*"; }
print_err()   { echo -e "${RED}[ERROR ]${NC} $*"; }
print_info()  { echo -e "${CYAN}[ INFO ]${NC} $*"; }
print_title() { echo -e "\n${CYAN}===== $* =====${NC}"; }

check_cmd() {
    if ! command -v "$1" &>/dev/null; then
        print_err "未找到命令: $1，请先安装。"
        return 1
    fi
}

# ---------- 标题 ----------
print_title "ChatServer 项目编译脚本"

# ---------- 1. 依赖检查 ----------
print_info "检查编译工具链..."
check_cmd cmake
check_cmd make
check_cmd g++
print_ok "cmake / make / g++ 均已就绪"

print_info "检查第三方库头文件..."
MISSING_LIBS=()
for header in "muduo/net/TcpServer.h" "hiredis/hiredis.h" "glog/logging.h" "mysql/mysql.h"; do
    if ! find /usr/include /usr/local/include -name "$(basename "$header")" -path "*$(dirname "$header")*" 2>/dev/null | grep -q .; then
        MISSING_LIBS+=("$header")
    fi
done

if [[ ${#MISSING_LIBS[@]} -gt 0 ]]; then
    print_warn "以下库头文件未找到 (编译可能失败):"
    for h in "${MISSING_LIBS[@]}"; do
        echo "        $h"
    done
else
    print_ok "muduo / hiredis / glog / mysqlclient 头文件均已找到"
fi

# ---------- 2. 清理 ----------
if [[ "$CLEAN_MODE" -eq 1 ]]; then
    print_info "清理构建缓存..."
    rm -rf "$BUILD_DIR"
    print_ok "已删除 ${BUILD_DIR}"
fi

# ---------- 3. CMake 配置 ----------
print_title "CMake 配置"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

cmake "$PROJECT_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    || { print_err "CMake 配置失败"; exit 1; }
print_ok "CMake 配置完成"

# ---------- 4. 编译 ----------
print_title "开始编译"
CPU_COUNT=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
cmake --build . --parallel "$CPU_COUNT" \
    || { print_err "编译失败"; exit 1; }
print_ok "编译完成"

# ---------- 5. 输出结果 ----------
print_title "编译产物"

if [[ -f "${BIN_DIR}/ChatServer" ]]; then
    print_ok "ChatServer  →  ${GREEN}${BIN_DIR}/ChatServer${NC}"
fi
if [[ -f "${BIN_DIR}/ChatClient" ]]; then
    print_ok "ChatClient  →  ${GREEN}${BIN_DIR}/ChatClient${NC}"
fi

echo ""
echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}  编译成功!${NC}"
echo -e "${GREEN}========================================${NC}"
