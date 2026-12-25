#!/bin/bash

export DEBIAN_FRONTEND=noninteractive
export LANGUAGE=en_US

UPDATE_LOG=/tmp/gxde-control-center-update-log.txt
UPDATE_STATUS=/tmp/gxde-control-center-update-status.txt
UPGRADE_LOG=/tmp/gxde-control-center-upgrade-log.txt
UPGRADE_STATUS=/tmp/gxde-control-center-upgrade-status.txt

# 只用于 apt + dpkg 的系统。其他系统（如 Arch）由控制中心走 PackageKit。
# Only for systems with apt and dpkg. On others (like Arch) the control
# center uses PackageKit.
if ! command -v apt-get >/dev/null 2>&1 || ! command -v dpkg >/dev/null 2>&1; then
    echo "gxde-update-worker: apt-get and dpkg are needed" >&2
    exit 2
fi

# spark-store 自带的 aptss 位于固定目录，部分系统（只装了 spark-store、没装
# 独立的 aptss 包）不会在 PATH 中提供 aptss。只检查 PATH 会悄悄退回普通 apt，
# 从而丢掉 aptss 的下载进度和整体进度信息。
if command -v aptss >/dev/null 2>&1; then
    APT_CMD="$(command -v aptss)"
elif [ -x /opt/durapps/spark-store/bin/aptss ]; then
    APT_CMD=/opt/durapps/spark-store/bin/aptss
elif command -v apt >/dev/null 2>&1; then
    APT_CMD="$(command -v apt)"
elif command -v apt-get >/dev/null 2>&1; then
    APT_CMD="$(command -v apt-get)"
else
    APT_CMD=/usr/bin/apt-get
fi

APTSS_APT_CONF=/opt/durapps/spark-store/bin/apt-fast-conf/aptss-apt.conf
APT_ENV=(
    LANGUAGE=en_US
    DEBIAN_FRONTEND=noninteractive
    DEBCONF_NONINTERACTIVE_SEEN=true
    APT_LISTCHANGES_FRONTEND=none
    NEEDRESTART_MODE=a
    UCF_FORCE_CONFFOLD=1
)
APT_OPTIONS=(
    -o Dpkg::Use-Pty=0
    -o Dpkg::Options::=--force-confdef
    -o Dpkg::Options::=--force-confold
)

apt_get_full_upgrade_from_cache() {
    if [ -f "$APTSS_APT_CONF" ]; then
        env "${APT_ENV[@]}" /usr/bin/apt-get -c "$APTSS_APT_CONF" "${APT_OPTIONS[@]}" full-upgrade -y --no-download
    else
        env "${APT_ENV[@]}" /usr/bin/apt-get "${APT_OPTIONS[@]}" full-upgrade -y --no-download
    fi
}

apt_get_simulate_download_size() {
    if [ -f "$APTSS_APT_CONF" ]; then
        env "${APT_ENV[@]}" /usr/bin/apt-get -c "$APTSS_APT_CONF" "${APT_OPTIONS[@]}" install --simulate --only-upgrade "$@"
    else
        env "${APT_ENV[@]}" /usr/bin/apt-get "${APT_OPTIONS[@]}" install --simulate --only-upgrade "$@"
    fi
}

run_as_root() {
    if [ "$(id -u)" != "0" ]; then
        exec pkexec "$0" "$@"
    fi
}

write_error_status() {
    local log_file="$1"
    local status_file="$2"

    if [ -f "$log_file" ]; then
        awk '/^E:|Package manager quit with exit code\./ { print }' "$log_file" > "$status_file"
    else
        : > "$status_file"
    fi

    chmod 666 "$status_file" 2>/dev/null || true
}

fail_with_log() {
    local stage="$1"
    local ret="$2"

    echo "gxde-update-worker: ${stage} failed with exit code ${ret}" >&2
    exit "$ret"
}

size_to_bytes() {
    local value="$1"
    local unit="$2"

    awk -v value="$value" -v unit="$unit" '
        BEGIN {
            factor = 1
            if (unit ~ /^kB$/) factor = 1000
            else if (unit ~ /^MB$/) factor = 1000 * 1000
            else if (unit ~ /^GB$/) factor = 1000 * 1000 * 1000
            else if (unit ~ /^KiB$/) factor = 1024
            else if (unit ~ /^MiB$/) factor = 1024 * 1024
            else if (unit ~ /^GiB$/) factor = 1024 * 1024 * 1024
            printf "%.0f\n", value * factor
        }'
}

validate_packages() {
    local package

    for package in "$@"; do
        if ! printf '%s\n' "$package" | grep -Eq '^[a-z0-9][a-z0-9+.-]+(:[a-z0-9]+)?$'; then
            echo "Invalid package name: $package" >&2
            exit 2
        fi
    done
}

download_to_cache() {
    local -a env_args=("${APT_ENV[@]}")
    local -a cmd
    local quoted

    # 新版 aptss 会在非 TTY 下输出 #APM_PROGRESS JSON；旧版 aptss 忽略这个
    # 变量，只有在 TTY 下才会输出 aria2 进度。普通 apt/apt-get 也只有连接到
    # 终端时才会输出百分比进度。因此统一通过 PTY 运行，worker 再兼容解析：
    #   - 新版 aptss：JSON 模式优先，输出机器可读数据
    #   - 旧版 aptss / RPC 不可用：PTY 让 aria2/旧进度脚本继续输出
    #   - 普通 apt：PTY 让 apt 输出 “35% [...]” 终端进度
    if [ "${APT_CMD##*/}" = "aptss" ]; then
        env_args+=(APTSS_PROGRESS_FORMAT=json)
    fi
    if command -v script >/dev/null 2>&1; then
        quoted="$(printf '%q ' env "${env_args[@]}" "$APT_CMD" install -d -y --only-upgrade "$@")"
        cmd=(script -e -q -c "$quoted" /dev/null)
    else
        cmd=(env "${env_args[@]}" "$APT_CMD" install -d -y --only-upgrade "$@")
    fi

    "${cmd[@]}" 2>&1 | tr '\r' '\n' | while IFS= read -r line; do
        line="$(printf '%s\n' "$line" | sed 's/\x1b\[[0-9;?]*[A-Za-z]//g')"

        # aptss 的诊断提示（源连不上 / 下载失败）作为消息展示出来，方便定位源的问题
        if [[ "$line" == "[aptss] "* ]]; then
            echo "# ${line#\[aptss\] }"
            continue
        fi

        # aptss 的机器可读进度（数据来自 aria2 RPC）
        # percent 是整批任务的整体百分比，直接作为升级进度条的百分比。
        case "$line" in
            '#APM_PROGRESS '*)
                json="${line#\#APM_PROGRESS }"
                percent=$(printf '%s\n' "$json" | sed -n 's/.*"percent":\([0-9][0-9]*\).*/\1/p')
                speed=$(printf '%s\n' "$json" | sed -n 's/.*"speed_human":"\([^"]*\)".*/\1/p')
                case "$speed" in
                    "0 B/s" | "0B/s") speed="" ;;
                esac
                if [ -n "$percent" ]; then
                    [ "$percent" -gt 100 ] && percent=100
                    if [ -n "$speed" ]; then
                        echo "# Downloading updates... ${percent}% ${speed}"
                    else
                        echo "# Downloading updates... ${percent}%"
                    fi
                    echo "$percent"
                elif [ -n "$speed" ]; then
                    echo "# Downloading updates... ${speed}"
                fi
                continue
                ;;
        esac

        # 旧版 aptss / RPC 不可用时的 aria2 进度、旧版 aptss 的单行进度、
        # 普通 apt 的 “35% [...]” 终端进度都带 "%"。必须先从这些行里取出
        # 进度和速度，再把原始行过滤掉，否则控制中心永远收不到回退进度。
        # APM 风格: "... 3.1 MiB/s  源2 连8"
        speed=$(printf '%s\n' "$line" | sed -n 's/.* \([0-9][0-9.]* [A-Za-z][A-Za-z]*\/s\).*/\1/p')
        # 原有 aria2 风格: "DL:3.1MiB"
        if [ -z "$speed" ]; then
            speed=$(printf '%s\n' "$line" | sed -n 's/.*DL:\([^] ]*\).*/\1/p')
        fi
        if [ -n "$speed" ]; then
            case "$speed" in
                */s) ;;
                *) speed="${speed}/s" ;;
            esac
        fi

        # APM 风格 "45%"、aria2 风格 "(45%)"、apt 风格 "45% [Working]"
        # apt 的终端进度行可能同时带整体百分比和当前文件百分比，第一个是整体进度。
        progress=$(printf '%s\n' "$line" | grep -oE '[0-9]{1,3}%' | head -n 1 | tr -d '%')
        [ -n "$progress" ] && [ "$progress" -gt 100 ] && progress=100

        if [ -n "$progress" ]; then
            if [ -n "$speed" ]; then
                echo "# Downloading updates... ${progress}% ${speed}"
            else
                echo "# Downloading updates... ${progress}%"
            fi
            echo "$progress"
        elif [ -n "$speed" ]; then
            echo "# Downloading updates... ${speed}"
        fi

        # 不把原始进度行再输出给控制中心，避免它按其中的 "%" 二次覆盖进度，
        # 也避免进度条刷满日志；其它诊断信息照常透传。
        case "$line" in
            *█* | *░*) continue ;;
            \[[0-9]*/[0-9]*\]*) continue ;;
            \[#*) continue ;;
        esac
        if printf '%s\n' "$line" | grep -qE '[0-9]{1,3}%'; then
            continue
        fi
        printf '%s\n' "$line"
    done
    return "${PIPESTATUS[0]}"
}

install_from_cache() {
    echo "# Installing updates from cache..."
    echo 90
    apt_get_full_upgrade_from_cache
}

case "$1" in
    update)
        run_as_root "$@"
        env LANGUAGE=en_US ${APT_CMD} update 2>&1 | tee "$UPDATE_LOG"
        write_error_status "$UPDATE_LOG" "$UPDATE_STATUS"

        if [ -s "$UPDATE_STATUS" ]; then
            exit 1
        fi
        ;;
    upgradable-list)
        run_as_root "$@"
        output=$(env LANGUAGE=en_US ${APT_CMD} list --upgradable 2>/dev/null | awk 'NR>1')

        IFS_OLD="$IFS"
        IFS=$'\n'
        for line in $output; do
            PKG_NAME=$(printf '%s\n' "$line" | awk -F '/' '{print $1}')
            PKG_NEW_VER=$(printf '%s\n' "$line" | awk -F ' ' '{print $2}')
            PKG_CUR_VER=$(printf '%s\n' "$line" | awk -F ' ' '{print $6}' | awk -F ']' '{print $1}')
            PKG_STA=$(dpkg-query -W -f='${db:Status-Want}' "$PKG_NAME" 2>/dev/null || true)

            if [ -n "$PKG_NAME" ] && [ "$PKG_STA" != "hold" ]; then
                printf '%s\t%s\t%s\n' "$PKG_NAME" "$PKG_NEW_VER" "$PKG_CUR_VER"
            fi
        done
        IFS="$IFS_OLD"
        ;;
    download-size)
        run_as_root "$@"
        shift
        validate_packages "$@"

        if [ "$#" -eq 0 ]; then
            echo 0
            exit 0
        fi

        output=$(apt_get_simulate_download_size "$@" 2>/dev/null || true)
        need_line=$(printf '%s\n' "$output" | awk '/^Need to get / { line = $0 } END { print line }')

        if [ -z "$need_line" ]; then
            echo 0
            exit 0
        fi

        amount=$(printf '%s\n' "$need_line" | awk '{ print $4 }')
        unit=$(printf '%s\n' "$need_line" | awk '{ print $5 }')
        size_to_bytes "$amount" "$unit"
        ;;
    upgrade)
        run_as_root "$@"
        shift
        validate_packages "$@"

        if [ "$#" -gt 0 ]; then
            {
                download_to_cache "$@"
                download_ret="$?"
                if [ "$download_ret" -ne 0 ]; then
                    fail_with_log "download" "$download_ret"
                fi

                install_from_cache
                install_ret="$?"
                echo 100
                if [ "$install_ret" -ne 0 ]; then
                    fail_with_log "install" "$install_ret"
                fi

                exit 0
            } 2>&1 | tee "$UPGRADE_LOG"
        else
            env LANGUAGE=en_US DEBIAN_FRONTEND=noninteractive ${APT_CMD} full-upgrade -y 2>&1 | tee "$UPGRADE_LOG"
        fi

        ret=${PIPESTATUS[0]}
        write_error_status "$UPGRADE_LOG" "$UPGRADE_STATUS"

        if [ "$ret" -ne 0 ] || [ -s "$UPGRADE_STATUS" ]; then
            echo "gxde-update-worker: upgrade failed, ret=${ret}, status=$(cat "$UPGRADE_STATUS" 2>/dev/null)" >&2
            if [ -f "$UPGRADE_LOG" ]; then
                echo "gxde-update-worker: full log from ${UPGRADE_LOG}:" >&2
                sed 's/^/  /' "$UPGRADE_LOG" >&2
            fi
            exit 1
        fi

        echo "# Updates installed successfully"
        echo 100
        ;;
    clean-log)
        rm -f "$UPDATE_LOG" "$UPDATE_STATUS" "$UPGRADE_LOG" "$UPGRADE_STATUS"
        ;;
    *)
        echo "Usage: $0 {update|upgradable-list|download-size [package ...]|upgrade [package ...]|clean-log}" >&2
        exit 2
        ;;
esac
