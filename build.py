#!/usr/bin/env python3
"""
一键编译脚本 (跨平台) — ChatServer + ChatClient
Python 3.6+

用法:
  python3 build.py           # 配置并编译
  python3 build.py --clean   # 清除构建缓存后重新编译
"""

import os
import sys
import shutil
import subprocess
from pathlib import Path


# ---------- 终端颜色 ----------
class Color:
    RED    = "\033[0;31m"
    GREEN  = "\033[0;32m"
    YELLOW = "\033[1;33m"
    CYAN   = "\033[0;36m"
    NC     = "\033[0m"

    @staticmethod
    def enable():
        """Windows 下启用 ANSI 颜色"""
        if sys.platform == "win32":
            try:
                import ctypes
                kernel32 = ctypes.windll.kernel32
                kernel32.SetConsoleMode(kernel32.GetStdHandle(-11), 7)
            except Exception:
                pass


# ---------- 打印 ----------
def ok(msg):
    print(f"{Color.GREEN}[  OK  ]{Color.NC} {msg}")

def warn(msg):
    print(f"{Color.YELLOW}[ WARN ]{Color.NC} {msg}")

def err(msg):
    print(f"{Color.RED}[ERROR ]{Color.NC} {msg}")

def info(msg):
    print(f"{Color.CYAN}[ INFO ]{Color.NC} {msg}")

def title(msg):
    print(f"\n{Color.CYAN}===== {msg} ====={Color.NC}")


# ---------- 路径 ----------
PROJECT_DIR = Path(__file__).resolve().parent
BUILD_DIR   = PROJECT_DIR / "build"
BIN_DIR     = PROJECT_DIR / "bin"


# ---------- 检查命令是否存在 ----------
def which(cmd: str) -> bool:
    return shutil.which(cmd) is not None


# ---------- 查找头文件 ----------
def has_header(header: str) -> bool:
    """在常见系统 include 路径中查找头文件"""
    search_dirs = [
        Path("/usr/include"),
        Path("/usr/local/include"),
        Path("/opt/homebrew/include"),          # macOS Homebrew ARM
        Path("/usr/local/opt"),                 # macOS Homebrew x86
    ]
    name = Path(header).name
    subdir = str(Path(header).parent)

    for base in search_dirs:
        if not base.exists():
            continue
        # 尝试 base/subdir/name
        candidate = base / subdir / name
        if candidate.exists():
            return True
        # 也尝试递归查找 name 并匹配父目录名
        for found in base.rglob(name):
            if subdir in str(found):
                return True
    return False


# ---------- 获取 CPU 核心数 ----------
def cpu_count() -> int:
    try:
        return os.cpu_count() or 4
    except Exception:
        return 4


# ---------- 运行命令 ----------
def run(cmd: list, *, cwd=None) -> int:
    """运行命令，失败时返回非零值，成功返回 0"""
    try:
        subprocess.run(cmd, check=True, cwd=cwd)
        return 0
    except subprocess.CalledProcessError as e:
        return e.returncode
    except FileNotFoundError:
        err(f"命令未找到: {cmd[0]}")
        return 127


# ==============================
#  主流程
# ==============================
def main():
    Color.enable()

    # 解析参数
    clean_mode = "--clean" in sys.argv

    title("ChatServer 项目编译脚本")

    # ---------- 1. 依赖检查 ----------
    info("检查编译工具链...")
    missing_tools = []
    for tool in ("cmake", "make", "g++"):
        if not which(tool):
            err(f"未找到命令: {tool}，请先安装。")
            missing_tools.append(tool)
    if missing_tools:
        sys.exit(1)
    ok("cmake / make / g++ 均已就绪")

    info("检查第三方库头文件...")
    lib_headers = [
        "muduo/net/TcpServer.h",
        "hiredis/hiredis.h",
        "glog/logging.h",
        "mysql/mysql.h",
    ]
    missing_headers = [h for h in lib_headers if not has_header(h)]
    if missing_headers:
        warn("以下库头文件未找到 (编译可能失败):")
        for h in missing_headers:
            print(f"        {h}")
    else:
        ok("muduo / hiredis / glog / mysqlclient 头文件均已找到")

    # ---------- 2. 清理 ----------
    if clean_mode:
        info("清理构建缓存...")
        if BUILD_DIR.exists():
            shutil.rmtree(BUILD_DIR)
        ok(f"已删除 {BUILD_DIR}")

    # ---------- 3. CMake 配置 ----------
    title("CMake 配置")
    BUILD_DIR.mkdir(parents=True, exist_ok=True)

    cmake_args = [
        "cmake",
        str(PROJECT_DIR),
        "-DCMAKE_BUILD_TYPE=Release",
    ]
    ret = run(cmake_args, cwd=BUILD_DIR)
    if ret != 0:
        err("CMake 配置失败")
        sys.exit(ret)
    ok("CMake 配置完成")

    # ---------- 4. 编译 ----------
    title("开始编译")
    ret = run(["cmake", "--build", ".", "--parallel", str(cpu_count())], cwd=BUILD_DIR)
    if ret != 0:
        err("编译失败")
        sys.exit(ret)
    ok("编译完成")

    # ---------- 5. 输出结果 ----------
    title("编译产物")
    chat_server = BIN_DIR / "ChatServer"
    chat_client = BIN_DIR / "ChatClient"

    if chat_server.exists():
        ok(f"ChatServer  →  {Color.GREEN}{chat_server}{Color.NC}")
    if chat_client.exists():
        ok(f"ChatClient  →  {Color.GREEN}{chat_client}{Color.NC}")

    print(f"\n{Color.GREEN}========================================{Color.NC}")
    print(f"{Color.GREEN}  编译成功!{Color.NC}")
    print(f"{Color.GREEN}========================================{Color.NC}")


if __name__ == "__main__":
    main()
