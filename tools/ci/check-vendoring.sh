#!/usr/bin/env bash
# vendored 第三方库漂移校验：目录内容必须等于基线，差异必须登记在该库的 VENDOR.md。
#
# 用法：
#   tools/ci/check-vendoring.sh                    # --all --check（默认）：离线，只算本地哈希
#   tools/ci/check-vendoring.sh --lib lua          # 只校验一个库
#   tools/ci/check-vendoring.sh --all --gen        # 联网取基线 tarball，重算全部清单
#
# 覆盖三个库：ads / lua / saribbon。mavlink 不在门禁内（generated/ 是代码生成产物，
# 见 src/3rdparty/mavlink/VENDOR.md）。
#
# 每库清单 src/3rdparty/<lib>/vendor.sha256 由 --gen 生成，勿手改。三类行（路径相对库目录）：
#   upstream <sha256> <path>   必须与基线逐字节一致
#   patch    <基线sha256> <本仓sha256> <path>  本地改写或补丁：既不能等于基线的，
#                                也不能偏离已登记的本地内容（改了要跑 --gen 重新登记）
#   local   <path>             上游没有的文件
#
# 判定口径：
#   - 未登记差异 / 未登记新增 / 补丁丢失 / 清单声明了不存在的文件 / 清单与 VENDOR.md 基线不一致 → 失败；
#   - 哈希取「入库字节」（git cat-file blob），与检出时的换行转换无关，
#     Windows（core.autocrlf）与 Linux 结果一致；基线一侧取解包出的原始文件；
#   - 文件集合取 git ls-files，不用 find：被 .gitignore 吃掉的文件在 CI 新检出里
#     不存在，按 find 收录会造成本地绿、CI 红；
#   - patch 与 local 的路径必须在 VENDOR.md 出现，避免清单与台账各说一套；
#   - 只比对本仓实际 vendored 的文件，不要求包含上游已裁剪的 demo/ doc/ 等。
#
# 基线写法两种都认（清单首行 `# baseline <值>` 必须与 VENDOR.md 一致）：
#   GitHub 提交：基线提交：`edba03d`
#   发行包版本：基线版本：`5.5.1`

set -uo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT" || exit 1

LIBS_ALL=(ads lua saribbon)
MANIFEST_NAME="vendor.sha256"
DOC_NAME="VENDOR.md"
# 本仓自维护、不要求被 VENDOR.md 提及的条目。
META="$DOC_NAME $MANIFEST_NAME"

MODE=check
TARGETS=()

while [ $# -gt 0 ]; do
    case "$1" in
        ""|--check) MODE=check ;;
        --gen) MODE=gen ;;
        --all) TARGETS+=("${LIBS_ALL[@]}") ;;
        --lib)
            shift
            [ $# -gt 0 ] || { echo "--lib 需要库名（ads|lua|saribbon）"; exit 2; }
            TARGETS+=("$1")
            ;;
        -h|--help) sed -n '2,25p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "未知参数：$1（见 --help）"; exit 2 ;;
    esac
    shift
done
[ ${#TARGETS[@]} -gt 0 ] || TARGETS=("${LIBS_ALL[@]}")

have() { command -v "$1" >/dev/null 2>&1; }
PY=""
if have python3; then PY=python3; elif have python; then PY=python; elif have py; then PY=py; fi

# 哈希分成两个来源，避免「本地通过、CI 红」以及 Windows 换行转换的干扰：
#   - 本仓一侧取暂存区内容（git cat-file blob），比的是入库字节，与检出时的
#     core.autocrlf 无关，Windows / Linux 结果一致；
#   - 基线一侧取解包出来的原始文件。
hash_stream() {
    if have sha256sum; then
        sha256sum | awk '{print $1}'
    elif have shasum; then
        shasum -a 256 | awk '{print $1}'
    elif [ -n "$PY" ]; then
        "$PY" -c 'import hashlib,sys;print(hashlib.sha256(sys.stdin.buffer.read()).hexdigest())'
    else
        echo "缺少 sha256sum / shasum / python，无法校验哈希" >&2
        return 1
    fi
}

sha_file() { hash_stream <"$1"; }
sha_git() { git cat-file blob ":$1" 2>/dev/null | hash_stream; }

# 本仓里属于该库的文件（按入库状态列，忽略 .gitignore 掉的东西）。
lib_files() { git ls-files -- "$VENDOR" | sed "s|^$VENDOR/||"; }

# 每库配置：目录、上游 tarball 模板（%s 为基线值）、缓存子目录。
lib_setup() {
    LIB="$1"
    case "$LIB" in
        ads)
            VENDOR="src/3rdparty/ads"
            URL_TMPL="https://codeload.github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/tar.gz/%s"
            ;;
        lua)
            VENDOR="src/3rdparty/lua"
            URL_TMPL="https://www.lua.org/ftp/lua-%s.tar.gz"
            ;;
        saribbon)
            VENDOR="src/3rdparty/saribbon"
            URL_TMPL="https://codeload.github.com/czyt1988/SARibbon/tar.gz/%s"
            ;;
        *)
            echo "未知库：$LIB（支持：${LIBS_ALL[*]}）" >&2
            return 1
            ;;
    esac
    MANIFEST="$VENDOR/$MANIFEST_NAME"
    DOC="$VENDOR/$DOC_NAME"
    CACHE="build/vendor-cache/$LIB"
    return 0
}

doc_baseline() {
    grep -oE '基线(提交|版本)：`[^`]+`' "$DOC" 2>/dev/null | head -1 | sed 's/.*：//' | tr -d '`'
}

is_meta() {
    for m in $META; do [ "$1" = "$m" ] && return 0; done
    return 1
}

FAIL=0
bad() { printf '[FAIL] %s\n' "$1"; FAIL=$((FAIL + 1)); }
ok() { printf '[ok] %s\n' "$1"; }

# ---------------------------------------------------------------- --check
run_check() {
    [ -f "$DOC" ] || { bad "缺少 $DOC"; return 1; }
    [ -f "$MANIFEST" ] || { bad "缺少 $MANIFEST（跑 --gen 生成）"; return 1; }

    local baseline mbaseline
    baseline="$(doc_baseline)"
    [ -n "$baseline" ] || bad "$DOC 里找不到「基线提交：\`<sha>\`」或「基线版本：\`<ver>\`」"
    mbaseline="$(awk '/^# baseline /{print $3; exit}' "$MANIFEST")"
    [ "$mbaseline" = "$baseline" ] ||
        bad "清单基线 $mbaseline 与 $DOC 基线 $baseline 不一致（跑 --gen 重算）"

    mkdir -p "$CACHE"
    local declared="$CACHE/declared.txt" files="$CACHE/files.txt"
    : >"$declared"
    lib_files | sort >"$files"

    local n_up=0 n_patch=0 n_local=0 line kind h ho p actual
    while IFS= read -r line; do
        line="${line%$'\r'}"
        case "$line" in ''|'#'*) continue ;; esac
        # shellcheck disable=SC2086
        set -- $line
        case "$1" in
            upstream) kind=upstream; h="$2"; p="$3"; n_up=$((n_up + 1)) ;;
            patch) kind=patch; h="$2"; ho="$3"; p="$4"; n_patch=$((n_patch + 1)) ;;
            local) kind=local; p="$2"; n_local=$((n_local + 1)) ;;
            *) bad "清单行无法识别：$line"; continue ;;
        esac

        printf '%s\n' "$p" >>"$declared"
        if ! grep -qxF -- "$p" "$files"; then
            bad "清单声明但仓库里没有：$VENDOR/$p（被 .gitignore 忽略或已删？）"
            continue
        fi
        actual="$(sha_git "$VENDOR/$p")" || { bad "读不了入库内容：$VENDOR/$p"; continue; }

        case "$kind" in
            upstream) [ "$actual" = "$h" ] || bad "与基线不同且未登记：$VENDOR/$p" ;;
            # 反向校验：补丁必须还在；被上游内容覆盖（哈希相等）说明补丁丢了。
            # 正反两条都要：偏离已登记的本地内容，说明改了补丁却没重跑 --gen 登记。
            patch)
                if [ "$actual" = "$h" ]; then
                    bad "补丁丢失（内容等于上游）：$VENDOR/$p"
                elif [ "$actual" != "$ho" ]; then
                    bad "补丁内容变了且未重新登记（跑 --gen）：$VENDOR/$p"
                fi
                ;;
        esac

        # 只有本地改写/补丁与上游没有的文件需要在台账里说明来历。
        if [ "$kind" != "upstream" ] && ! is_meta "$p" && ! grep -qF -- "$p" "$DOC"; then
            bad "$DOC_NAME 未记载该条目：$p"
        fi
    done <"$MANIFEST"

    # 覆盖性：入库文件都必须出现在清单，清单也不能凭空多出文件。
    local tree="$CACHE/tree.txt"
    grep -vxF "$MANIFEST_NAME" "$files" | sort >"$tree"
    sort -u "$declared" >"$declared.sorted"
    while IFS= read -r p; do
        [ -n "$p" ] && bad "未登记新增文件：$VENDOR/$p"
    done < <(comm -13 "$declared.sorted" "$tree")
    while IFS= read -r p; do
        [ -n "$p" ] && bad "清单多出文件（源码已删？）：$VENDOR/$p"
    done < <(comm -23 "$declared.sorted" "$tree")
    rm -f "$declared.sorted"

    # 工作区里有、仓库里没有的文件（典型是被 .gitignore 吃掉的上游文件）只提示不拦：
    # 它们在 CI 的新检出里不存在，拦了会让本地永远红。
    local ignored="$CACHE/untracked.txt"
    git ls-files --others -- "$VENDOR" | sed "s|^$VENDOR/||" | sort >"$ignored"
    if [ -s "$ignored" ]; then
        printf '   [note] %s 未入库（不在清单内，可能是 .gitignore 命中）：' "$LIB"
        tr '\n' ' ' <"$ignored"
        printf '\n'
    fi

    [ "$n_up" -gt 0 ] || bad "清单没有任何 upstream 行"
    [ "$FAIL" -eq 0 ] || return 1

    ok "$LIB 基线 $baseline：$n_up 个文件与入库内容逐字节一致"
    ok "$LIB 本地改写/补丁 $n_patch 项、local $n_local 项，均已在 $DOC_NAME 登记"
    printf '   %s patch/local：' "$LIB"
    awk '/^(patch|local) /{printf "%s ", $NF}' "$MANIFEST"
    printf '\n'
    return 0
}

# ------------------------------------------------------------------ --gen
run_gen() {
    [ -f "$DOC" ] || { bad "缺少 $DOC"; return 1; }
    local baseline url tgz updir top
    baseline="$(doc_baseline)"
    [ -n "$baseline" ] || { bad "$DOC 里找不到基线"; return 1; }

    mkdir -p "$CACHE"
    # shellcheck disable=SC2059
    url="$(printf "$URL_TMPL" "$baseline")"
    tgz="$CACHE/$baseline.tgz"
    if [ ! -f "$tgz" ]; then
        echo "下载基线 tarball：$LIB @ $baseline"
        if ! curl -fsSL "$url" -o "$tgz.part"; then
            bad "下载失败（--gen 需要网络）：$url"
            rm -f "$tgz.part"
            return 1
        fi
        mv "$tgz.part" "$tgz"
    fi
    updir="$CACHE/extract-$baseline"
    if [ ! -d "$updir" ]; then
        mkdir -p "$updir"
        tar -xzf "$tgz" -C "$updir" || { bad "解包失败：$tgz"; return 1; }
    fi
    top="$(find "$updir" -mindepth 1 -maxdepth 1 -type d | head -1)"
    [ -n "$top" ] || { bad "tarball 解包后找不到顶层目录"; return 1; }

    local up="$CACHE/up.txt" pa="$CACHE/patch.txt" lo="$CACHE/local.txt"
    : >"$up"; : >"$pa"; : >"$lo"

    local rel ours theirs n_dirty=0
    while IFS= read -r rel; do
        [ "$rel" = "$MANIFEST_NAME" ] && continue
        if [ -f "$top/$rel" ]; then
            ours="$(sha_git "$VENDOR/$rel")" || return 1
            theirs="$(sha_file "$top/$rel")" || return 1
            git diff --quiet -- "$VENDOR/$rel" || n_dirty=$((n_dirty + 1))
            if [ "$ours" = "$theirs" ]; then
                printf 'upstream %s %s\n' "$ours" "$rel" >>"$up"
            elif is_meta "$rel" || grep -qF -- "$rel" "$DOC"; then
                printf 'patch %s %s %s\n' "$theirs" "$ours" "$rel" >>"$pa"
            else
                bad "$LIB：与基线不同且 $DOC_NAME 未登记：$rel（先补台账再 --gen）"
            fi
        elif is_meta "$rel" || grep -qF -- "$rel" "$DOC"; then
            printf 'local %s\n' "$rel" >>"$lo"
        else
            bad "$LIB：上游没有且 $DOC_NAME 未登记：$rel"
        fi
    done < <(lib_files | sort)

    [ "$FAIL" -eq 0 ] || { echo "未写入清单：先修上面的登记问题"; return 1; }
    if [ "$n_dirty" -gt 0 ]; then
        bad "$LIB 有 $n_dirty 个文件工作区与入库不一致：清单按入库内容生成，先 git add 再 --gen"
        return 1
    fi

    {
        echo "# 由 tools/ci/check-vendoring.sh --gen 生成，勿手改。"
        echo "# baseline $baseline"
        echo "# upstream <sha256> <path>  与基线逐字节一致"
        echo "# patch    <基线sha256> <本仓sha256> <path>  本地改写/补丁"
        echo "# local   <path>            上游没有的文件"
        sort "$pa"
        sort "$lo"
        sort "$up"
    } >"$MANIFEST.new"
    mv "$MANIFEST.new" "$MANIFEST"
    ok "$LIB 已写入 $MANIFEST（$(wc -l <"$MANIFEST" | tr -d ' ') 行）"
    return 0
}

for lib in "${TARGETS[@]}"; do
    lib_setup "$lib" || { FAIL=$((FAIL + 1)); continue; }
    printf '\n== %s（%s）==\n' "$lib" "$VENDOR"
    if [ "$MODE" = "gen" ]; then run_gen || true; else run_check || true; fi
done

printf '\n'
if [ "$FAIL" -eq 0 ]; then
    printf '通过：%d 个库%s\n' "${#TARGETS[@]}" "$([ "$MODE" = gen ] && echo ' 清单已重算')"
    exit 0
fi
printf '失败：%d 项\n' "$FAIL"
exit 1
