#!/bin/sh
set -eu

usage() {
    cat <<'__USAGE_EOF__'
usage: sh build.sh [--help] [--build-dir DIR] [--only COMPONENT] [--jobs N]

Environment variables:
  EE_CC            C compiler driver (or EE_<SLOT>_CC for named slots)
  EE_CXX           C++ compiler driver (or EE_<SLOT>_CXX)
  EE_CPP           Optional standalone C preprocessor (or EE_<SLOT>_CPP)
  EE_CC1           Optional standalone C compiler front end (or EE_<SLOT>_CC1)
  EE_CC1PLUS       Optional standalone C++ compiler front end (or EE_<SLOT>_CC1PLUS)
  EE_AS            Assembler (or EE_<SLOT>_AS)
  EE_LD            Linker (or EE_<SLOT>_LD)
  EE_OBJCOPY       Objcopy utility for flat/raw outputs
  EE_OBJDUMP       Optional objdump utility for common-symbol layout
  EE_STRIP         Strip utility for stripped ELF outputs
  EE_JOBS          Optional parallel unit compilation worker count
  EE_RUNNER        Optional command prefix for running 32-bit x86 Linux tools
  EE_RUNNER_BIN    Optional quoted runner executable (with optional EE_RUNNER_ARGS)
  EE_VU_AS         VU0/VU1 microcode assembler command (or EE_VU_AS_BIN + EE_VU_AS_ARGS)
  EE_KIT_HEADERS   Space-separated SDK/kit header directories
  EE_KIT_LIBS      Space-separated SDK/kit static archive directories
  <COMPONENT>_EXE  Retail executable path(s) when extracting declared assets
__USAGE_EOF__
}
export MSYS_NO_PATHCONV=1
export MSYS2_ARG_CONV_EXCL='*'
_TOOL_RUN_CACHE='|'
is_linux_i386_tool() {
    [ -r "$1" ] || return 1
    _hdr=$(LC_ALL=C od -An -v -tu1 -N 20 "$1" | awk '{ for (i=1;i<=NF;i++) b[++n]=$i } END { printf "%d,%d,%d,%d,%d,%d,%d,%d", b[1],b[2],b[3],b[4],b[5],b[6],b[19],b[20] }')
    case "$_hdr" in
        127,69,76,70,1,1,3,0) return 0 ;;
        35,33,*) [ -r "$1.bin" ] && is_linux_i386_tool "$1.bin" && return 0 ;;
    esac
    return 1
}
run_tool() {
    _tool=$1; shift
    if [ -n "${EE_RUNNER_BIN:-}" ] || [ -n "${EE_RUNNER:-}" ]; then
        case "$_TOOL_RUN_CACHE" in
            *"|$_tool=R|"*) _use_runner=1 ;;
            *"|$_tool=N|"*) _use_runner=0 ;;
            *)
                if is_linux_i386_tool "$_tool"; then
                    _use_runner=1
                    _TOOL_RUN_CACHE="${_TOOL_RUN_CACHE}${_tool}=R|"
                else
                    _use_runner=0
                    _TOOL_RUN_CACHE="${_TOOL_RUN_CACHE}${_tool}=N|"
                fi
                ;;
        esac
        if [ "$_use_runner" = 1 ]; then
            if [ -n "${EE_RUNNER_BIN:-}" ]; then
                "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} "$_tool" "$@"
            else
                $EE_RUNNER "$_tool" "$@"
            fi
            return $?
        fi
    fi
    "$_tool" "$@"
}
prep_cxx_ii() {
    awk '
      NR==1 && /^# 1 "/ { hdr=$0; wait=1; next }
      wait && /^[ \t]*$/ { blanks = blanks $0 "\n"; next }
      wait && /^[ \t]*#[ \t]*pragma[ \t]+implementation[ \t]+"/ {
          print $0
          sub(/^# 1 /, "# 2 ", hdr)
          print hdr
          printf "%s", blanks
          wait=0; next
      }
      wait { print hdr; printf "%s", blanks; wait=0 }
      { print }
      END { if (wait) { print hdr; printf "%s", blanks } }
    ' "$1" > "$1.tmp" && mv "$1.tmp" "$1"
}
prep_ee_asm() {
    awk -v n32="$1" -v nr_fix="$2" '
      BEGIN {
        m["zero"]="0"; m["at"]="1"; m["v0"]="2"; m["v1"]="3"
        m["a0"]="4"; m["a1"]="5"; m["a2"]="6"; m["a3"]="7"
        if (n32 == 1) {
          m["a4"]="8"; m["a5"]="9"; m["a6"]="10"; m["a7"]="11"
          m["t0"]="12"; m["t1"]="13"; m["t2"]="14"; m["t3"]="15"
        } else {
          m["t0"]="8"; m["t1"]="9"; m["t2"]="10"; m["t3"]="11"
          m["t4"]="12"; m["t5"]="13"; m["t6"]="14"; m["t7"]="15"
        }
        m["s0"]="16"; m["s1"]="17"; m["s2"]="18"; m["s3"]="19"
        m["s4"]="20"; m["s5"]="21"; m["s6"]="22"; m["s7"]="23"
        m["t8"]="24"; m["t9"]="25"; m["k0"]="26"; m["k1"]="27"
        m["gp"]="28"; m["sp"]="29"; m["fp"]="30"; m["s8"]="30"; m["ra"]="31"
        n_br = split("b bal beq beql bne bnel beqz beqzl bnez bnezl blez blezl bgtz bgtzl bltz bltzl bgez bgezl bltzal bltzall bgezal bgezall bc0f bc0fl bc0t bc0tl bc1f bc1fl bc1t bc1tl bc2f bc2fl bc2t bc2tl", _ba, " ")
        for (k = 1; k <= n_br; k++) br[_ba[k]] = 1
      }
      {
        line = $0; code = ""; cmt = ""; inq = 0; i = 1; len = length(line)
        while (i <= len) {
          c = substr(line, i, 1)
          if (inq) {
            code = code c
            if (c == "\\" && i < len) { i++; code = code substr(line, i, 1) }
            else if (c == "\"") inq = 0
            i++; continue
          }
          if (c == "\"") { inq = 1; code = code c; i++; continue }
          if (c == "#") { cmt = substr(line, i); break }
          if (c == "$" && (i == 1 || substr(line, i - 1, 1) !~ /[A-Za-z0-9_.$]/)) {
            j = i + 1
            while (j <= len && substr(line, j, 1) ~ /[A-Za-z0-9_$]/) j++
            tok = substr(line, i + 1, j - i - 1)
            if (tok in m) { code = code "$" m[tok]; i = j; continue }
          }
          code = code c; i++
        }
        if (nr_fix == 1) {
          if (code ~ /^[ \t]*\.set[ \t]+noreorder([ \t]|$)/) nr = 1
          else if (code ~ /^[ \t]*\.set[ \t]+reorder([ \t]|$)/) {
            nr = 0
            for (_k in seen_lbl) delete seen_lbl[_k]
          }
          lead = ""; rest = code
          while (match(rest, /^[ \t]*[A-Za-z_.$][A-Za-z0-9_.$]*:/)) {
            seg = substr(rest, 1, RLENGTH)
            lbl = seg; sub(/^[ \t]+/, "", lbl); sub(/:$/, "", lbl)
            if (nr) seen_lbl[lbl] = 1
            lead = lead seg
            rest = substr(rest, RLENGTH + 1)
          }
          if (nr && match(rest, /^[ \t]*[A-Za-z0-9_.]+[ \t]+/)) {
            mseg = substr(rest, 1, RLENGTH)
            mnem = mseg; sub(/^[ \t]+/, "", mnem); sub(/[ \t]+$/, "", mnem)
            if (tolower(mnem) in br) {
              ops = substr(rest, RLENGTH + 1)
              trail = ""
              if (match(ops, /[ \t]+$/)) {
                trail = substr(ops, RSTART, RLENGTH)
                ops = substr(ops, 1, RSTART - 1)
              }
              comma = 0
              for (k = length(ops); k >= 1; k--) {
                if (substr(ops, k, 1) == ",") { comma = k; break }
              }
              if (comma > 0) {
                bef = substr(ops, 1, comma)
                tgt = substr(ops, comma + 1)
                if (match(tgt, /^[ \t]+/)) {
                  bef = bef substr(tgt, 1, RLENGTH)
                  tgt = substr(tgt, RLENGTH + 1)
                }
              } else {
                bef = ""; tgt = ops
              }
              if (tgt in seen_lbl) {
                if (!(tgt in alias_of)) {
                  alias_n++
                  alias_of[tgt] = "$L__nr_" alias_n
                  alias_list[alias_n] = tgt
                }
                code = lead mseg bef alias_of[tgt] trail
              }
            }
          }
        }
        print code cmt
      }
      END {
        for (k = 1; k <= alias_n; k++) {
          t = alias_list[k]
          printf "%s = %s\n", alias_of[t], t
        }
      }' "$3" > "$4"
}
resolve_tool() {
    case "$1" in
        /*|[A-Za-z]:/*) printf '%s' "$1" ;;
        */*)
            _d=$(CDPATH= cd -- "$(dirname -- "$1")" && (cygpath -m "$(pwd)" 2>/dev/null || pwd -W 2>/dev/null || pwd))
            printf '%s/%s' "$_d" "$(basename -- "$1")"
            ;;
        *) printf '%s' "$1" ;;
    esac
}
[ -n "${EE_RUNNER_BIN:-}" ] && EE_RUNNER_BIN=$(resolve_tool "$EE_RUNNER_BIN")
[ -n "${EE_VU_AS_BIN:-}" ] && EE_VU_AS_BIN=$(resolve_tool "$EE_VU_AS_BIN")
run_vu_as() {
    if [ -n "${EE_VU_AS_BIN:-}" ]; then
        "$EE_VU_AS_BIN" ${EE_VU_AS_ARGS:-} "$@"
    elif [ -n "${EE_VU_AS:-}" ]; then
        $EE_VU_AS "$@"
    else
        echo "error: .vsm microcode sources require EE_VU_AS or EE_VU_AS_BIN" >&2
        return 1
    fi
}
emit_vu_include() {
    _in=$1 _out=$2 _fmt=$3 _cols=$4 _src=$5 _lcg=$6 _seed=$7 _mul=$8 _add=$9
    mkdir -p "$(dirname "$_out")"
    LC_ALL=C od -An -v -tu1 "$_in" | awk -v fmt="$_fmt" -v cols="$_cols" -v src="$_src" -v lcg="$_lcg" -v s="$_seed" -v m="$_mul" -v a="$_add" '
      function xor8(x, y, bit, r) {
        bit = 1; r = 0
        while (x > 0 || y > 0) {
          if ((x % 2) != (y % 2)) r += bit
          x = int(x / 2); y = int(y / 2); bit *= 2
        }
        return r
      }
      { for (i = 1; i <= NF; i++) b[n++] = $i + 0 }
      END {
        if (lcg == 1) {
          ml = m % 65536; mh = int(m / 65536)
          for (i = 0; i < n; i++) {
            sl = s % 65536; sh = int(s / 65536)
            s = (sl * ml + ((sl * mh + sh * ml) % 65536) * 65536 + a) % 4294967296
            b[i] = xor8(b[i], s % 256)
          }
        }
        printf "/* Generated from %s -- edit the .vsm source, not this file. */\n", src
        if (fmt == "c_u64") {
          cnt = int(n / 8)
          for (i = 0; i < cnt; i++) {
            p = i * 8
            l0 = b[p] + 256 * b[p+1]; l1 = b[p+2] + 256 * b[p+3]
            h0 = b[p+4] + 256 * b[p+5]; h1 = b[p+6] + 256 * b[p+7]
            printf "%s0x%04x%04x%04x%04xUL,", (i % cols == 0) ? "    " : " ", h1, h0, l1, l0
            if ((i + 1) % cols == 0 || i + 1 == cnt) printf "\n"
          }
        } else if (fmt == "c_u32") {
          cnt = int(n / 4)
          for (i = 0; i < cnt; i++) {
            p = i * 4
            l0 = b[p] + 256 * b[p+1]; l1 = b[p+2] + 256 * b[p+3]
            printf "%s0x%04x%04xU,", (i % cols == 0) ? "    " : " ", l1, l0
            if ((i + 1) % cols == 0 || i + 1 == cnt) printf "\n"
          }
        } else if (fmt == "c_u8") {
          for (i = 0; i < n; i++) {
            printf "%s0x%02x,", (i % cols == 0) ? "    " : " ", b[i]
            if ((i + 1) % cols == 0 || i + 1 == n) printf "\n"
          }
        } else if (fmt == "asm_u32") {
          cnt = int(n / 4)
          for (i = 0; i < cnt; i++) {
            p = i * 4
            l0 = b[p] + 256 * b[p+1]; l1 = b[p+2] + 256 * b[p+3]
            printf "%s0x%04x%04x", (i % cols == 0) ? "\t.word\t" : ", ", l1, l0
            if ((i + 1) % cols == 0 || i + 1 == cnt) printf "\n"
          }
        } else {
          for (i = 0; i < n; i++) {
            printf "%s0x%02x", (i % cols == 0) ? "\t.byte\t" : ", ", b[i]
            if ((i + 1) % cols == 0 || i + 1 == n) printf "\n"
          }
        }
      }' > "$_out"
}
emit_vu_obj_s() {
    _in=$1 _out=$2 _sec=$3 _flags=$4 _align=$5 _sym=$6 _endsym=$7 _lcg=$8 _seed=$9
    shift 9
    _mul=$1 _add=$2
    mkdir -p "$(dirname "$_out")"
    LC_ALL=C od -An -v -tu1 "$_in" | awk -v sec="$_sec" -v flags="$_flags" -v al="$_align" -v sym="$_sym" -v endsym="$_endsym" -v lcg="$_lcg" -v s="$_seed" -v m="$_mul" -v a="$_add" '
      function xor8(x, y, bit, r) {
        bit = 1; r = 0
        while (x > 0 || y > 0) {
          if ((x % 2) != (y % 2)) r += bit
          x = int(x / 2); y = int(y / 2); bit *= 2
        }
        return r
      }
      { for (i = 1; i <= NF; i++) b[n++] = $i + 0 }
      END {
        if (lcg == 1) {
          ml = m % 65536; mh = int(m / 65536)
          for (i = 0; i < n; i++) {
            sl = s % 65536; sh = int(s / 65536)
            s = (sl * ml + ((sl * mh + sh * ml) % 65536) * 65536 + a) % 4294967296
            b[i] = xor8(b[i], s % 256)
          }
        }
        printf "\t.section %s,\"%s\",@progbits\n\t.balign %d\n\t.globl\t%s\n\t.type\t%s,@object\n\t.size\t%s,%d\n%s:\n", sec, flags, al, sym, sym, sym, n, sym
        wcnt = int(n / 4)
        for (i = 0; i < wcnt; i++) {
          p = i * 4
          l0 = b[p] + 256 * b[p+1]; l1 = b[p+2] + 256 * b[p+3]
          printf "%s0x%04x%04x", (i % 8 == 0) ? "\t.word\t" : ", ", l1, l0
          if ((i + 1) % 8 == 0 || i + 1 == wcnt) printf "\n"
        }
        if (wcnt * 4 < n) {
          printf "\t.byte\t"
          for (i = wcnt * 4; i < n; i++) printf "%s0x%02x", (i == wcnt * 4) ? "" : ", ", b[i]
          printf "\n"
        }
        if (endsym != "") printf "\t.globl\t%s\n%s:\n", endsym, endsym
      }' > "$_out"
}
run_tool_seeded() {
    _seed=$1 _vpath=$2 _tool=$3; shift 3
    if ! is_linux_i386_tool "$_tool"; then
        echo "error: anon_seed/anon_source_path requires a 32-bit Linux i386 compiler" >&2
        return 1
    fi
    if [ -n "${EE_RUNNER_BIN:-}" ]; then
        if [ -n "$_seed" ] && [ -n "$_vpath" ]; then
            "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} --gcc2-anon-seed "$_seed" --gcc2-source-path "$_vpath" "$_tool" "$@"
        elif [ -n "$_seed" ]; then
            "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} --gcc2-anon-seed "$_seed" "$_tool" "$@"
        else
            "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} --gcc2-source-path "$_vpath" "$_tool" "$@"
        fi
    elif [ -n "${EE_RUNNER:-}" ]; then
        if [ -n "$_seed" ] && [ -n "$_vpath" ]; then
            $EE_RUNNER --gcc2-anon-seed "$_seed" --gcc2-source-path "$_vpath" "$_tool" "$@"
        elif [ -n "$_seed" ]; then
            $EE_RUNNER --gcc2-anon-seed "$_seed" "$_tool" "$@"
        else
            $EE_RUNNER --gcc2-source-path "$_vpath" "$_tool" "$@"
        fi
    else
        echo "error: anon_seed/anon_source_path requires EE_RUNNER_BIN or EE_RUNNER" >&2
        return 1
    fi
}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && (cygpath -m "$(pwd)" 2>/dev/null || pwd -W 2>/dev/null || pwd))
TARGET=gt2000
CONFIG_DIR="$ROOT/config/$TARGET"
BUILD_DIR="$ROOT/build/$TARGET"
ONLY=
JOBS=${EE_JOBS:-}
while [ $# -gt 0 ]; do case $1 in --help) usage; exit 0;; --build-dir) [ $# -ge 2 ] || { usage >&2; exit 2; }; BUILD_DIR=$2; shift;; --only) [ $# -ge 2 ] || exit 2; ONLY=$2; shift;; --jobs) [ $# -ge 2 ] || { usage >&2; exit 2; }; JOBS=$2; shift;; *) echo "error: unknown option $1" >&2; usage >&2; exit 2;; esac; shift; done
if [ -z "$JOBS" ]; then
    JOBS=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || printf '%s' "${NUMBER_OF_PROCESSORS:-1}")
fi
case "$JOBS" in ''|*[!0-9]*|0) JOBS=1 ;; esac
run_units() {
    _total=$1
    if [ "$JOBS" -le 1 ] || [ "$_total" -le 1 ]; then
        _i=0
        while [ "$_i" -lt "$_total" ]; do
            "build_unit_$_i"
            _i=$((_i + 1))
        done
        return 0
    fi
    _workers=$JOBS
    [ "$_workers" -gt "$_total" ] && _workers=$_total
    _pids=
    _w=0
    while [ "$_w" -lt "$_workers" ]; do
        (
            _i=$_w
            while [ "$_i" -lt "$_total" ]; do
                "build_unit_$_i"
                _i=$((_i + _workers))
            done
        ) &
        _pids="$_pids $!"
        _w=$((_w + 1))
    done
    _fail=0
    for _pid in $_pids; do
        wait "$_pid" || _fail=1
    done
    return "$_fail"
}
mkdir -p "$BUILD_DIR"
BUILD_DIR=$(CDPATH= cd -- "$BUILD_DIR" && (cygpath -m "$(pwd)" 2>/dev/null || pwd -W 2>/dev/null || pwd))
mkdir -p "$BUILD_DIR/obj" "$BUILD_DIR/out" "$BUILD_DIR/generated" "$BUILD_DIR/tmp"
: "${EE_KIT_HEADERS:=}"
: "${EE_KIT_LIBS:=}"
_kit_inc=
for _d in $EE_KIT_HEADERS; do _kit_inc="$_kit_inc -I$_d"; done
kit_lib() {
    _name=$1 _want=${2:-}
    for _d in $EE_KIT_LIBS; do
        for _cand in "$_d/$_name" "$_d/$(printf '%s' "$_name" | tr '[:upper:]' '[:lower:]')" "$_d/$(printf '%s' "$_name" | tr '[:lower:]' '[:upper:]')"; do
            if [ -f "$_cand" ]; then
                if [ -z "$_want" ]; then
                    resolve_tool "$_cand"; return 0
                fi
                _got=$(sha256sum "$_cand" | awk '{print $1}')
                if [ "$_got" = "$_want" ]; then
                    resolve_tool "$_cand"; return 0
                fi
            fi
        done
    done
    return 1
}
scan_elf_commons_od() {
    for _f in "$@"; do
        case "$_f" in *.a) continue ;; esac
        _m=$(od -An -v -tu1 -N 4 "$_f" | awk '{print $1 "," $2 "," $3 "," $4}')
        [ "$_m" = "127,69,76,70" ] || continue
        _shoff=$(u32le "$_f" 32); _shent=$(u16le "$_f" 46); _shnum=$(u16le "$_f" 48)
        _si=0
        while [ "$_si" -lt "$_shnum" ]; do
            _p=$((_shoff + _si * _shent))
            _st=$(u32le "$_f" $((_p + 4)))
            if [ "$_st" -eq 2 ]; then
                _sym_off=$(u32le "$_f" $((_p + 16))); _sym_sz=$(u32le "$_f" $((_p + 20)))
                _str_idx=$(u32le "$_f" $((_p + 24)))
                _sp=$((_shoff + _str_idx * _shent))
                _str_off=$(u32le "$_f" $((_sp + 16))); _str_sz=$(u32le "$_f" $((_sp + 20)))
                {
                    LC_ALL=C od -An -v -tu1 -j "$_str_off" -N "$_str_sz" "$_f"
                    echo "---SYMS---"
                    LC_ALL=C od -An -v -tu1 -j "$_sym_off" -N "$_sym_sz" "$_f"
                } | awk '
                  /^---SYMS---$/ { mode=1; next }
                  !mode { for (i=1;i<=NF;i++) st[sn++]=$i+0; next }
                  { for (i=1;i<=NF;i++) sy[yn++]=$i+0 }
                  function u16(o) { return sy[o] + 256*sy[o+1] }
                  function u32(o) { return sy[o] + 256*sy[o+1] + 65536*sy[o+2] + 16777216*sy[o+3] }
                  function sname(o, s) { s=""; while (o < sn && st[o] != 0) { s = s sprintf("%c", st[o]); o++ } return s }
                  END {
                    for (o=0; o+16<=yn; o+=16) {
                      shndx = u16(o+14); bind = int(sy[o+12]/16); nm = sname(u32(o))
                      if (nm == "") continue
                      if (shndx == 65522) printf "C\t%s\t%u\t%u\t0\n", nm, u32(o+8), u32(o+4)
                      else if (shndx == 65283) printf "C\t%s\t%u\t%u\t1\n", nm, u32(o+8), u32(o+4)
                      else if (bind == 1 && shndx != 0) printf "D\t%s\n", nm
                    }
                  }'
            fi
            _si=$((_si + 1))
        done
    done
}
emit_commons_asm() {
    _mode=$1 _order=$2 _clamp=$3 _small=$4 _out_s=$5 _ld_bin=$6
    shift 6
    _od="${EE_OBJDUMP:-}"
    if [ -z "$_od" ]; then
        _ld_dir=$(dirname -- "$_ld_bin")
        for _c in "$_ld_dir/ee-objdump" "$_ld_dir/ee-objdump.exe"; do
            if [ -f "$_c" ]; then _od="$_c"; break; fi
        done
    fi
    _raw="$BUILD_DIR/tmp/_commons_raw.tsv"
    : > "$_raw"
    if [ -n "$_od" ]; then
        _od=$(resolve_tool "$_od")
        _n=0
        set -- "$@" "__END_OBJS__"
        while [ "$1" != "__END_OBJS__" ]; do
            _chunk="$1"; shift; _n=1
            while [ "$1" != "__END_OBJS__" ] && [ "$_n" -lt 150 ]; do
                _chunk="$_chunk $1"; shift; _n=$((_n + 1))
            done
            (cd "$BUILD_DIR" && run_tool "$_od" -t $_chunk) | awk '
              function h2d(s, i, c, v, k) {
                v=0
                for (i=1; i<=length(s); i++) {
                  c = substr(s, i, 1)
                  k = index("0123456789abcdef", tolower(c)) - 1
                  if (k >= 0) v = v * 16 + k
                }
                return v
              }
              NF >= 4 {
                sec = $(NF-2); al = $(NF-1); nm = $NF
                if (sec == "*COM*") {
                  printf "C\t%s\t%.0f\t%.0f\t0\n", nm, h2d($1), h2d(al)
                } else if (sec == ".scommon") {
                  printf "C\t%s\t%.0f\t%.0f\t1\n", nm, h2d($1), h2d(al)
                } else if ($2 == "g" && sec != "*UND*") {
                  printf "D\t%s\n", nm
                }
              }' >> "$_raw"
        done
    else
        (cd "$BUILD_DIR" && scan_elf_commons_od "$@") >> "$_raw"
    fi
    awk -F '\t' -v mode="$_mode" -v clamp="$_clamp" -v small="$_small" '
      function p2le(x, p) { p=1; if (x < 1) x = 1; while (p * 2 <= x) p *= 2; return p }
      NR == FNR {
        if ($1 != "") order[++on] = $1
        next
      }
      $1 == "D" { def[$2] = 1; next }
      $1 == "C" {
        nm=$2; sz=$3+0; al=$4+0; sc=$5+0
        if (clamp == 1 && !sc) { p = p2le(sz); if (al > p) al = p }
        is_sbss = (sc || (small > 0 && sz <= small)) ? 1 : 0
        if (!(nm in seen)) { seen[nm]=1; disc[++dn]=nm; csz[nm]=sz; cal[nm]=al; csc[nm]=is_sbss }
        else {
          if (sz > csz[nm]) csz[nm] = sz
          if (al > cal[nm]) cal[nm] = al
          if (!is_sbss) csc[nm] = 0
        }
      }
      END {
        if (mode == "explicit") {
          for (i=1; i<=on; i++) out[++k] = order[i]
        } else {
          for (i=1; i<=dn; i++) out[++k] = disc[i]
          if (mode == "sorted") {
            for (i=1; i<=k; i++) for (j=i+1; j<=k; j++) if (out[i] > out[j]) { t=out[i]; out[i]=out[j]; out[j]=t }
          }
        }
        idx = 0
        for (i=1; i<=k; i++) {
          nm = out[i]
          if (!(nm in seen) || (nm in def)) continue
          sz = csz[nm]; al = cal[nm]; sc = csc[nm]
          if (al < 1) al = 1
          sec = sc ? ".sbss.commons" : ".bss.commons"
          idx++
          printf ".section %s.%04d,\"aw\",@nobits\n.balign %.0f\n.globl %s\n.type %s,@object\n%s:\n .space %.0f\n.size %s,%.0f\n", sec, idx, al, nm, nm, nm, sz, nm, sz
        }
      }' "$_order" "$_raw" > "$_out_s"
    rm -f "$_raw"
}
u16le() { LC_ALL=C od -An -v -tu1 -j "$2" -N 2 "$1" | awk '{ for(i=1;i<=NF;i++) b[++n]=$i } END { printf "%.0f\n", b[1] + 256*b[2] }'; }
u32le() { LC_ALL=C od -An -v -tu1 -j "$2" -N 4 "$1" | awk '{ for(i=1;i<=NF;i++) b[++n]=$i } END { printf "%.0f\n", b[1] + 256*b[2] + 65536*b[3] + 16777216*b[4] }'; }
slice_bytes() {
    _src=$1 _dst=$2 _off=$3 _len=$4
    if dd if="$_src" of="$_dst" bs=65536 skip="$_off" count="$_len" iflag=skip_bytes,count_bytes 2>/dev/null; then
        return 0
    fi
    tail -c +$((_off + 1)) "$_src" 2>/dev/null | head -c "$_len" > "$_dst"
}
asset_offset() {
    _f=$1 _component=$2 _a=$3 _sz=${4:-1} _base=0 _hdr=0
    case "$_component" in
    esac
    _m=$(LC_ALL=C od -An -v -tu1 -N 4 "$_f" | awk '{ for(i=1;i<=NF;i++) b[++n]=$i } END { printf "%d,%d,%d,%d", b[1],b[2],b[3],b[4] }')
    if [ "$_m" = "127,69,76,70" ]; then
        _ph=$(u32le "$_f" 28); _n=$(u16le "$_f" 44); _s=$(u16le "$_f" 42); _i=0
        while [ "$_i" -lt "$_n" ]; do
            _p=$((_ph + _i * _s)); _t=$(u32le "$_f" "$_p")
            if [ "$_t" -eq 1 ]; then
                _o=$(u32le "$_f" $((_p + 4))); _v=$(u32le "$_f" $((_p + 8))); _filesz=$(u32le "$_f" $((_p + 16)))
                _end=$((_v + _filesz))
                if [ "$_a" -ge "$_v" ] && [ "$_a" -lt "$_end" ] && [ "$((_a + _sz))" -le "$_end" ]; then
                    echo $((_o + _a - _v)); return 0
                fi
            fi
            _i=$((_i + 1))
        done
        return 1
    fi
    echo $((_a - _base + _hdr))
}
emit_asset() {
    _in=$1 _out=$2 _layout=$3
    _base=${_layout%%, rows of *}
    _rows=0
    case "$_layout" in
        *", rows of "*) _rows=${_layout##*, rows of } ;;
    esac
    _first=${_base%% *}
    case "$_first" in
        u8|i8|u16|i16|u32|i32|c) _lang=c ;;
        *) _lang=asm ;;
    esac
    _w=1; _signed=0; _end=le
    case " $_base " in *" u16 "*|*" i16 "*) _w=2;; *" u32 "*|*" i32 "*) _w=4;; esac
    case " $_base " in *" i8 "*|*" i16 "*|*" i32 "*) _signed=1;; esac
    case "$_base" in *big-endian*) _end=be;; esac
    mkdir -p "$(dirname "$_out")"
    LC_ALL=C od -An -v -tu1 "$_in" | awk -v w="$_w" -v end="$_end" -v lang="$_lang" -v signed="$_signed" -v rows="$_rows" '
      { for (i=1;i<=NF;i++) b[n++]=$i+0 }
      function val(p) {
        if (w==1) return b[p]
        if (w==2) return end=="be" ? b[p]*256+b[p+1] : b[p]+b[p+1]*256
        return end=="be" ? b[p]*16777216+b[p+1]*65536+b[p+2]*256+b[p+3] : b[p]+b[p+1]*256+b[p+2]*65536+b[p+3]*16777216
      }
      function fmt(v) {
        if (signed) {
          if (w==1) return sprintf("%.0f", v >= 128 ? v - 256 : v)
          if (w==2) return sprintf("%.0f", v >= 32768 ? v - 65536 : v)
          if (v == 2147483648) return lang=="c" ? "(-2147483647 - 1)" : "-2147483648"
          return sprintf("%.0f", v > 2147483648 ? v - 4294967296 : v)
        }
        if (w==1) return sprintf("0x%02x", v)
        if (w==2) return sprintf("0x%04x", v)
        return sprintf("0x%08x", v)
      }
      END {
        cnt = int(n / w)
        if (lang == "c" && rows > 0) {
          for (i = 0; i < cnt; i += rows) {
            printf "    { "
            for (j = 0; j < rows && i + j < cnt; j++) printf "%s%s", j ? ", " : "", fmt(val((i + j) * w))
            printf " },\n"
          }
        } else if (lang == "c") {
          cols = 16
          for (i = 0; i < cnt; i += cols) {
            printf "    "
            for (j = 0; j < cols && i + j < cnt; j++) printf "%s%s,", j ? " " : "", fmt(val((i + j) * w))
            printf "\n"
          }
        } else {
          cols = 16
          dir = w==1 ? ".byte" : (w==2 ? ".half" : ".word")
          for (i = 0; i < cnt; i += cols) {
            printf "\t%s\t", dir
            for (j = 0; j < cols && i + j < cnt; j++) printf "%s%s", j ? ", " : "", fmt(val((i + j) * w))
            printf "\n"
          }
        }
      }' > "$_out.tmp" && mv "$_out.tmp" "$_out"
}
extract_assets() {
    [ -r "$CONFIG_DIR/assets.tsv" ] || return 0
    _list="$BUILD_DIR/tmp/assets.tsv"
    awk -F '\t' '!/^#/ && $1!="include" {print}' "$CONFIG_DIR/assets.tsv" > "$_list"
    while IFS="$(printf '\t')" read -r _inc _sym _unit _prog _addr _size _section _sha _fmt _layout; do
        [ -n "$_inc" ] || continue
        [ -n "$ONLY" ] && [ "$ONLY" != "$_prog" ] && continue
        _raw="$BUILD_DIR/assets/$_inc.bin"
        _gen="$BUILD_DIR/generated/$_inc"
        if [ -f "$_raw" ] && [ -s "$_gen" ]; then
            _got=$(sha256sum "$_raw" | awk '{print $1}')
            if [ "$_got" = "$_sha" ]; then continue; fi
        fi
        eval "_exe=\${${_prog}_EXE-}"
        [ -r "$_exe" ] || { echo "error: missing ${_prog}_EXE for $_inc" >&2; return 1; }
        _dec=$(printf '%d' "$_addr") || return 1
        _off=$(asset_offset "$_exe" "$_prog" "$_dec" "$_size") || { echo "error: cannot locate $_inc" >&2; return 1; }
        mkdir -p "$(dirname "$_raw")"
        slice_bytes "$_exe" "$_raw" "$_off" "$_size" || return 1
        _got=$(sha256sum "$_raw" | awk '{print $1}')
        [ "$_got" = "$_sha" ] || { echo "error: asset $_inc SHA-256 $_got != $_sha" >&2; return 1; }
        emit_asset "$_raw" "$_gen" "$_layout"
    done < "$_list"
    rm -f "$_list"
}

build_vu_includes() {
    if [ -z "$ONLY" ] || [ "$ONLY" = PAPX ]; then
    run_vu_as --unit vu1 -o "$BUILD_DIR/generated/_vu_inc_0.bin" "$ROOT/src/graphics/pgl/vu1_microcode.vsm"
    emit_vu_include "$BUILD_DIR/generated/_vu_inc_0.bin" "$BUILD_DIR/generated/vu1_microcode_data.inc" c_u64 4 src/graphics/pgl/vu1_microcode.vsm 1 841445488 1566083941 1
    fi
}
build_unit_0() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    cat > "$BUILD_DIR/tmp/collect2_PAPX.s" <<'__COLLECT2_EOF__'
.section .data.collect2,"aw",@progbits
.align 6
.align 3
.globl frame_table
.type frame_table,@object
frame_table:
 .word _GLOBAL_$F$initializeCarData
 .word _GLOBAL_$F$update__12OpeningImage
 .word _GLOBAL_$F$__16DmaPacketBuffers
 .word _GLOBAL_$F$runFrameThread
 .word _GLOBAL_$F$getMenuSequenceBank
 .word _GLOBAL_$F$update__Q29gt2k_menu7TopMenu
 .word _GLOBAL_$F$clearMenuTransitionSignal
 .word _GLOBAL_$F$draw__Q29gt2k_menu9RulerMpeg
 .word _GLOBAL_$F$draw__Q29gt2k_menu9RulerUnit
 .word _GLOBAL_$F$update__Q29gt2k_menu15SelectColorUnit
 .word _GLOBAL_$F$update__Q29gt2k_menu5Model
 .word _GLOBAL_$F$buildTexCoords__Q29gt2k_menu9MpegImagePA1_f
 .word _GLOBAL_$F$buildVertices__Q29gt2k_menu9SideRulerPA2_ff
 .word _GLOBAL_$F$draw__Q29gt2k_menu9PeakLight
 .word _GLOBAL_$F$setCameraAngles__Q29gt2k_menu9CameraMan
 .word _GLOBAL_$F$step__Q29gt2k_menu9MenuRangei
 .word _GLOBAL_$F$update__Q29gt2k_menu5Timer
 .word _GLOBAL_$F$initialize__12MenuShowroom
 .word _GLOBAL_$F$open__9MenuMoviePCciiii
 .word _GLOBAL_$F$draw__Q29gt2k_menu6Blur2D
 .word _GLOBAL_$F$downsampleMenuTextureInStages
 .word _GLOBAL_$F$insertAfter__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object
 .word _GLOBAL_$F$next__Q29gt2k_menu11ScriptTrackPC17MenuScriptCommandPQ29gt2k_menu8Drawable
 .word _GLOBAL_$F$constructMenuNothing__Fv
 .word _GLOBAL_$F$playAttractMovie
 .word _GLOBAL_$F$initializeCourseArena
 .word _GLOBAL_$F$getCameraPathEnd
 .word _GLOBAL_$F$addRaceHeapMemory__FPvUi
 .word _GLOBAL_$F$__11RaceContext
 .word _GLOBAL_$F$__20RacePS2FestivalEntry
 .word _GLOBAL_$F$__8UTexPool
 .word _GLOBAL_$F$drawEnvironmentScene
 .word _GLOBAL_$F$__8RaceBase
 .word _GLOBAL_$F$_$_11RaceDisplay
 .word _GLOBAL_$F$__12RaceEntryCar
 .word _GLOBAL_$F$rewindRaceInputRecording__Fv
 .word _GLOBAL_$F$__10EntrySound
 .word _GLOBAL_$F$__9RacePause
 .word _GLOBAL_$F$beginEnvironmentMapDraw__Fv
 .word _GLOBAL_$F$drawTachometerFace__Fv
 .word _GLOBAL_$F$buildCarPhysicsForModel
 .word _GLOBAL_$F$fixedMulQ12__Fii
 .word _GLOBAL_$F$computeTurboStageBoost
 .word _GLOBAL_$F$decodeDifferentialTypeCodes__FP7CarSpec
 .word _GLOBAL_$F$calculateTireDimensions__FPC7CarSpeciPsT2T2
 .word _GLOBAL_$F$calculateGearRatios
 .word _GLOBAL_$F$g_defaultRaceSettings
 .word _GLOBAL_$F$computeSpeedDifferenceGain__Fi
 .word _GLOBAL_$F$clearRaceVehicle__FP11RaceVehicle
 .word _GLOBAL_$F$getCourseLengthFixed
 .word _GLOBAL_$F$buildOrientationAxesQ12
 .word _GLOBAL_$F$interpolateIntCurve
 .word _GLOBAL_$F$interpolateCurve
 .word _GLOBAL_$F$interpolateCurvePair
 .word _GLOBAL_$F$loadEnvironmentSettings__Fv
 .word _GLOBAL_$F$computeDynamicPressure
 .word _GLOBAL_$F$setCarWrongWayWarning
 .word _GLOBAL_$F$resolveCourseLinePointSection__FP10RaceCourseiii
 .word _GLOBAL_$F$updateVehicleFeedback
 .word _GLOBAL_$F$updateSmoothedYawAndPitch
 .word _GLOBAL_$F$computeThrottleOutput
 .word _GLOBAL_$F$loadAiDriverSettings__FP16AiDriverSettingsi
 .word _GLOBAL_$F$updateClutchEngagement__FP8CarStateP11DriverInputP11GearRequesti
 .word _GLOBAL_$F$hasCarFinished__FP14RaceSimulationi
 .word _GLOBAL_$F$setCarGear
 .word _GLOBAL_$F$computeVariableRatioEngineOutput__FP11RaceVehicleP8CarState
 .word _GLOBAL_$F$updateWheelSteerDirections
 .word _GLOBAL_$F$sampleSurfaceWave__Fiis
 .word _GLOBAL_$F$computeCarWorldCorners
 .word _GLOBAL_$F$computeWheelVerticalOffsets
 .word _GLOBAL_$F$updateWheelGroundSpeeds
 .word _GLOBAL_$F$updateTireGrip__FP8CarState
 .word _GLOBAL_$F$updateGroundPoseFromWheels
 .word _GLOBAL_$F$invalidateCornerPair
 .word _GLOBAL_$F$updateWallSlideSpeed__FP8CarState
 .word _GLOBAL_$F$configureGapTimeScaling
 .word _GLOBAL_$F$getAdjustedLap
 .word _GLOBAL_$F$resetRaceTiming
 .word _GLOBAL_$F$approximateDistance2D
 .word _GLOBAL_$F$getRaceModeRuleClass__Fv
 .word _GLOBAL_$F$g_courseLineNames
 .word _GLOBAL_$F$updateYawDeficitAndLateralSlip
 .word _GLOBAL_$F$resetCarProximityState
 .word _GLOBAL_$F$probeCornerWallHits
 .word _GLOBAL_$F$formatLapTime
 .word _GLOBAL_$F$applyBrakeControl
 .word _GLOBAL_$F$applyTractionControl
 .word _GLOBAL_$F$__16AutomobileCamera
 .word _GLOBAL_$F$_$_10CameraBase
 .word _GLOBAL_$F$__12CourseCamera
 .word _GLOBAL_$F$__14RaceCameraBase
 .word _GLOBAL_$F$__14CameraSwitcher
 .word _GLOBAL_$F$update__13MenuCarCameraP7Control
 .word _GLOBAL_$F$setFrustum__16SimpleCameraBasefffffff
 .word _GLOBAL_$F$playSoundSample__FP11SoundSampleiii
 .word _GLOBAL_$F$initialize__19ControlManagerClass
 .word _GLOBAL_$F$_$_7Control
 .word _GLOBAL_$F$open__Q219ControlManagerClass6PSPort
 .word _GLOBAL_$F$g_stickResponse
 .word _GLOBAL_$F$rebaseFontFile
 .word _GLOBAL_$F$_$_14_UnitArenaBase
 .word _GLOBAL_$F$loadVolumeFile
 .word _GLOBAL_$F$readDiscSectors
 .word _GLOBAL_$F$openVolume
 .word _GLOBAL_$F$g_appDisplay
 .word _GLOBAL_$F$__17BackgroundSurface
 .word _GLOBAL_$F$allocate__23TransientTextureBuffers
 .word _GLOBAL_$F$relocateCarModelFile
 .word _GLOBAL_$F$drawCourseScene
 .word _GLOBAL_$F$enableMeshReflection
 .word _GLOBAL_$F$uploadReflectionImage__16MaterialCallback
 .word _GLOBAL_$F$__7tmpMpeg
 .word _GLOBAL_$F$handleMovieVblank
 .word _GLOBAL_$F$init__16displayMpegPath2iiiiiiii
 .word _GLOBAL_$F$__10CdvdStream
 .word _GLOBAL_$F$__Q26pdistd9AllocatorUi
 .word _GLOBAL_$F$sprintf
 .word _GLOBAL_$F$put__Q235_GLOBAL_$N$.._.._vsprintf.cxxaUbw4111PrintTargeti
 .word _GLOBAL_$F$__Q26pdistd21PrintFormatTargetBase
 .word _GLOBAL_$F$__Q26pdistd9AllocatorUi+0x1dc
 .word _GLOBAL_$F$__default_terminate
 .word _GLOBAL_$F$terminate__Fv
 .word _GLOBAL_$F$set_new_handler__FPFv_v+0xa0
 .word _GLOBAL_$F$set_new_handler__FPFv_v+0xe8
 .word _GLOBAL_$F$_$_9type_info
 .word _GLOBAL_$F$before__C9type_infoRC9type_info
 .word _GLOBAL_$F$set_new_handler__FPFv_v
 .word 0
.size frame_table,.-frame_table
.align 3
.globl __CTOR_LIST__
.type __CTOR_LIST__,@object
__CTOR_LIST__:
 .word 12
 .word _GLOBAL_$I$__16DmaPacketBuffers
 .word _GLOBAL_$I$update__Q29gt2k_menu7TopMenu
 .word _GLOBAL_$I$initialize__12MenuShowroom
 .word _GLOBAL_$I$open__9MenuMoviePCciiii
 .word _GLOBAL_$I$insertAfter__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object
 .word constructMenuNothing__Fv
 .word _GLOBAL_$I$initializeCourseArena
 .word _GLOBAL_$I$addRaceHeapMemory__FPvUi
 .word _GLOBAL_$I$initialize__19ControlManagerClass
 .word _GLOBAL_$I$rebaseFontFile
 .word _GLOBAL_$I$g_appDisplay
 .word reg_frame
 .word 0
.size __CTOR_LIST__,.-__CTOR_LIST__
.align 3
.globl __DTOR_LIST__
.type __DTOR_LIST__,@object
__DTOR_LIST__:
 .word 9
 .word _GLOBAL_$D$update__Q29gt2k_menu7TopMenu
 .word _GLOBAL_$D$initialize__12MenuShowroom
 .word _GLOBAL_$D$open__9MenuMoviePCciiii
 .word _GLOBAL_$D$insertAfter__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object
 .word _GLOBAL_$D$initializeCourseArena
 .word _GLOBAL_$D$addRaceHeapMemory__FPvUi
 .word _GLOBAL_$D$initialize__19ControlManagerClass
 .word _GLOBAL_$D$g_appDisplay
 .word dereg_frame
 .word 0
.size __DTOR_LIST__,.-__DTOR_LIST__
__COLLECT2_EOF__
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/0.o" "$BUILD_DIR/tmp/collect2_PAPX.s"
}

build_unit_1() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CPP:-}" ]; then
        run_tool "${EE_CPP}" -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc -E "$ROOT/src/app/crt0.S" -o "$BUILD_DIR/tmp/1.s"
    else
        run_tool "${EE_CC}" -x assembler-with-cpp -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc -E "$ROOT/src/app/crt0.S" -o "$BUILD_DIR/tmp/1.s"
    fi
    prep_ee_asm 0 1 "$BUILD_DIR/tmp/1.s" "$BUILD_DIR/tmp/1.s.tmp" && mv "$BUILD_DIR/tmp/1.s.tmp" "$BUILD_DIR/tmp/1.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/1.o" "$BUILD_DIR/tmp/1.s"
}

build_unit_2() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    run_vu_as --unit vu0 -o "$BUILD_DIR/tmp/2.vu.bin" "$ROOT/src/graphics/pgl/vu0_microcode.vsm"
    emit_vu_obj_s "$BUILD_DIR/tmp/2.vu.bin" "$BUILD_DIR/tmp/2.vu.s" .rdata aw 16 gVu0Microcode '' 0 0 0 0
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/2.o" "$BUILD_DIR/tmp/2.vu.s"
}

build_unit_3() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O1 -G8 -fno-omit-frame-pointer -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/crtbegin.c" -o "$BUILD_DIR/tmp/3.i"
        run_tool "${EE_CC1}" -quiet -fno-omit-frame-pointer -O1 -G8 "$BUILD_DIR/tmp/3.i" -o "$BUILD_DIR/tmp/3.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/3.o" "$BUILD_DIR/tmp/3.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O1 -G8 -fno-omit-frame-pointer -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/crtbegin.c" -o "$BUILD_DIR/tmp/3.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/3.o" "$BUILD_DIR/tmp/3.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O1 -G8 -fno-omit-frame-pointer -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/crtbegin.c" -o "$BUILD_DIR/obj/3.o"
    fi
}

build_unit_4() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/main.cpp" -o "$BUILD_DIR/tmp/4.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/4.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/4.ii" -o "$BUILD_DIR/tmp/4.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/4.o" "$BUILD_DIR/tmp/4.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/main.cpp" -o "$BUILD_DIR/tmp/4.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/4.o" "$BUILD_DIR/tmp/4.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/main.cpp" -o "$BUILD_DIR/obj/4.o"
    fi
}

build_unit_5() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/opening_image.cpp" -o "$BUILD_DIR/tmp/5.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/5.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/5.ii" -o "$BUILD_DIR/tmp/5.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/5.o" "$BUILD_DIR/tmp/5.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/opening_image.cpp" -o "$BUILD_DIR/tmp/5.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/5.o" "$BUILD_DIR/tmp/5.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/opening_image.cpp" -o "$BUILD_DIR/obj/5.o"
    fi
}

build_unit_6() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/dma_buffers.cpp" -o "$BUILD_DIR/tmp/6.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/6.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/6.ii" -o "$BUILD_DIR/tmp/6.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/6.o" "$BUILD_DIR/tmp/6.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/dma_buffers.cpp" -o "$BUILD_DIR/tmp/6.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/6.o" "$BUILD_DIR/tmp/6.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/dma_buffers.cpp" -o "$BUILD_DIR/obj/6.o"
    fi
}

build_unit_7() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/game_object.cpp" -o "$BUILD_DIR/tmp/7.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/7.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/7.ii" -o "$BUILD_DIR/tmp/7.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/7.o" "$BUILD_DIR/tmp/7.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/game_object.cpp" -o "$BUILD_DIR/tmp/7.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/7.o" "$BUILD_DIR/tmp/7.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/game_object.cpp" -o "$BUILD_DIR/obj/7.o"
    fi
}

build_unit_8() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/sound_banks.cpp" -o "$BUILD_DIR/tmp/8.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/8.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/8.ii" -o "$BUILD_DIR/tmp/8.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/8.o" "$BUILD_DIR/tmp/8.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/sound_banks.cpp" -o "$BUILD_DIR/tmp/8.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/8.o" "$BUILD_DIR/tmp/8.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/app" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/app/sound_banks.cpp" -o "$BUILD_DIR/obj/8.o"
    fi
}

build_unit_9() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/top_menu.cpp" -o "$BUILD_DIR/tmp/9.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/9.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/9.ii" -o "$BUILD_DIR/tmp/9.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/9.o" "$BUILD_DIR/tmp/9.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/top_menu.cpp" -o "$BUILD_DIR/tmp/9.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/9.o" "$BUILD_DIR/tmp/9.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/top_menu.cpp" -o "$BUILD_DIR/obj/9.o"
    fi
}

build_unit_10() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/taiken_sequence.cpp" -o "$BUILD_DIR/tmp/10.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/10.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/10.ii" -o "$BUILD_DIR/tmp/10.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/10.o" "$BUILD_DIR/tmp/10.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/taiken_sequence.cpp" -o "$BUILD_DIR/tmp/10.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/10.o" "$BUILD_DIR/tmp/10.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/taiken_sequence.cpp" -o "$BUILD_DIR/obj/10.o"
    fi
}

build_unit_11() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/ruler_mpeg.cpp" -o "$BUILD_DIR/tmp/11.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/11.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/11.ii" -o "$BUILD_DIR/tmp/11.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/11.o" "$BUILD_DIR/tmp/11.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/ruler_mpeg.cpp" -o "$BUILD_DIR/tmp/11.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/11.o" "$BUILD_DIR/tmp/11.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/ruler_mpeg.cpp" -o "$BUILD_DIR/obj/11.o"
    fi
}

build_unit_12() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/ruler_unit.cpp" -o "$BUILD_DIR/tmp/12.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/12.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/12.ii" -o "$BUILD_DIR/tmp/12.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/12.o" "$BUILD_DIR/tmp/12.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/ruler_unit.cpp" -o "$BUILD_DIR/tmp/12.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/12.o" "$BUILD_DIR/tmp/12.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/ruler_unit.cpp" -o "$BUILD_DIR/obj/12.o"
    fi
}

build_unit_13() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/select_color_unit.cpp" -o "$BUILD_DIR/tmp/13.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/13.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/13.ii" -o "$BUILD_DIR/tmp/13.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/13.o" "$BUILD_DIR/tmp/13.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/select_color_unit.cpp" -o "$BUILD_DIR/tmp/13.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/13.o" "$BUILD_DIR/tmp/13.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/select_color_unit.cpp" -o "$BUILD_DIR/obj/13.o"
    fi
}

build_unit_14() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_model.cpp" -o "$BUILD_DIR/tmp/14.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/14.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/14.ii" -o "$BUILD_DIR/tmp/14.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/14.o" "$BUILD_DIR/tmp/14.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_model.cpp" -o "$BUILD_DIR/tmp/14.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/14.o" "$BUILD_DIR/tmp/14.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_model.cpp" -o "$BUILD_DIR/obj/14.o"
    fi
}

build_unit_15() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/mpeg_image.cpp" -o "$BUILD_DIR/tmp/15.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/15.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/15.ii" -o "$BUILD_DIR/tmp/15.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/15.o" "$BUILD_DIR/tmp/15.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/mpeg_image.cpp" -o "$BUILD_DIR/tmp/15.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/15.o" "$BUILD_DIR/tmp/15.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/mpeg_image.cpp" -o "$BUILD_DIR/obj/15.o"
    fi
}

build_unit_16() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/side_ruler.cpp" -o "$BUILD_DIR/tmp/16.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/16.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/16.ii" -o "$BUILD_DIR/tmp/16.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/16.o" "$BUILD_DIR/tmp/16.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/side_ruler.cpp" -o "$BUILD_DIR/tmp/16.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/16.o" "$BUILD_DIR/tmp/16.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/side_ruler.cpp" -o "$BUILD_DIR/obj/16.o"
    fi
}

build_unit_17() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/peak_light.cpp" -o "$BUILD_DIR/tmp/17.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/17.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/17.ii" -o "$BUILD_DIR/tmp/17.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/17.o" "$BUILD_DIR/tmp/17.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/peak_light.cpp" -o "$BUILD_DIR/tmp/17.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/17.o" "$BUILD_DIR/tmp/17.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/peak_light.cpp" -o "$BUILD_DIR/obj/17.o"
    fi
}

build_unit_18() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/camera_man.cpp" -o "$BUILD_DIR/tmp/18.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/18.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/18.ii" -o "$BUILD_DIR/tmp/18.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/18.o" "$BUILD_DIR/tmp/18.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/camera_man.cpp" -o "$BUILD_DIR/tmp/18.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/18.o" "$BUILD_DIR/tmp/18.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/camera_man.cpp" -o "$BUILD_DIR/obj/18.o"
    fi
}

build_unit_19() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_range.cpp" -o "$BUILD_DIR/tmp/19.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/19.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/19.ii" -o "$BUILD_DIR/tmp/19.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/19.o" "$BUILD_DIR/tmp/19.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_range.cpp" -o "$BUILD_DIR/tmp/19.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/19.o" "$BUILD_DIR/tmp/19.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_range.cpp" -o "$BUILD_DIR/obj/19.o"
    fi
}

build_unit_20() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_timer.cpp" -o "$BUILD_DIR/tmp/20.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/20.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/20.ii" -o "$BUILD_DIR/tmp/20.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/20.o" "$BUILD_DIR/tmp/20.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_timer.cpp" -o "$BUILD_DIR/tmp/20.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/20.o" "$BUILD_DIR/tmp/20.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_timer.cpp" -o "$BUILD_DIR/obj/20.o"
    fi
}

build_unit_21() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/showroom.cpp" -o "$BUILD_DIR/tmp/21.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/21.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/21.ii" -o "$BUILD_DIR/tmp/21.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/21.o" "$BUILD_DIR/tmp/21.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/showroom.cpp" -o "$BUILD_DIR/tmp/21.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/21.o" "$BUILD_DIR/tmp/21.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/showroom.cpp" -o "$BUILD_DIR/obj/21.o"
    fi
}

build_unit_22() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_movie.cpp" -o "$BUILD_DIR/tmp/22.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/22.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/22.ii" -o "$BUILD_DIR/tmp/22.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/22.o" "$BUILD_DIR/tmp/22.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_movie.cpp" -o "$BUILD_DIR/tmp/22.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/22.o" "$BUILD_DIR/tmp/22.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_movie.cpp" -o "$BUILD_DIR/obj/22.o"
    fi
}

build_unit_23() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/blur_2d.cpp" -o "$BUILD_DIR/tmp/23.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/23.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/23.ii" -o "$BUILD_DIR/tmp/23.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/23.o" "$BUILD_DIR/tmp/23.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/blur_2d.cpp" -o "$BUILD_DIR/tmp/23.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/23.o" "$BUILD_DIR/tmp/23.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/blur_2d.cpp" -o "$BUILD_DIR/obj/23.o"
    fi
}

build_unit_24() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_drawables.cpp" -o "$BUILD_DIR/tmp/24.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/24.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/24.ii" -o "$BUILD_DIR/tmp/24.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/24.o" "$BUILD_DIR/tmp/24.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_drawables.cpp" -o "$BUILD_DIR/tmp/24.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/24.o" "$BUILD_DIR/tmp/24.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_drawables.cpp" -o "$BUILD_DIR/obj/24.o"
    fi
}

build_unit_25() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_object.cpp" -o "$BUILD_DIR/tmp/25.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/25.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/25.ii" -o "$BUILD_DIR/tmp/25.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/25.o" "$BUILD_DIR/tmp/25.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_object.cpp" -o "$BUILD_DIR/tmp/25.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/25.o" "$BUILD_DIR/tmp/25.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_object.cpp" -o "$BUILD_DIR/obj/25.o"
    fi
}

build_unit_26() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_script.cpp" -o "$BUILD_DIR/tmp/26.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/26.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/26.ii" -o "$BUILD_DIR/tmp/26.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/26.o" "$BUILD_DIR/tmp/26.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_script.cpp" -o "$BUILD_DIR/tmp/26.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/26.o" "$BUILD_DIR/tmp/26.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_script.cpp" -o "$BUILD_DIR/obj/26.o"
    fi
}

build_unit_27() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_stub.cpp" -o "$BUILD_DIR/tmp/27.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/27.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/27.ii" -o "$BUILD_DIR/tmp/27.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/27.o" "$BUILD_DIR/tmp/27.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_stub.cpp" -o "$BUILD_DIR/tmp/27.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/27.o" "$BUILD_DIR/tmp/27.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/menu_stub.cpp" -o "$BUILD_DIR/obj/27.o"
    fi
}

build_unit_28() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/attract_movie.cpp" -o "$BUILD_DIR/tmp/28.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/28.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/28.ii" -o "$BUILD_DIR/tmp/28.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/28.o" "$BUILD_DIR/tmp/28.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/attract_movie.cpp" -o "$BUILD_DIR/tmp/28.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/28.o" "$BUILD_DIR/tmp/28.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/menu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/menu/attract_movie.cpp" -o "$BUILD_DIR/obj/28.o"
    fi
}

build_unit_29() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_base.cpp" -o "$BUILD_DIR/tmp/29.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/29.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/29.ii" -o "$BUILD_DIR/tmp/29.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/29.o" "$BUILD_DIR/tmp/29.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_base.cpp" -o "$BUILD_DIR/tmp/29.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/29.o" "$BUILD_DIR/tmp/29.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_base.cpp" -o "$BUILD_DIR/obj/29.o"
    fi
}

build_unit_30() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_loader.cpp" -o "$BUILD_DIR/tmp/30.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/30.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/30.ii" -o "$BUILD_DIR/tmp/30.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/30.o" "$BUILD_DIR/tmp/30.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_loader.cpp" -o "$BUILD_DIR/tmp/30.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/30.o" "$BUILD_DIR/tmp/30.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_loader.cpp" -o "$BUILD_DIR/obj/30.o"
    fi
}

build_unit_31() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_surface.cpp" -o "$BUILD_DIR/tmp/31.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/31.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/31.ii" -o "$BUILD_DIR/tmp/31.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/31.o" "$BUILD_DIR/tmp/31.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_surface.cpp" -o "$BUILD_DIR/tmp/31.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/31.o" "$BUILD_DIR/tmp/31.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_surface.cpp" -o "$BUILD_DIR/obj/31.o"
    fi
}

build_unit_32() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_display.cpp" -o "$BUILD_DIR/tmp/32.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/32.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/32.ii" -o "$BUILD_DIR/tmp/32.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/32.o" "$BUILD_DIR/tmp/32.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_display.cpp" -o "$BUILD_DIR/tmp/32.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/32.o" "$BUILD_DIR/tmp/32.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_display.cpp" -o "$BUILD_DIR/obj/32.o"
    fi
}

build_unit_33() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_entry.cpp" -o "$BUILD_DIR/tmp/33.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/33.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/33.ii" -o "$BUILD_DIR/tmp/33.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/33.o" "$BUILD_DIR/tmp/33.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_entry.cpp" -o "$BUILD_DIR/tmp/33.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/33.o" "$BUILD_DIR/tmp/33.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_entry.cpp" -o "$BUILD_DIR/obj/33.o"
    fi
}

build_unit_34() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_factory.cpp" -o "$BUILD_DIR/tmp/34.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/34.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/34.ii" -o "$BUILD_DIR/tmp/34.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/34.o" "$BUILD_DIR/tmp/34.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_factory.cpp" -o "$BUILD_DIR/tmp/34.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/34.o" "$BUILD_DIR/tmp/34.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_factory.cpp" -o "$BUILD_DIR/obj/34.o"
    fi
}

build_unit_35() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_input.cpp" -o "$BUILD_DIR/tmp/35.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/35.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/35.ii" -o "$BUILD_DIR/tmp/35.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/35.o" "$BUILD_DIR/tmp/35.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_input.cpp" -o "$BUILD_DIR/tmp/35.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/35.o" "$BUILD_DIR/tmp/35.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_input.cpp" -o "$BUILD_DIR/obj/35.o"
    fi
}

build_unit_36() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_list.cpp" -o "$BUILD_DIR/tmp/36.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/36.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/36.ii" -o "$BUILD_DIR/tmp/36.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/36.o" "$BUILD_DIR/tmp/36.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_list.cpp" -o "$BUILD_DIR/tmp/36.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/36.o" "$BUILD_DIR/tmp/36.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_list.cpp" -o "$BUILD_DIR/obj/36.o"
    fi
}

build_unit_37() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_sound.cpp" -o "$BUILD_DIR/tmp/37.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/37.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/37.ii" -o "$BUILD_DIR/tmp/37.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/37.o" "$BUILD_DIR/tmp/37.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_sound.cpp" -o "$BUILD_DIR/tmp/37.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/37.o" "$BUILD_DIR/tmp/37.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/entry_sound.cpp" -o "$BUILD_DIR/obj/37.o"
    fi
}

build_unit_38() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_pause.cpp" -o "$BUILD_DIR/tmp/38.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/38.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/38.ii" -o "$BUILD_DIR/tmp/38.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/38.o" "$BUILD_DIR/tmp/38.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_pause.cpp" -o "$BUILD_DIR/tmp/38.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/38.o" "$BUILD_DIR/tmp/38.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_pause.cpp" -o "$BUILD_DIR/obj/38.o"
    fi
}

build_unit_39() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_festival.cpp" -o "$BUILD_DIR/tmp/39.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/39.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/39.ii" -o "$BUILD_DIR/tmp/39.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/39.o" "$BUILD_DIR/tmp/39.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_festival.cpp" -o "$BUILD_DIR/tmp/39.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/39.o" "$BUILD_DIR/tmp/39.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_festival.cpp" -o "$BUILD_DIR/obj/39.o"
    fi
}

build_unit_40() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/texture_pool.cpp" -o "$BUILD_DIR/tmp/40.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/40.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/40.ii" -o "$BUILD_DIR/tmp/40.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/40.o" "$BUILD_DIR/tmp/40.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/texture_pool.cpp" -o "$BUILD_DIR/tmp/40.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/40.o" "$BUILD_DIR/tmp/40.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/texture_pool.cpp" -o "$BUILD_DIR/obj/40.o"
    fi
}

build_unit_41() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/background_quad.cpp" -o "$BUILD_DIR/tmp/41.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/41.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/41.ii" -o "$BUILD_DIR/tmp/41.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/41.o" "$BUILD_DIR/tmp/41.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/background_quad.cpp" -o "$BUILD_DIR/tmp/41.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/41.o" "$BUILD_DIR/tmp/41.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/background_quad.cpp" -o "$BUILD_DIR/obj/41.o"
    fi
}

build_unit_42() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_background.cpp" -o "$BUILD_DIR/tmp/42.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/42.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/42.ii" -o "$BUILD_DIR/tmp/42.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/42.o" "$BUILD_DIR/tmp/42.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_background.cpp" -o "$BUILD_DIR/tmp/42.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/42.o" "$BUILD_DIR/tmp/42.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/course_background.cpp" -o "$BUILD_DIR/obj/42.o"
    fi
}

build_unit_43() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/hud" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/hud/race_hud.cpp" -o "$BUILD_DIR/tmp/43.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/43.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/43.ii" -o "$BUILD_DIR/tmp/43.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/43.o" "$BUILD_DIR/tmp/43.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/hud" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/hud/race_hud.cpp" -o "$BUILD_DIR/tmp/43.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/43.o" "$BUILD_DIR/tmp/43.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/hud" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/hud/race_hud.cpp" -o "$BUILD_DIR/obj/43.o"
    fi
}

build_unit_44() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/axis_q12.cpp" -o "$BUILD_DIR/tmp/44.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/44.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/44.ii" -o "$BUILD_DIR/tmp/44.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/44.o" "$BUILD_DIR/tmp/44.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/axis_q12.cpp" -o "$BUILD_DIR/tmp/44.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/44.o" "$BUILD_DIR/tmp/44.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/axis_q12.cpp" -o "$BUILD_DIR/obj/44.o"
    fi
}

build_unit_45() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/distance_approx.cpp" -o "$BUILD_DIR/tmp/45.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/45.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/45.ii" -o "$BUILD_DIR/tmp/45.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/45.o" "$BUILD_DIR/tmp/45.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/distance_approx.cpp" -o "$BUILD_DIR/tmp/45.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/45.o" "$BUILD_DIR/tmp/45.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/distance_approx.cpp" -o "$BUILD_DIR/obj/45.o"
    fi
}

build_unit_46() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_table.cpp" -o "$BUILD_DIR/tmp/46.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/46.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/46.ii" -o "$BUILD_DIR/tmp/46.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/46.o" "$BUILD_DIR/tmp/46.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_table.cpp" -o "$BUILD_DIR/tmp/46.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/46.o" "$BUILD_DIR/tmp/46.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_table.cpp" -o "$BUILD_DIR/obj/46.o"
    fi
}

build_unit_47() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_short.cpp" -o "$BUILD_DIR/tmp/47.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/47.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/47.ii" -o "$BUILD_DIR/tmp/47.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/47.o" "$BUILD_DIR/tmp/47.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_short.cpp" -o "$BUILD_DIR/tmp/47.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/47.o" "$BUILD_DIR/tmp/47.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_short.cpp" -o "$BUILD_DIR/obj/47.o"
    fi
}

build_unit_48() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_pair.cpp" -o "$BUILD_DIR/tmp/48.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/48.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/48.ii" -o "$BUILD_DIR/tmp/48.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/48.o" "$BUILD_DIR/tmp/48.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_pair.cpp" -o "$BUILD_DIR/tmp/48.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/48.o" "$BUILD_DIR/tmp/48.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/curve_pair.cpp" -o "$BUILD_DIR/obj/48.o"
    fi
}

build_unit_49() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/model_setup.cpp" -o "$BUILD_DIR/tmp/49.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/49.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/49.ii" -o "$BUILD_DIR/tmp/49.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/49.o" "$BUILD_DIR/tmp/49.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/model_setup.cpp" -o "$BUILD_DIR/tmp/49.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/49.o" "$BUILD_DIR/tmp/49.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/model_setup.cpp" -o "$BUILD_DIR/obj/49.o"
    fi
}

build_unit_50() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/vehicle_stubs.cpp" -o "$BUILD_DIR/tmp/50.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/50.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/50.ii" -o "$BUILD_DIR/tmp/50.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/50.o" "$BUILD_DIR/tmp/50.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/vehicle_stubs.cpp" -o "$BUILD_DIR/tmp/50.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/50.o" "$BUILD_DIR/tmp/50.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/vehicle_stubs.cpp" -o "$BUILD_DIR/obj/50.o"
    fi
}

build_unit_51() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/feedback_curve.cpp" -o "$BUILD_DIR/tmp/51.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/51.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/51.ii" -o "$BUILD_DIR/tmp/51.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/51.o" "$BUILD_DIR/tmp/51.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/feedback_curve.cpp" -o "$BUILD_DIR/tmp/51.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/51.o" "$BUILD_DIR/tmp/51.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/feedback_curve.cpp" -o "$BUILD_DIR/obj/51.o"
    fi
}

build_unit_52() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/aero.cpp" -o "$BUILD_DIR/tmp/52.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/52.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/52.ii" -o "$BUILD_DIR/tmp/52.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/52.o" "$BUILD_DIR/tmp/52.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/aero.cpp" -o "$BUILD_DIR/tmp/52.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/52.o" "$BUILD_DIR/tmp/52.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/aero.cpp" -o "$BUILD_DIR/obj/52.o"
    fi
}

build_unit_53() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/car_setup.cpp" -o "$BUILD_DIR/tmp/53.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/53.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/53.ii" -o "$BUILD_DIR/tmp/53.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/53.o" "$BUILD_DIR/tmp/53.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/car_setup.cpp" -o "$BUILD_DIR/tmp/53.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/53.o" "$BUILD_DIR/tmp/53.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/car_setup.cpp" -o "$BUILD_DIR/obj/53.o"
    fi
}

build_unit_54() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/vehicle_init.cpp" -o "$BUILD_DIR/tmp/54.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/54.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/54.ii" -o "$BUILD_DIR/tmp/54.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/54.o" "$BUILD_DIR/tmp/54.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/vehicle_init.cpp" -o "$BUILD_DIR/tmp/54.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/54.o" "$BUILD_DIR/tmp/54.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/vehicle_init.cpp" -o "$BUILD_DIR/obj/54.o"
    fi
}

build_unit_55() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/enemy_line_names.cpp" -o "$BUILD_DIR/tmp/55.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/55.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/55.ii" -o "$BUILD_DIR/tmp/55.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/55.o" "$BUILD_DIR/tmp/55.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/enemy_line_names.cpp" -o "$BUILD_DIR/tmp/55.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/55.o" "$BUILD_DIR/tmp/55.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/enemy_line_names.cpp" -o "$BUILD_DIR/obj/55.o"
    fi
}

build_unit_56() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/enemy_line.cpp" -o "$BUILD_DIR/tmp/56.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/56.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/56.ii" -o "$BUILD_DIR/tmp/56.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/56.o" "$BUILD_DIR/tmp/56.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/enemy_line.cpp" -o "$BUILD_DIR/tmp/56.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/56.o" "$BUILD_DIR/tmp/56.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/enemy_line.cpp" -o "$BUILD_DIR/obj/56.o"
    fi
}

build_unit_57() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/steering_feedback.cpp" -o "$BUILD_DIR/tmp/57.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/57.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/57.ii" -o "$BUILD_DIR/tmp/57.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/57.o" "$BUILD_DIR/tmp/57.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/steering_feedback.cpp" -o "$BUILD_DIR/tmp/57.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/57.o" "$BUILD_DIR/tmp/57.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/steering_feedback.cpp" -o "$BUILD_DIR/obj/57.o"
    fi
}

build_unit_58() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/angle_step.cpp" -o "$BUILD_DIR/tmp/58.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/58.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/58.ii" -o "$BUILD_DIR/tmp/58.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/58.o" "$BUILD_DIR/tmp/58.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/angle_step.cpp" -o "$BUILD_DIR/tmp/58.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/58.o" "$BUILD_DIR/tmp/58.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/angle_step.cpp" -o "$BUILD_DIR/obj/58.o"
    fi
}

build_unit_59() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/engine_performance.cpp" -o "$BUILD_DIR/tmp/59.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/59.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/59.ii" -o "$BUILD_DIR/tmp/59.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/59.o" "$BUILD_DIR/tmp/59.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/engine_performance.cpp" -o "$BUILD_DIR/tmp/59.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/59.o" "$BUILD_DIR/tmp/59.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/engine_performance.cpp" -o "$BUILD_DIR/obj/59.o"
    fi
}

build_unit_60() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/engine_limits.cpp" -o "$BUILD_DIR/tmp/60.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/60.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/60.ii" -o "$BUILD_DIR/tmp/60.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/60.o" "$BUILD_DIR/tmp/60.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/engine_limits.cpp" -o "$BUILD_DIR/tmp/60.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/60.o" "$BUILD_DIR/tmp/60.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/engine_limits.cpp" -o "$BUILD_DIR/obj/60.o"
    fi
}

build_unit_61() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/transmission.cpp" -o "$BUILD_DIR/tmp/61.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/61.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/61.ii" -o "$BUILD_DIR/tmp/61.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/61.o" "$BUILD_DIR/tmp/61.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/transmission.cpp" -o "$BUILD_DIR/tmp/61.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/61.o" "$BUILD_DIR/tmp/61.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/transmission.cpp" -o "$BUILD_DIR/obj/61.o"
    fi
}

build_unit_62() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/tire_dimensions.cpp" -o "$BUILD_DIR/tmp/62.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/62.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/62.ii" -o "$BUILD_DIR/tmp/62.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/62.o" "$BUILD_DIR/tmp/62.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/tire_dimensions.cpp" -o "$BUILD_DIR/tmp/62.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/62.o" "$BUILD_DIR/tmp/62.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/tire_dimensions.cpp" -o "$BUILD_DIR/obj/62.o"
    fi
}

build_unit_63() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/gear_ratios.cpp" -o "$BUILD_DIR/tmp/63.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/63.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/63.ii" -o "$BUILD_DIR/tmp/63.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/63.o" "$BUILD_DIR/tmp/63.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/gear_ratios.cpp" -o "$BUILD_DIR/tmp/63.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/63.o" "$BUILD_DIR/tmp/63.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/gear_ratios.cpp" -o "$BUILD_DIR/obj/63.o"
    fi
}

build_unit_64() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_slip.cpp" -o "$BUILD_DIR/tmp/64.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/64.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/64.ii" -o "$BUILD_DIR/tmp/64.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/64.o" "$BUILD_DIR/tmp/64.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_slip.cpp" -o "$BUILD_DIR/tmp/64.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/64.o" "$BUILD_DIR/tmp/64.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_slip.cpp" -o "$BUILD_DIR/obj/64.o"
    fi
}

build_unit_65() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_contact_gain.cpp" -o "$BUILD_DIR/tmp/65.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/65.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/65.ii" -o "$BUILD_DIR/tmp/65.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/65.o" "$BUILD_DIR/tmp/65.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_contact_gain.cpp" -o "$BUILD_DIR/tmp/65.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/65.o" "$BUILD_DIR/tmp/65.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_contact_gain.cpp" -o "$BUILD_DIR/obj/65.o"
    fi
}

build_unit_66() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/default_race_settings.cpp" -o "$BUILD_DIR/tmp/66.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/66.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/66.ii" -o "$BUILD_DIR/tmp/66.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/66.o" "$BUILD_DIR/tmp/66.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/default_race_settings.cpp" -o "$BUILD_DIR/tmp/66.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/66.o" "$BUILD_DIR/tmp/66.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/default_race_settings.cpp" -o "$BUILD_DIR/obj/66.o"
    fi
}

build_unit_67() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/vehicle_settings.cpp" -o "$BUILD_DIR/tmp/67.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/67.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/67.ii" -o "$BUILD_DIR/tmp/67.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/67.o" "$BUILD_DIR/tmp/67.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/vehicle_settings.cpp" -o "$BUILD_DIR/tmp/67.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/67.o" "$BUILD_DIR/tmp/67.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/vehicle_settings.cpp" -o "$BUILD_DIR/obj/67.o"
    fi
}

build_unit_68() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/steering_assist.cpp" -o "$BUILD_DIR/tmp/68.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/68.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/68.ii" -o "$BUILD_DIR/tmp/68.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/68.o" "$BUILD_DIR/tmp/68.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/steering_assist.cpp" -o "$BUILD_DIR/tmp/68.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/68.o" "$BUILD_DIR/tmp/68.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/steering_assist.cpp" -o "$BUILD_DIR/obj/68.o"
    fi
}

build_unit_69() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/ai_driver.cpp" -o "$BUILD_DIR/tmp/69.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/69.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/69.ii" -o "$BUILD_DIR/tmp/69.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/69.o" "$BUILD_DIR/tmp/69.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/ai_driver.cpp" -o "$BUILD_DIR/tmp/69.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/69.o" "$BUILD_DIR/tmp/69.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/ai_driver.cpp" -o "$BUILD_DIR/obj/69.o"
    fi
}

build_unit_70() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/ai_line_control.cpp" -o "$BUILD_DIR/tmp/70.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/70.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/70.ii" -o "$BUILD_DIR/tmp/70.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/70.o" "$BUILD_DIR/tmp/70.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/ai_line_control.cpp" -o "$BUILD_DIR/tmp/70.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/70.o" "$BUILD_DIR/tmp/70.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/ai_line_control.cpp" -o "$BUILD_DIR/obj/70.o"
    fi
}

build_unit_71() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/gear_shift.cpp" -o "$BUILD_DIR/tmp/71.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/71.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/71.ii" -o "$BUILD_DIR/tmp/71.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/71.o" "$BUILD_DIR/tmp/71.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/gear_shift.cpp" -o "$BUILD_DIR/tmp/71.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/71.o" "$BUILD_DIR/tmp/71.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/ai" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/ai/gear_shift.cpp" -o "$BUILD_DIR/obj/71.o"
    fi
}

build_unit_72() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/differential.cpp" -o "$BUILD_DIR/tmp/72.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/72.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/72.ii" -o "$BUILD_DIR/tmp/72.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/72.o" "$BUILD_DIR/tmp/72.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/differential.cpp" -o "$BUILD_DIR/tmp/72.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/72.o" "$BUILD_DIR/tmp/72.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/differential.cpp" -o "$BUILD_DIR/obj/72.o"
    fi
}

build_unit_73() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/drivetrain.cpp" -o "$BUILD_DIR/tmp/73.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/73.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/73.ii" -o "$BUILD_DIR/tmp/73.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/73.o" "$BUILD_DIR/tmp/73.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/drivetrain.cpp" -o "$BUILD_DIR/tmp/73.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/73.o" "$BUILD_DIR/tmp/73.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/drivetrain.cpp" -o "$BUILD_DIR/obj/73.o"
    fi
}

build_unit_74() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_direction.cpp" -o "$BUILD_DIR/tmp/74.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/74.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/74.ii" -o "$BUILD_DIR/tmp/74.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/74.o" "$BUILD_DIR/tmp/74.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_direction.cpp" -o "$BUILD_DIR/tmp/74.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/74.o" "$BUILD_DIR/tmp/74.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_direction.cpp" -o "$BUILD_DIR/obj/74.o"
    fi
}

build_unit_75() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/suspension.cpp" -o "$BUILD_DIR/tmp/75.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/75.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/75.ii" -o "$BUILD_DIR/tmp/75.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/75.o" "$BUILD_DIR/tmp/75.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/suspension.cpp" -o "$BUILD_DIR/tmp/75.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/75.o" "$BUILD_DIR/tmp/75.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/suspension.cpp" -o "$BUILD_DIR/obj/75.o"
    fi
}

build_unit_76() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/body_corners.cpp" -o "$BUILD_DIR/tmp/76.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/76.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/76.ii" -o "$BUILD_DIR/tmp/76.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/76.o" "$BUILD_DIR/tmp/76.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/body_corners.cpp" -o "$BUILD_DIR/tmp/76.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/76.o" "$BUILD_DIR/tmp/76.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/body_corners.cpp" -o "$BUILD_DIR/obj/76.o"
    fi
}

build_unit_77() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_offsets.cpp" -o "$BUILD_DIR/tmp/77.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/77.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/77.ii" -o "$BUILD_DIR/tmp/77.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/77.o" "$BUILD_DIR/tmp/77.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_offsets.cpp" -o "$BUILD_DIR/tmp/77.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/77.o" "$BUILD_DIR/tmp/77.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_offsets.cpp" -o "$BUILD_DIR/obj/77.o"
    fi
}

build_unit_78() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_magnitude.cpp" -o "$BUILD_DIR/tmp/78.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/78.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/78.ii" -o "$BUILD_DIR/tmp/78.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/78.o" "$BUILD_DIR/tmp/78.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_magnitude.cpp" -o "$BUILD_DIR/tmp/78.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/78.o" "$BUILD_DIR/tmp/78.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_magnitude.cpp" -o "$BUILD_DIR/obj/78.o"
    fi
}

build_unit_79() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/tire_response.cpp" -o "$BUILD_DIR/tmp/79.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/79.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/79.ii" -o "$BUILD_DIR/tmp/79.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/79.o" "$BUILD_DIR/tmp/79.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/tire_response.cpp" -o "$BUILD_DIR/tmp/79.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/79.o" "$BUILD_DIR/tmp/79.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/tire_response.cpp" -o "$BUILD_DIR/obj/79.o"
    fi
}

build_unit_80() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_motion.cpp" -o "$BUILD_DIR/tmp/80.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/80.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/80.ii" -o "$BUILD_DIR/tmp/80.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/80.o" "$BUILD_DIR/tmp/80.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_motion.cpp" -o "$BUILD_DIR/tmp/80.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/80.o" "$BUILD_DIR/tmp/80.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/wheel_motion.cpp" -o "$BUILD_DIR/obj/80.o"
    fi
}

build_unit_81() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/suspension_motion.cpp" -o "$BUILD_DIR/tmp/81.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/81.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/81.ii" -o "$BUILD_DIR/tmp/81.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/81.o" "$BUILD_DIR/tmp/81.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/suspension_motion.cpp" -o "$BUILD_DIR/tmp/81.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/81.o" "$BUILD_DIR/tmp/81.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/suspension_motion.cpp" -o "$BUILD_DIR/obj/81.o"
    fi
}

build_unit_82() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/car_proximity.cpp" -o "$BUILD_DIR/tmp/82.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/82.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/82.ii" -o "$BUILD_DIR/tmp/82.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/82.o" "$BUILD_DIR/tmp/82.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/car_proximity.cpp" -o "$BUILD_DIR/tmp/82.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/82.o" "$BUILD_DIR/tmp/82.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/car_proximity.cpp" -o "$BUILD_DIR/obj/82.o"
    fi
}

build_unit_83() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/course_sweep.cpp" -o "$BUILD_DIR/tmp/83.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/83.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/83.ii" -o "$BUILD_DIR/tmp/83.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/83.o" "$BUILD_DIR/tmp/83.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/course_sweep.cpp" -o "$BUILD_DIR/tmp/83.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/83.o" "$BUILD_DIR/tmp/83.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/course_sweep.cpp" -o "$BUILD_DIR/obj/83.o"
    fi
}

build_unit_84() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/collision_grid.cpp" -o "$BUILD_DIR/tmp/84.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/84.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/84.ii" -o "$BUILD_DIR/tmp/84.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/84.o" "$BUILD_DIR/tmp/84.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/collision_grid.cpp" -o "$BUILD_DIR/tmp/84.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/84.o" "$BUILD_DIR/tmp/84.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/collision_grid.cpp" -o "$BUILD_DIR/obj/84.o"
    fi
}

build_unit_85() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/collision_step.cpp" -o "$BUILD_DIR/tmp/85.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/85.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/85.ii" -o "$BUILD_DIR/tmp/85.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/85.o" "$BUILD_DIR/tmp/85.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/collision_step.cpp" -o "$BUILD_DIR/tmp/85.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/85.o" "$BUILD_DIR/tmp/85.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/physics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/physics/collision_step.cpp" -o "$BUILD_DIR/obj/85.o"
    fi
}

build_unit_86() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/lap_time.cpp" -o "$BUILD_DIR/tmp/86.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/86.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/86.ii" -o "$BUILD_DIR/tmp/86.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/86.o" "$BUILD_DIR/tmp/86.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/lap_time.cpp" -o "$BUILD_DIR/tmp/86.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/86.o" "$BUILD_DIR/tmp/86.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/lap_time.cpp" -o "$BUILD_DIR/obj/86.o"
    fi
}

build_unit_87() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_gaps.cpp" -o "$BUILD_DIR/tmp/87.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/87.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/87.ii" -o "$BUILD_DIR/tmp/87.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/87.o" "$BUILD_DIR/tmp/87.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_gaps.cpp" -o "$BUILD_DIR/tmp/87.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/87.o" "$BUILD_DIR/tmp/87.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_gaps.cpp" -o "$BUILD_DIR/obj/87.o"
    fi
}

build_unit_88() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_order.cpp" -o "$BUILD_DIR/tmp/88.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/88.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/88.ii" -o "$BUILD_DIR/tmp/88.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/88.o" "$BUILD_DIR/tmp/88.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_order.cpp" -o "$BUILD_DIR/tmp/88.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/88.o" "$BUILD_DIR/tmp/88.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_order.cpp" -o "$BUILD_DIR/obj/88.o"
    fi
}

build_unit_89() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_timing.cpp" -o "$BUILD_DIR/tmp/89.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/89.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/89.ii" -o "$BUILD_DIR/tmp/89.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/89.o" "$BUILD_DIR/tmp/89.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_timing.cpp" -o "$BUILD_DIR/tmp/89.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/89.o" "$BUILD_DIR/tmp/89.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_timing.cpp" -o "$BUILD_DIR/obj/89.o"
    fi
}

build_unit_90() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_step.cpp" -o "$BUILD_DIR/tmp/90.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/90.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/90.ii" -o "$BUILD_DIR/tmp/90.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/90.o" "$BUILD_DIR/tmp/90.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_step.cpp" -o "$BUILD_DIR/tmp/90.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/90.o" "$BUILD_DIR/tmp/90.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/race" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/race/race_step.cpp" -o "$BUILD_DIR/obj/90.o"
    fi
}

build_unit_91() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/automobile_camera.cpp" -o "$BUILD_DIR/tmp/91.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/91.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/91.ii" -o "$BUILD_DIR/tmp/91.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/91.o" "$BUILD_DIR/tmp/91.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/automobile_camera.cpp" -o "$BUILD_DIR/tmp/91.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/91.o" "$BUILD_DIR/tmp/91.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/automobile_camera.cpp" -o "$BUILD_DIR/obj/91.o"
    fi
}

build_unit_92() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/camera_base.cpp" -o "$BUILD_DIR/tmp/92.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/92.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/92.ii" -o "$BUILD_DIR/tmp/92.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/92.o" "$BUILD_DIR/tmp/92.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/camera_base.cpp" -o "$BUILD_DIR/tmp/92.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/92.o" "$BUILD_DIR/tmp/92.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/camera_base.cpp" -o "$BUILD_DIR/obj/92.o"
    fi
}

build_unit_93() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/course_camera.cpp" -o "$BUILD_DIR/tmp/93.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/93.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/93.ii" -o "$BUILD_DIR/tmp/93.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/93.o" "$BUILD_DIR/tmp/93.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/course_camera.cpp" -o "$BUILD_DIR/tmp/93.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/93.o" "$BUILD_DIR/tmp/93.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/course_camera.cpp" -o "$BUILD_DIR/obj/93.o"
    fi
}

build_unit_94() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/race_camera.cpp" -o "$BUILD_DIR/tmp/94.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/94.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/94.ii" -o "$BUILD_DIR/tmp/94.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/94.o" "$BUILD_DIR/tmp/94.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/race_camera.cpp" -o "$BUILD_DIR/tmp/94.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/94.o" "$BUILD_DIR/tmp/94.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/race_camera.cpp" -o "$BUILD_DIR/obj/94.o"
    fi
}

build_unit_95() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/camera_switcher.cpp" -o "$BUILD_DIR/tmp/95.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/95.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/95.ii" -o "$BUILD_DIR/tmp/95.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/95.o" "$BUILD_DIR/tmp/95.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/camera_switcher.cpp" -o "$BUILD_DIR/tmp/95.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/95.o" "$BUILD_DIR/tmp/95.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/camera_switcher.cpp" -o "$BUILD_DIR/obj/95.o"
    fi
}

build_unit_96() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/menu_car_camera.cpp" -o "$BUILD_DIR/tmp/96.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/96.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/96.ii" -o "$BUILD_DIR/tmp/96.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/96.o" "$BUILD_DIR/tmp/96.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/menu_car_camera.cpp" -o "$BUILD_DIR/tmp/96.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/96.o" "$BUILD_DIR/tmp/96.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/menu_car_camera.cpp" -o "$BUILD_DIR/obj/96.o"
    fi
}

build_unit_97() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/simple_camera.cpp" -o "$BUILD_DIR/tmp/97.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/97.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/97.ii" -o "$BUILD_DIR/tmp/97.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/97.o" "$BUILD_DIR/tmp/97.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/simple_camera.cpp" -o "$BUILD_DIR/tmp/97.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/97.o" "$BUILD_DIR/tmp/97.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/camera" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/camera/simple_camera.cpp" -o "$BUILD_DIR/obj/97.o"
    fi
}

build_unit_98() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/sequencer.c" -o "$BUILD_DIR/tmp/98.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/98.i" -o "$BUILD_DIR/tmp/98.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/98.o" "$BUILD_DIR/tmp/98.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/sequencer.c" -o "$BUILD_DIR/tmp/98.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/98.o" "$BUILD_DIR/tmp/98.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/sequencer.c" -o "$BUILD_DIR/obj/98.o"
    fi
}

build_unit_99() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/voice_update.c" -o "$BUILD_DIR/tmp/99.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/99.i" -o "$BUILD_DIR/tmp/99.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/99.o" "$BUILD_DIR/tmp/99.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/voice_update.c" -o "$BUILD_DIR/tmp/99.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/99.o" "$BUILD_DIR/tmp/99.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/voice_update.c" -o "$BUILD_DIR/obj/99.o"
    fi
}

build_unit_100() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/sound_voice_params.cpp" -o "$BUILD_DIR/tmp/100.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/100.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/100.ii" -o "$BUILD_DIR/tmp/100.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/100.o" "$BUILD_DIR/tmp/100.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/sound_voice_params.cpp" -o "$BUILD_DIR/tmp/100.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/100.o" "$BUILD_DIR/tmp/100.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/sound_voice_params.cpp" -o "$BUILD_DIR/obj/100.o"
    fi
}

build_unit_101() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CPP:-}" ]; then
        run_tool "${EE_CPP}" -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc -E "$ROOT/src/sound/sound_voice.S" -o "$BUILD_DIR/tmp/101.s"
    else
        run_tool "${EE_CC}" -x assembler-with-cpp -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc -E "$ROOT/src/sound/sound_voice.S" -o "$BUILD_DIR/tmp/101.s"
    fi
    prep_ee_asm 0 1 "$BUILD_DIR/tmp/101.s" "$BUILD_DIR/tmp/101.s.tmp" && mv "$BUILD_DIR/tmp/101.s.tmp" "$BUILD_DIR/tmp/101.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/101.o" "$BUILD_DIR/tmp/101.s"
}

build_unit_102() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/bank_upload.c" -o "$BUILD_DIR/tmp/102.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/102.i" -o "$BUILD_DIR/tmp/102.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/102.o" "$BUILD_DIR/tmp/102.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/bank_upload.c" -o "$BUILD_DIR/tmp/102.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/102.o" "$BUILD_DIR/tmp/102.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sound" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sound/bank_upload.c" -o "$BUILD_DIR/obj/102.o"
    fi
}

build_unit_103() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_manager.cpp" -o "$BUILD_DIR/tmp/103.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/103.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/103.ii" -o "$BUILD_DIR/tmp/103.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/103.o" "$BUILD_DIR/tmp/103.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_manager.cpp" -o "$BUILD_DIR/tmp/103.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/103.o" "$BUILD_DIR/tmp/103.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_manager.cpp" -o "$BUILD_DIR/obj/103.o"
    fi
}

build_unit_104() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/control.cpp" -o "$BUILD_DIR/tmp/104.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/104.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/104.ii" -o "$BUILD_DIR/tmp/104.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/104.o" "$BUILD_DIR/tmp/104.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/control.cpp" -o "$BUILD_DIR/tmp/104.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/104.o" "$BUILD_DIR/tmp/104.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/control.cpp" -o "$BUILD_DIR/obj/104.o"
    fi
}

build_unit_105() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_port.cpp" -o "$BUILD_DIR/tmp/105.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/105.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/105.ii" -o "$BUILD_DIR/tmp/105.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/105.o" "$BUILD_DIR/tmp/105.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_port.cpp" -o "$BUILD_DIR/tmp/105.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/105.o" "$BUILD_DIR/tmp/105.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_port.cpp" -o "$BUILD_DIR/obj/105.o"
    fi
}

build_unit_106() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_stick_response.cpp" -o "$BUILD_DIR/tmp/106.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/106.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/106.ii" -o "$BUILD_DIR/tmp/106.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/106.o" "$BUILD_DIR/tmp/106.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_stick_response.cpp" -o "$BUILD_DIR/tmp/106.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/106.o" "$BUILD_DIR/tmp/106.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/pad_stick_response.cpp" -o "$BUILD_DIR/obj/106.o"
    fi
}

build_unit_107() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/font.cpp" -o "$BUILD_DIR/tmp/107.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/107.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/107.ii" -o "$BUILD_DIR/tmp/107.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/107.o" "$BUILD_DIR/tmp/107.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/font.cpp" -o "$BUILD_DIR/tmp/107.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/107.o" "$BUILD_DIR/tmp/107.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/font.cpp" -o "$BUILD_DIR/obj/107.o"
    fi
}

build_unit_108() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/unit_arena.cpp" -o "$BUILD_DIR/tmp/108.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/108.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/108.ii" -o "$BUILD_DIR/tmp/108.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/108.o" "$BUILD_DIR/tmp/108.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/unit_arena.cpp" -o "$BUILD_DIR/tmp/108.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/108.o" "$BUILD_DIR/tmp/108.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/unit_arena.cpp" -o "$BUILD_DIR/obj/108.o"
    fi
}

build_unit_109() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/volume_read.cpp" -o "$BUILD_DIR/tmp/109.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/109.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/109.ii" -o "$BUILD_DIR/tmp/109.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/109.o" "$BUILD_DIR/tmp/109.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/volume_read.cpp" -o "$BUILD_DIR/tmp/109.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/109.o" "$BUILD_DIR/tmp/109.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/volume_read.cpp" -o "$BUILD_DIR/obj/109.o"
    fi
}

build_unit_110() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/disc_read.cpp" -o "$BUILD_DIR/tmp/110.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/110.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/110.ii" -o "$BUILD_DIR/tmp/110.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/110.o" "$BUILD_DIR/tmp/110.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/disc_read.cpp" -o "$BUILD_DIR/tmp/110.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/110.o" "$BUILD_DIR/tmp/110.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/disc_read.cpp" -o "$BUILD_DIR/obj/110.o"
    fi
}

build_unit_111() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/volume_directory.cpp" -o "$BUILD_DIR/tmp/111.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/111.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/111.ii" -o "$BUILD_DIR/tmp/111.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/111.o" "$BUILD_DIR/tmp/111.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/volume_directory.cpp" -o "$BUILD_DIR/tmp/111.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/111.o" "$BUILD_DIR/tmp/111.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/volume_directory.cpp" -o "$BUILD_DIR/obj/111.o"
    fi
}

build_unit_112() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/display.cpp" -o "$BUILD_DIR/tmp/112.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/112.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/112.ii" -o "$BUILD_DIR/tmp/112.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/112.o" "$BUILD_DIR/tmp/112.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/display.cpp" -o "$BUILD_DIR/tmp/112.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/112.o" "$BUILD_DIR/tmp/112.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/display.cpp" -o "$BUILD_DIR/obj/112.o"
    fi
}

build_unit_113() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/background_surface.cpp" -o "$BUILD_DIR/tmp/113.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/113.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/113.ii" -o "$BUILD_DIR/tmp/113.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/113.o" "$BUILD_DIR/tmp/113.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/background_surface.cpp" -o "$BUILD_DIR/tmp/113.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/113.o" "$BUILD_DIR/tmp/113.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/background_surface.cpp" -o "$BUILD_DIR/obj/113.o"
    fi
}

build_unit_114() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/buffer_pool.cpp" -o "$BUILD_DIR/tmp/114.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/114.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/114.ii" -o "$BUILD_DIR/tmp/114.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/114.o" "$BUILD_DIR/tmp/114.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/buffer_pool.cpp" -o "$BUILD_DIR/tmp/114.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/114.o" "$BUILD_DIR/tmp/114.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/buffer_pool.cpp" -o "$BUILD_DIR/obj/114.o"
    fi
}

build_unit_115() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/car_model.cpp" -o "$BUILD_DIR/tmp/115.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/115.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/115.ii" -o "$BUILD_DIR/tmp/115.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/115.o" "$BUILD_DIR/tmp/115.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/car_model.cpp" -o "$BUILD_DIR/tmp/115.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/115.o" "$BUILD_DIR/tmp/115.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/car_model.cpp" -o "$BUILD_DIR/obj/115.o"
    fi
}

build_unit_116() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/model_submit.cpp" -o "$BUILD_DIR/tmp/116.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/116.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/116.ii" -o "$BUILD_DIR/tmp/116.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/116.o" "$BUILD_DIR/tmp/116.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/model_submit.cpp" -o "$BUILD_DIR/tmp/116.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/116.o" "$BUILD_DIR/tmp/116.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/model_submit.cpp" -o "$BUILD_DIR/obj/116.o"
    fi
}

build_unit_117() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/mesh_submit.cpp" -o "$BUILD_DIR/tmp/117.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/117.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/117.ii" -o "$BUILD_DIR/tmp/117.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/117.o" "$BUILD_DIR/tmp/117.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/mesh_submit.cpp" -o "$BUILD_DIR/tmp/117.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/117.o" "$BUILD_DIR/tmp/117.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/mesh_submit.cpp" -o "$BUILD_DIR/obj/117.o"
    fi
}

build_unit_118() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/material_callback.cpp" -o "$BUILD_DIR/tmp/118.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/118.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/118.ii" -o "$BUILD_DIR/tmp/118.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/118.o" "$BUILD_DIR/tmp/118.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/material_callback.cpp" -o "$BUILD_DIR/tmp/118.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/118.o" "$BUILD_DIR/tmp/118.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/graphics" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/material_callback.cpp" -o "$BUILD_DIR/obj/118.o"
    fi
}

build_unit_119() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/tmpmpeg.cpp" -o "$BUILD_DIR/tmp/119.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/119.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/119.ii" -o "$BUILD_DIR/tmp/119.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/119.o" "$BUILD_DIR/tmp/119.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/tmpmpeg.cpp" -o "$BUILD_DIR/tmp/119.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/119.o" "$BUILD_DIR/tmp/119.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/tmpmpeg.cpp" -o "$BUILD_DIR/obj/119.o"
    fi
}

build_unit_120() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/display_mpeg_path3.cpp" -o "$BUILD_DIR/tmp/120.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/120.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/120.ii" -o "$BUILD_DIR/tmp/120.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/120.o" "$BUILD_DIR/tmp/120.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/display_mpeg_path3.cpp" -o "$BUILD_DIR/tmp/120.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/120.o" "$BUILD_DIR/tmp/120.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/display_mpeg_path3.cpp" -o "$BUILD_DIR/obj/120.o"
    fi
}

build_unit_121() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/display_mpeg_path2.cpp" -o "$BUILD_DIR/tmp/121.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/121.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/121.ii" -o "$BUILD_DIR/tmp/121.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/121.o" "$BUILD_DIR/tmp/121.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/display_mpeg_path2.cpp" -o "$BUILD_DIR/tmp/121.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/121.o" "$BUILD_DIR/tmp/121.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/display_mpeg_path2.cpp" -o "$BUILD_DIR/obj/121.o"
    fi
}

build_unit_122() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/cdvd_stream.cpp" -o "$BUILD_DIR/tmp/122.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/122.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/122.ii" -o "$BUILD_DIR/tmp/122.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/122.o" "$BUILD_DIR/tmp/122.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/cdvd_stream.cpp" -o "$BUILD_DIR/tmp/122.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/122.o" "$BUILD_DIR/tmp/122.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/cdvd_stream.cpp" -o "$BUILD_DIR/obj/122.o"
    fi
}

build_unit_123() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/movie_demux.c" -o "$BUILD_DIR/tmp/123.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/123.i" -o "$BUILD_DIR/tmp/123.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/123.o" "$BUILD_DIR/tmp/123.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/movie_demux.c" -o "$BUILD_DIR/tmp/123.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/123.o" "$BUILD_DIR/tmp/123.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/movie_demux.c" -o "$BUILD_DIR/obj/123.o"
    fi
}

build_unit_124() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/movie_audio_transfer.c" -o "$BUILD_DIR/tmp/124.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/124.i" -o "$BUILD_DIR/tmp/124.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/124.o" "$BUILD_DIR/tmp/124.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/movie_audio_transfer.c" -o "$BUILD_DIR/tmp/124.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/124.o" "$BUILD_DIR/tmp/124.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/movie_audio_transfer.c" -o "$BUILD_DIR/obj/124.o"
    fi
}

build_unit_125() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/videodec.c" -o "$BUILD_DIR/tmp/125.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/125.i" -o "$BUILD_DIR/tmp/125.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/125.o" "$BUILD_DIR/tmp/125.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/videodec.c" -o "$BUILD_DIR/tmp/125.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/125.o" "$BUILD_DIR/tmp/125.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/movie" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/movie/videodec.c" -o "$BUILD_DIR/obj/125.o"
    fi
}

build_unit_126() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pglu_sprites.c" -o "$BUILD_DIR/tmp/126.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/126.i" -o "$BUILD_DIR/tmp/126.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/126.o" "$BUILD_DIR/tmp/126.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pglu_sprites.c" -o "$BUILD_DIR/tmp/126.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/126.o" "$BUILD_DIR/tmp/126.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pglu_sprites.c" -o "$BUILD_DIR/obj/126.o"
    fi
}

build_unit_127() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pglu_textures.c" -o "$BUILD_DIR/tmp/127.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/127.i" -o "$BUILD_DIR/tmp/127.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/127.o" "$BUILD_DIR/tmp/127.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pglu_textures.c" -o "$BUILD_DIR/tmp/127.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/127.o" "$BUILD_DIR/tmp/127.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pglu_textures.c" -o "$BUILD_DIR/obj/127.o"
    fi
}

build_unit_128() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_dma.c" -o "$BUILD_DIR/tmp/128.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/128.i" -o "$BUILD_DIR/tmp/128.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/128.o" "$BUILD_DIR/tmp/128.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_dma.c" -o "$BUILD_DIR/tmp/128.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/128.o" "$BUILD_DIR/tmp/128.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_dma.c" -o "$BUILD_DIR/obj/128.o"
    fi
}

build_unit_129() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_enable.c" -o "$BUILD_DIR/tmp/129.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/129.i" -o "$BUILD_DIR/tmp/129.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/129.o" "$BUILD_DIR/tmp/129.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_enable.c" -o "$BUILD_DIR/tmp/129.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/129.o" "$BUILD_DIR/tmp/129.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_enable.c" -o "$BUILD_DIR/obj/129.o"
    fi
}

build_unit_130() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_disable.c" -o "$BUILD_DIR/tmp/130.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/130.i" -o "$BUILD_DIR/tmp/130.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/130.o" "$BUILD_DIR/tmp/130.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_disable.c" -o "$BUILD_DIR/tmp/130.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/130.o" "$BUILD_DIR/tmp/130.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_disable.c" -o "$BUILD_DIR/obj/130.o"
    fi
}

build_unit_131() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_cull_face.c" -o "$BUILD_DIR/tmp/131.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/131.i" -o "$BUILD_DIR/tmp/131.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/131.o" "$BUILD_DIR/tmp/131.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_cull_face.c" -o "$BUILD_DIR/tmp/131.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/131.o" "$BUILD_DIR/tmp/131.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_cull_face.c" -o "$BUILD_DIR/obj/131.o"
    fi
}

build_unit_132() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_frame.c" -o "$BUILD_DIR/tmp/132.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/132.i" -o "$BUILD_DIR/tmp/132.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/132.o" "$BUILD_DIR/tmp/132.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_frame.c" -o "$BUILD_DIR/tmp/132.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/132.o" "$BUILD_DIR/tmp/132.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_frame.c" -o "$BUILD_DIR/obj/132.o"
    fi
}

build_unit_133() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_end_frame.c" -o "$BUILD_DIR/tmp/133.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/133.i" -o "$BUILD_DIR/tmp/133.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/133.o" "$BUILD_DIR/tmp/133.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_end_frame.c" -o "$BUILD_DIR/tmp/133.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/133.o" "$BUILD_DIR/tmp/133.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_end_frame.c" -o "$BUILD_DIR/obj/133.o"
    fi
}

build_unit_134() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_path.c" -o "$BUILD_DIR/tmp/134.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/134.i" -o "$BUILD_DIR/tmp/134.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/134.o" "$BUILD_DIR/tmp/134.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_path.c" -o "$BUILD_DIR/tmp/134.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/134.o" "$BUILD_DIR/tmp/134.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_path.c" -o "$BUILD_DIR/obj/134.o"
    fi
}

build_unit_135() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_depth_buffer.c" -o "$BUILD_DIR/tmp/135.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/135.i" -o "$BUILD_DIR/tmp/135.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/135.o" "$BUILD_DIR/tmp/135.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_depth_buffer.c" -o "$BUILD_DIR/tmp/135.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/135.o" "$BUILD_DIR/tmp/135.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_depth_buffer.c" -o "$BUILD_DIR/obj/135.o"
    fi
}

build_unit_136() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_depth_func.c" -o "$BUILD_DIR/tmp/136.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/136.i" -o "$BUILD_DIR/tmp/136.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/136.o" "$BUILD_DIR/tmp/136.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_depth_func.c" -o "$BUILD_DIR/tmp/136.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/136.o" "$BUILD_DIR/tmp/136.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_depth_func.c" -o "$BUILD_DIR/obj/136.o"
    fi
}

build_unit_137() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_alpha.c" -o "$BUILD_DIR/tmp/137.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/137.i" -o "$BUILD_DIR/tmp/137.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/137.o" "$BUILD_DIR/tmp/137.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_alpha.c" -o "$BUILD_DIR/tmp/137.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/137.o" "$BUILD_DIR/tmp/137.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_alpha.c" -o "$BUILD_DIR/obj/137.o"
    fi
}

build_unit_138() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_viewport.c" -o "$BUILD_DIR/tmp/138.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/138.i" -o "$BUILD_DIR/tmp/138.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/138.o" "$BUILD_DIR/tmp/138.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_viewport.c" -o "$BUILD_DIR/tmp/138.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/138.o" "$BUILD_DIR/tmp/138.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_viewport.c" -o "$BUILD_DIR/obj/138.o"
    fi
}

build_unit_139() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_accum.c" -o "$BUILD_DIR/tmp/139.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/139.i" -o "$BUILD_DIR/tmp/139.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/139.o" "$BUILD_DIR/tmp/139.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_accum.c" -o "$BUILD_DIR/tmp/139.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/139.o" "$BUILD_DIR/tmp/139.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_accum.c" -o "$BUILD_DIR/obj/139.o"
    fi
}

build_unit_140() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_image.c" -o "$BUILD_DIR/tmp/140.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/140.i" -o "$BUILD_DIR/tmp/140.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/140.o" "$BUILD_DIR/tmp/140.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_image.c" -o "$BUILD_DIR/tmp/140.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/140.o" "$BUILD_DIR/tmp/140.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_image.c" -o "$BUILD_DIR/obj/140.o"
    fi
}

build_unit_141() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_parameter.c" -o "$BUILD_DIR/tmp/141.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/141.i" -o "$BUILD_DIR/tmp/141.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/141.o" "$BUILD_DIR/tmp/141.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_parameter.c" -o "$BUILD_DIR/tmp/141.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/141.o" "$BUILD_DIR/tmp/141.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_parameter.c" -o "$BUILD_DIR/obj/141.o"
    fi
}

build_unit_142() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_region.c" -o "$BUILD_DIR/tmp/142.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/142.i" -o "$BUILD_DIR/tmp/142.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/142.o" "$BUILD_DIR/tmp/142.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_region.c" -o "$BUILD_DIR/tmp/142.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/142.o" "$BUILD_DIR/tmp/142.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_tex_region.c" -o "$BUILD_DIR/obj/142.o"
    fi
}

build_unit_143() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_palette.c" -o "$BUILD_DIR/tmp/143.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/143.i" -o "$BUILD_DIR/tmp/143.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/143.o" "$BUILD_DIR/tmp/143.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_palette.c" -o "$BUILD_DIR/tmp/143.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/143.o" "$BUILD_DIR/tmp/143.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_palette.c" -o "$BUILD_DIR/obj/143.o"
    fi
}

build_unit_144() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_clut_load.c" -o "$BUILD_DIR/tmp/144.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/144.i" -o "$BUILD_DIR/tmp/144.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/144.o" "$BUILD_DIR/tmp/144.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_clut_load.c" -o "$BUILD_DIR/tmp/144.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/144.o" "$BUILD_DIR/tmp/144.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_clut_load.c" -o "$BUILD_DIR/obj/144.o"
    fi
}

build_unit_145() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_write_pixels.c" -o "$BUILD_DIR/tmp/145.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/145.i" -o "$BUILD_DIR/tmp/145.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/145.o" "$BUILD_DIR/tmp/145.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_write_pixels.c" -o "$BUILD_DIR/tmp/145.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/145.o" "$BUILD_DIR/tmp/145.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_write_pixels.c" -o "$BUILD_DIR/obj/145.o"
    fi
}

build_unit_146() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_matrix.c" -o "$BUILD_DIR/tmp/146.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/146.i" -o "$BUILD_DIR/tmp/146.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/146.o" "$BUILD_DIR/tmp/146.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_matrix.c" -o "$BUILD_DIR/tmp/146.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/146.o" "$BUILD_DIR/tmp/146.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_matrix.c" -o "$BUILD_DIR/obj/146.o"
    fi
}

build_unit_147() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_append_packet.c" -o "$BUILD_DIR/tmp/147.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/147.i" -o "$BUILD_DIR/tmp/147.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/147.o" "$BUILD_DIR/tmp/147.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_append_packet.c" -o "$BUILD_DIR/tmp/147.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/147.o" "$BUILD_DIR/tmp/147.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_append_packet.c" -o "$BUILD_DIR/obj/147.o"
    fi
}

build_unit_148() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_allocate_packet.c" -o "$BUILD_DIR/tmp/148.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/148.i" -o "$BUILD_DIR/tmp/148.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/148.o" "$BUILD_DIR/tmp/148.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_allocate_packet.c" -o "$BUILD_DIR/tmp/148.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/148.o" "$BUILD_DIR/tmp/148.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_allocate_packet.c" -o "$BUILD_DIR/obj/148.o"
    fi
}

build_unit_149() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_append_gif.c" -o "$BUILD_DIR/tmp/149.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/149.i" -o "$BUILD_DIR/tmp/149.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/149.o" "$BUILD_DIR/tmp/149.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_append_gif.c" -o "$BUILD_DIR/tmp/149.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/149.o" "$BUILD_DIR/tmp/149.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_append_gif.c" -o "$BUILD_DIR/obj/149.o"
    fi
}

build_unit_150() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_material.c" -o "$BUILD_DIR/tmp/150.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/150.i" -o "$BUILD_DIR/tmp/150.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/150.o" "$BUILD_DIR/tmp/150.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_material.c" -o "$BUILD_DIR/tmp/150.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/150.o" "$BUILD_DIR/tmp/150.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_material.c" -o "$BUILD_DIR/obj/150.o"
    fi
}

build_unit_151() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_material_float.c" -o "$BUILD_DIR/tmp/151.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/151.i" -o "$BUILD_DIR/tmp/151.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/151.o" "$BUILD_DIR/tmp/151.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_material_float.c" -o "$BUILD_DIR/tmp/151.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/151.o" "$BUILD_DIR/tmp/151.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_material_float.c" -o "$BUILD_DIR/obj/151.o"
    fi
}

build_unit_152() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_light.c" -o "$BUILD_DIR/tmp/152.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/152.i" -o "$BUILD_DIR/tmp/152.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/152.o" "$BUILD_DIR/tmp/152.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_light.c" -o "$BUILD_DIR/tmp/152.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/152.o" "$BUILD_DIR/tmp/152.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_light.c" -o "$BUILD_DIR/obj/152.o"
    fi
}

build_unit_153() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_light_model.c" -o "$BUILD_DIR/tmp/153.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/153.i" -o "$BUILD_DIR/tmp/153.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/153.o" "$BUILD_DIR/tmp/153.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_light_model.c" -o "$BUILD_DIR/tmp/153.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/153.o" "$BUILD_DIR/tmp/153.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_light_model.c" -o "$BUILD_DIR/obj/153.o"
    fi
}

build_unit_154() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_transform.c" -o "$BUILD_DIR/tmp/154.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/154.i" -o "$BUILD_DIR/tmp/154.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/154.o" "$BUILD_DIR/tmp/154.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_transform.c" -o "$BUILD_DIR/tmp/154.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/154.o" "$BUILD_DIR/tmp/154.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_transform.c" -o "$BUILD_DIR/obj/154.o"
    fi
}

build_unit_155() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_primitives.c" -o "$BUILD_DIR/tmp/155.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/155.i" -o "$BUILD_DIR/tmp/155.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/155.o" "$BUILD_DIR/tmp/155.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_primitives.c" -o "$BUILD_DIR/tmp/155.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/155.o" "$BUILD_DIR/tmp/155.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_primitives.c" -o "$BUILD_DIR/obj/155.o"
    fi
}

build_unit_156() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_lighting.c" -o "$BUILD_DIR/tmp/156.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/156.i" -o "$BUILD_DIR/tmp/156.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/156.o" "$BUILD_DIR/tmp/156.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_lighting.c" -o "$BUILD_DIR/tmp/156.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/156.o" "$BUILD_DIR/tmp/156.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_lighting.c" -o "$BUILD_DIR/obj/156.o"
    fi
}

build_unit_157() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CPP:-}" ]; then
        run_tool "${EE_CPP}" -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc -E "$ROOT/src/graphics/pgl/pglu_vu0.S" -o "$BUILD_DIR/tmp/157.s"
    else
        run_tool "${EE_CC}" -x assembler-with-cpp -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc -E "$ROOT/src/graphics/pgl/pglu_vu0.S" -o "$BUILD_DIR/tmp/157.s"
    fi
    prep_ee_asm 0 1 "$BUILD_DIR/tmp/157.s" "$BUILD_DIR/tmp/157.s.tmp" && mv "$BUILD_DIR/tmp/157.s.tmp" "$BUILD_DIR/tmp/157.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/157.o" "$BUILD_DIR/tmp/157.s"
}

build_unit_158() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_color.c" -o "$BUILD_DIR/tmp/158.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/158.i" -o "$BUILD_DIR/tmp/158.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/158.o" "$BUILD_DIR/tmp/158.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_color.c" -o "$BUILD_DIR/tmp/158.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/158.o" "$BUILD_DIR/tmp/158.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_color.c" -o "$BUILD_DIR/obj/158.o"
    fi
}

build_unit_159() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_color_pack.c" -o "$BUILD_DIR/tmp/159.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/159.i" -o "$BUILD_DIR/tmp/159.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/159.o" "$BUILD_DIR/tmp/159.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_color_pack.c" -o "$BUILD_DIR/tmp/159.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/159.o" "$BUILD_DIR/tmp/159.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/graphics/pgl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/graphics/pgl/pgl_color_pack.c" -o "$BUILD_DIR/obj/159.o"
    fi
}

build_unit_160() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/allocator.cpp" -o "$BUILD_DIR/tmp/160.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/160.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/160.ii" -o "$BUILD_DIR/tmp/160.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/160.o" "$BUILD_DIR/tmp/160.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/allocator.cpp" -o "$BUILD_DIR/tmp/160.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/160.o" "$BUILD_DIR/tmp/160.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/allocator.cpp" -o "$BUILD_DIR/obj/160.o"
    fi
}

build_unit_161() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/allocator_frames.cpp" -o "$BUILD_DIR/tmp/161.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/161.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/161.ii" -o "$BUILD_DIR/tmp/161.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/161.o" "$BUILD_DIR/tmp/161.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/allocator_frames.cpp" -o "$BUILD_DIR/tmp/161.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/161.o" "$BUILD_DIR/tmp/161.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/allocator_frames.cpp" -o "$BUILD_DIR/obj/161.o"
    fi
}

build_unit_162() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/print_format.cpp" -o "$BUILD_DIR/tmp/162.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/162.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/162.ii" -o "$BUILD_DIR/tmp/162.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/162.o" "$BUILD_DIR/tmp/162.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/print_format.cpp" -o "$BUILD_DIR/tmp/162.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/162.o" "$BUILD_DIR/tmp/162.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/print_format.cpp" -o "$BUILD_DIR/obj/162.o"
    fi
}

build_unit_163() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/sprintf.cpp" -o "$BUILD_DIR/tmp/163.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/163.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G8 "$BUILD_DIR/tmp/163.ii" -o "$BUILD_DIR/tmp/163.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/163.o" "$BUILD_DIR/tmp/163.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/sprintf.cpp" -o "$BUILD_DIR/tmp/163.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/163.o" "$BUILD_DIR/tmp/163.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/sprintf.cpp" -o "$BUILD_DIR/obj/163.o"
    fi
}

build_unit_164() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_AS:-}" ]; then
        run_tool_seeded aUbw41 ../../vsprintf.cxx "${EE_CXX}" -S -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/vsprintf.cpp" -o "$BUILD_DIR/tmp/164.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/164.o" "$BUILD_DIR/tmp/164.s"
    else
        run_tool_seeded aUbw41 ../../vsprintf.cxx "${EE_CXX}" -c -x c++ -O2 -G8 -I"$ROOT/src/system" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/system/vsprintf.cpp" -o "$BUILD_DIR/obj/164.o"
    fi
}

build_unit_165() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libpad" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libpad/libpad.c" -o "$BUILD_DIR/tmp/165.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/165.i" -o "$BUILD_DIR/tmp/165.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/165.o" "$BUILD_DIR/tmp/165.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libpad" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libpad/libpad.c" -o "$BUILD_DIR/tmp/165.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/165.o" "$BUILD_DIR/tmp/165.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libpad" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libpad/libpad.c" -o "$BUILD_DIR/obj/165.o"
    fi
}

build_unit_166() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libcdvd" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libcdvd/cdvd_rpc.c" -o "$BUILD_DIR/tmp/166.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/166.i" -o "$BUILD_DIR/tmp/166.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/166.o" "$BUILD_DIR/tmp/166.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libcdvd" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libcdvd/cdvd_rpc.c" -o "$BUILD_DIR/tmp/166.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/166.o" "$BUILD_DIR/tmp/166.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libcdvd" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libcdvd/cdvd_rpc.c" -o "$BUILD_DIR/obj/166.o"
    fi
}

build_unit_167() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_stream.c" -o "$BUILD_DIR/tmp/167.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/167.i" -o "$BUILD_DIR/tmp/167.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/167.o" "$BUILD_DIR/tmp/167.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_stream.c" -o "$BUILD_DIR/tmp/167.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/167.o" "$BUILD_DIR/tmp/167.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_stream.c" -o "$BUILD_DIR/obj/167.o"
    fi
}

build_unit_168() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_sequence.c" -o "$BUILD_DIR/tmp/168.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/168.i" -o "$BUILD_DIR/tmp/168.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/168.o" "$BUILD_DIR/tmp/168.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_sequence.c" -o "$BUILD_DIR/tmp/168.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/168.o" "$BUILD_DIR/tmp/168.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_sequence.c" -o "$BUILD_DIR/obj/168.o"
    fi
}

build_unit_169() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_dma.c" -o "$BUILD_DIR/tmp/169.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/169.i" -o "$BUILD_DIR/tmp/169.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/169.o" "$BUILD_DIR/tmp/169.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_dma.c" -o "$BUILD_DIR/tmp/169.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/169.o" "$BUILD_DIR/tmp/169.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_dma.c" -o "$BUILD_DIR/obj/169.o"
    fi
}

build_unit_170() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_motion.c" -o "$BUILD_DIR/tmp/170.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/170.i" -o "$BUILD_DIR/tmp/170.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/170.o" "$BUILD_DIR/tmp/170.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_motion.c" -o "$BUILD_DIR/tmp/170.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/170.o" "$BUILD_DIR/tmp/170.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_motion.c" -o "$BUILD_DIR/obj/170.o"
    fi
}

build_unit_171() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libmpeg/mm.s" "$BUILD_DIR/tmp/171.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/171.o" "$BUILD_DIR/tmp/171.s"
}

build_unit_172() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_slice.c" -o "$BUILD_DIR/tmp/172.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/172.i" -o "$BUILD_DIR/tmp/172.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/172.o" "$BUILD_DIR/tmp/172.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_slice.c" -o "$BUILD_DIR/tmp/172.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/172.o" "$BUILD_DIR/tmp/172.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_slice.c" -o "$BUILD_DIR/obj/172.o"
    fi
}

build_unit_173() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_picture.c" -o "$BUILD_DIR/tmp/173.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/173.i" -o "$BUILD_DIR/tmp/173.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/173.o" "$BUILD_DIR/tmp/173.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_picture.c" -o "$BUILD_DIR/tmp/173.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/173.o" "$BUILD_DIR/tmp/173.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libmpeg" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libmpeg/mpeg_picture.c" -o "$BUILD_DIR/obj/173.o"
    fi
}

build_unit_174() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libipu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libipu/libipu.c" -o "$BUILD_DIR/tmp/174.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/174.i" -o "$BUILD_DIR/tmp/174.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/174.o" "$BUILD_DIR/tmp/174.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libipu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libipu/libipu.c" -o "$BUILD_DIR/tmp/174.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/174.o" "$BUILD_DIR/tmp/174.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libipu" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libipu/libipu.c" -o "$BUILD_DIR/obj/174.o"
    fi
}

build_unit_175() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libsdr" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libsdr/sound_rpc.c" -o "$BUILD_DIR/tmp/175.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/175.i" -o "$BUILD_DIR/tmp/175.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/175.o" "$BUILD_DIR/tmp/175.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libsdr" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libsdr/sound_rpc.c" -o "$BUILD_DIR/tmp/175.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/175.o" "$BUILD_DIR/tmp/175.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libsdr" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libsdr/sound_rpc.c" -o "$BUILD_DIR/obj/175.o"
    fi
}

build_unit_176() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libsdr" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libsdr/sound_command.c" -o "$BUILD_DIR/tmp/176.i"
        run_tool "${EE_CC1}" -quiet -O2 -G8 "$BUILD_DIR/tmp/176.i" -o "$BUILD_DIR/tmp/176.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/176.o" "$BUILD_DIR/tmp/176.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libsdr" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libsdr/sound_command.c" -o "$BUILD_DIR/tmp/176.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 8 -o "$BUILD_DIR/obj/176.o" "$BUILD_DIR/tmp/176.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G8 -I"$ROOT/src/sdk/libsdr" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libsdr/sound_command.c" -o "$BUILD_DIR/obj/176.o"
    fi
}

build_unit_177() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_cos.c" -o "$BUILD_DIR/tmp/177.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/177.i" -o "$BUILD_DIR/tmp/177.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/177.o" "$BUILD_DIR/tmp/177.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_cos.c" -o "$BUILD_DIR/tmp/177.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/177.o" "$BUILD_DIR/tmp/177.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_cos.c" -o "$BUILD_DIR/obj/177.o"
    fi
}

build_unit_178() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_sin.c" -o "$BUILD_DIR/tmp/178.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/178.i" -o "$BUILD_DIR/tmp/178.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/178.o" "$BUILD_DIR/tmp/178.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_sin.c" -o "$BUILD_DIR/tmp/178.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/178.o" "$BUILD_DIR/tmp/178.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_sin.c" -o "$BUILD_DIR/obj/178.o"
    fi
}

build_unit_179() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/wf_atan2.c" -o "$BUILD_DIR/tmp/179.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/179.i" -o "$BUILD_DIR/tmp/179.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/179.o" "$BUILD_DIR/tmp/179.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/wf_atan2.c" -o "$BUILD_DIR/tmp/179.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/179.o" "$BUILD_DIR/tmp/179.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/wf_atan2.c" -o "$BUILD_DIR/obj/179.o"
    fi
}

build_unit_180() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/wf_sqrt.c" -o "$BUILD_DIR/tmp/180.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/180.i" -o "$BUILD_DIR/tmp/180.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/180.o" "$BUILD_DIR/tmp/180.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/wf_sqrt.c" -o "$BUILD_DIR/tmp/180.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/180.o" "$BUILD_DIR/tmp/180.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/wf_sqrt.c" -o "$BUILD_DIR/obj/180.o"
    fi
}

build_unit_181() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_atan2.c" -o "$BUILD_DIR/tmp/181.i"
        run_tool "${EE_CC1}" -quiet -fno-builtin -O2 -G0 "$BUILD_DIR/tmp/181.i" -o "$BUILD_DIR/tmp/181.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/181.o" "$BUILD_DIR/tmp/181.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_atan2.c" -o "$BUILD_DIR/tmp/181.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/181.o" "$BUILD_DIR/tmp/181.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_atan2.c" -o "$BUILD_DIR/obj/181.o"
    fi
}

build_unit_182() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_rem_pio2.c" -o "$BUILD_DIR/tmp/182.i"
        run_tool "${EE_CC1}" -quiet -fno-builtin -O2 -G0 "$BUILD_DIR/tmp/182.i" -o "$BUILD_DIR/tmp/182.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/182.o" "$BUILD_DIR/tmp/182.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_rem_pio2.c" -o "$BUILD_DIR/tmp/182.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/182.o" "$BUILD_DIR/tmp/182.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_rem_pio2.c" -o "$BUILD_DIR/obj/182.o"
    fi
}

build_unit_183() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_sqrt.c" -o "$BUILD_DIR/tmp/183.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/183.i" -o "$BUILD_DIR/tmp/183.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/183.o" "$BUILD_DIR/tmp/183.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_sqrt.c" -o "$BUILD_DIR/tmp/183.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/183.o" "$BUILD_DIR/tmp/183.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/ef_sqrt.c" -o "$BUILD_DIR/obj/183.o"
    fi
}

build_unit_184() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/kernels.c" -o "$BUILD_DIR/tmp/184.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/184.i" -o "$BUILD_DIR/tmp/184.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/184.o" "$BUILD_DIR/tmp/184.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/kernels.c" -o "$BUILD_DIR/tmp/184.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/184.o" "$BUILD_DIR/tmp/184.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/kernels.c" -o "$BUILD_DIR/obj/184.o"
    fi
}

build_unit_185() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_matherr.c" -o "$BUILD_DIR/tmp/185.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/185.i" -o "$BUILD_DIR/tmp/185.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/185.o" "$BUILD_DIR/tmp/185.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_matherr.c" -o "$BUILD_DIR/tmp/185.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/185.o" "$BUILD_DIR/tmp/185.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_matherr.c" -o "$BUILD_DIR/obj/185.o"
    fi
}

build_unit_186() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_lib_ver.c" -o "$BUILD_DIR/tmp/186.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/186.i" -o "$BUILD_DIR/tmp/186.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/186.o" "$BUILD_DIR/tmp/186.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_lib_ver.c" -o "$BUILD_DIR/tmp/186.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/186.o" "$BUILD_DIR/tmp/186.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_lib_ver.c" -o "$BUILD_DIR/obj/186.o"
    fi
}

build_unit_187() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_atan.c" -o "$BUILD_DIR/tmp/187.i"
        run_tool "${EE_CC1}" -quiet -fno-builtin -O2 -G0 "$BUILD_DIR/tmp/187.i" -o "$BUILD_DIR/tmp/187.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/187.o" "$BUILD_DIR/tmp/187.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_atan.c" -o "$BUILD_DIR/tmp/187.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/187.o" "$BUILD_DIR/tmp/187.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -fno-builtin -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_atan.c" -o "$BUILD_DIR/obj/187.o"
    fi
}

build_unit_188() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_fabs.c" -o "$BUILD_DIR/tmp/188.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/188.i" -o "$BUILD_DIR/tmp/188.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/188.o" "$BUILD_DIR/tmp/188.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_fabs.c" -o "$BUILD_DIR/tmp/188.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/188.o" "$BUILD_DIR/tmp/188.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_fabs.c" -o "$BUILD_DIR/obj/188.o"
    fi
}

build_unit_189() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_floor.c" -o "$BUILD_DIR/tmp/189.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/189.i" -o "$BUILD_DIR/tmp/189.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/189.o" "$BUILD_DIR/tmp/189.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_floor.c" -o "$BUILD_DIR/tmp/189.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/189.o" "$BUILD_DIR/tmp/189.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_floor.c" -o "$BUILD_DIR/obj/189.o"
    fi
}

build_unit_190() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_isnan.c" -o "$BUILD_DIR/tmp/190.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/190.i" -o "$BUILD_DIR/tmp/190.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/190.o" "$BUILD_DIR/tmp/190.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_isnan.c" -o "$BUILD_DIR/tmp/190.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/190.o" "$BUILD_DIR/tmp/190.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/sf_isnan.c" -o "$BUILD_DIR/obj/190.o"
    fi
}

build_unit_191() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm/common" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/common/sf_scalbn.c" -o "$BUILD_DIR/tmp/191.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/191.i" -o "$BUILD_DIR/tmp/191.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/191.o" "$BUILD_DIR/tmp/191.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm/common" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/common/sf_scalbn.c" -o "$BUILD_DIR/tmp/191.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/191.o" "$BUILD_DIR/tmp/191.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm/common" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/common/sf_scalbn.c" -o "$BUILD_DIR/obj/191.o"
    fi
}

build_unit_192() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm/common" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/common/sf_copysign.c" -o "$BUILD_DIR/tmp/192.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/192.i" -o "$BUILD_DIR/tmp/192.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/192.o" "$BUILD_DIR/tmp/192.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm/common" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/common/sf_copysign.c" -o "$BUILD_DIR/tmp/192.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/192.o" "$BUILD_DIR/tmp/192.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm/common" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/common/sf_copysign.c" -o "$BUILD_DIR/obj/192.o"
    fi
}

build_unit_193() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/__main.c" -o "$BUILD_DIR/tmp/193.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/193.i" -o "$BUILD_DIR/tmp/193.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/193.o" "$BUILD_DIR/tmp/193.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/__main.c" -o "$BUILD_DIR/tmp/193.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/193.o" "$BUILD_DIR/tmp/193.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/__main.c" -o "$BUILD_DIR/obj/193.o"
    fi
}

build_unit_194() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_divdi3.c" -o "$BUILD_DIR/tmp/194.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/194.i" -o "$BUILD_DIR/tmp/194.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/194.o" "$BUILD_DIR/tmp/194.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_divdi3.c" -o "$BUILD_DIR/tmp/194.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/194.o" "$BUILD_DIR/tmp/194.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_divdi3.c" -o "$BUILD_DIR/obj/194.o"
    fi
}

build_unit_195() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -fexceptions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_eh.c" -o "$BUILD_DIR/tmp/195.i"
        run_tool "${EE_CC1}" -quiet -fexceptions -O2 -G0 "$BUILD_DIR/tmp/195.i" -o "$BUILD_DIR/tmp/195.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/195.o" "$BUILD_DIR/tmp/195.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -fexceptions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_eh.c" -o "$BUILD_DIR/tmp/195.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/195.o" "$BUILD_DIR/tmp/195.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -fexceptions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_eh.c" -o "$BUILD_DIR/obj/195.o"
    fi
}

build_unit_196() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_exit.c" -o "$BUILD_DIR/tmp/196.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/196.i" -o "$BUILD_DIR/tmp/196.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/196.o" "$BUILD_DIR/tmp/196.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_exit.c" -o "$BUILD_DIR/tmp/196.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/196.o" "$BUILD_DIR/tmp/196.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_exit.c" -o "$BUILD_DIR/obj/196.o"
    fi
}

build_unit_197() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_muldi3.c" -o "$BUILD_DIR/tmp/197.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/197.i" -o "$BUILD_DIR/tmp/197.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/197.o" "$BUILD_DIR/tmp/197.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_muldi3.c" -o "$BUILD_DIR/tmp/197.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/197.o" "$BUILD_DIR/tmp/197.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_muldi3.c" -o "$BUILD_DIR/obj/197.o"
    fi
}

build_unit_198() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_pure.c" -o "$BUILD_DIR/tmp/198.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/198.i" -o "$BUILD_DIR/tmp/198.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/198.o" "$BUILD_DIR/tmp/198.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_pure.c" -o "$BUILD_DIR/tmp/198.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/198.o" "$BUILD_DIR/tmp/198.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_pure.c" -o "$BUILD_DIR/obj/198.o"
    fi
}

build_unit_199() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/dp-bit.c" -o "$BUILD_DIR/tmp/199.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/199.i" -o "$BUILD_DIR/tmp/199.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/199.o" "$BUILD_DIR/tmp/199.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/dp-bit.c" -o "$BUILD_DIR/tmp/199.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/199.o" "$BUILD_DIR/tmp/199.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/dp-bit.c" -o "$BUILD_DIR/obj/199.o"
    fi
}

build_unit_200() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -O2 -G0 -fkeep-inline-functions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/exception.cc" -o "$BUILD_DIR/tmp/200.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/200.ii"
        run_tool "${EE_CC1PLUS}" -quiet -fkeep-inline-functions -O2 -G0 "$BUILD_DIR/tmp/200.ii" -o "$BUILD_DIR/tmp/200.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/200.o" "$BUILD_DIR/tmp/200.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -O2 -G0 -fkeep-inline-functions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/exception.cc" -o "$BUILD_DIR/tmp/200.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/200.o" "$BUILD_DIR/tmp/200.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -O2 -G0 -fkeep-inline-functions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/exception.cc" -o "$BUILD_DIR/obj/200.o"
    fi
}

build_unit_201() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/fp-bit.c" -o "$BUILD_DIR/tmp/201.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/201.i" -o "$BUILD_DIR/tmp/201.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/201.o" "$BUILD_DIR/tmp/201.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/fp-bit.c" -o "$BUILD_DIR/tmp/201.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/201.o" "$BUILD_DIR/tmp/201.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/fp-bit.c" -o "$BUILD_DIR/obj/201.o"
    fi
}

build_unit_202() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/frame.c" -o "$BUILD_DIR/tmp/202.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/202.i" -o "$BUILD_DIR/tmp/202.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/202.o" "$BUILD_DIR/tmp/202.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/frame.c" -o "$BUILD_DIR/tmp/202.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/202.o" "$BUILD_DIR/tmp/202.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/frame.c" -o "$BUILD_DIR/obj/202.o"
    fi
}

build_unit_203() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/new.cc" -o "$BUILD_DIR/tmp/203.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/203.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G0 "$BUILD_DIR/tmp/203.ii" -o "$BUILD_DIR/tmp/203.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/203.o" "$BUILD_DIR/tmp/203.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/new.cc" -o "$BUILD_DIR/tmp/203.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/203.o" "$BUILD_DIR/tmp/203.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/new.cc" -o "$BUILD_DIR/obj/203.o"
    fi
}

build_unit_204() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/opdel.cc" -o "$BUILD_DIR/tmp/204.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/204.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G0 "$BUILD_DIR/tmp/204.ii" -o "$BUILD_DIR/tmp/204.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/204.o" "$BUILD_DIR/tmp/204.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/opdel.cc" -o "$BUILD_DIR/tmp/204.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/204.o" "$BUILD_DIR/tmp/204.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/opdel.cc" -o "$BUILD_DIR/obj/204.o"
    fi
}

build_unit_205() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/opnew.cc" -o "$BUILD_DIR/tmp/205.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/205.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G0 "$BUILD_DIR/tmp/205.ii" -o "$BUILD_DIR/tmp/205.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/205.o" "$BUILD_DIR/tmp/205.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/opnew.cc" -o "$BUILD_DIR/tmp/205.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/205.o" "$BUILD_DIR/tmp/205.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/opnew.cc" -o "$BUILD_DIR/obj/205.o"
    fi
}

build_unit_206() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -O2 -G0 -fkeep-inline-functions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/tinfo.cc" -o "$BUILD_DIR/tmp/206.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/206.ii"
        run_tool "${EE_CC1PLUS}" -quiet -fkeep-inline-functions -O2 -G0 "$BUILD_DIR/tmp/206.ii" -o "$BUILD_DIR/tmp/206.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/206.o" "$BUILD_DIR/tmp/206.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -O2 -G0 -fkeep-inline-functions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/tinfo.cc" -o "$BUILD_DIR/tmp/206.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/206.o" "$BUILD_DIR/tmp/206.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -O2 -G0 -fkeep-inline-functions -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/tinfo.cc" -o "$BUILD_DIR/obj/206.o"
    fi
}

build_unit_207() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1PLUS:-}" ]; then
        run_tool "${EE_CXX}" -E -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/tinfo2.cc" -o "$BUILD_DIR/tmp/207.ii"
        prep_cxx_ii "$BUILD_DIR/tmp/207.ii"
        run_tool "${EE_CC1PLUS}" -quiet -O2 -G0 "$BUILD_DIR/tmp/207.ii" -o "$BUILD_DIR/tmp/207.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/207.o" "$BUILD_DIR/tmp/207.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CXX}" -S -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/tinfo2.cc" -o "$BUILD_DIR/tmp/207.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/207.o" "$BUILD_DIR/tmp/207.s"
    else
        run_tool "${EE_CXX}" -c -x c++ -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/tinfo2.cc" -o "$BUILD_DIR/obj/207.o"
    fi
}

build_unit_208() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/impure.c" -o "$BUILD_DIR/tmp/208.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/208.i" -o "$BUILD_DIR/tmp/208.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/208.o" "$BUILD_DIR/tmp/208.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/impure.c" -o "$BUILD_DIR/tmp/208.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/208.o" "$BUILD_DIR/tmp/208.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/impure.c" -o "$BUILD_DIR/obj/208.o"
    fi
}

build_unit_209() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/abort.c" -o "$BUILD_DIR/tmp/209.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/209.i" -o "$BUILD_DIR/tmp/209.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/209.o" "$BUILD_DIR/tmp/209.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/abort.c" -o "$BUILD_DIR/tmp/209.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/209.o" "$BUILD_DIR/tmp/209.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/abort.c" -o "$BUILD_DIR/obj/209.o"
    fi
}

build_unit_210() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/errno" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/errno/errno.c" -o "$BUILD_DIR/tmp/210.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/210.i" -o "$BUILD_DIR/tmp/210.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/210.o" "$BUILD_DIR/tmp/210.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/errno" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/errno/errno.c" -o "$BUILD_DIR/tmp/210.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/210.o" "$BUILD_DIR/tmp/210.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/errno" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/errno/errno.c" -o "$BUILD_DIR/obj/210.o"
    fi
}

build_unit_211() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/findfp.c" -o "$BUILD_DIR/tmp/211.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/211.i" -o "$BUILD_DIR/tmp/211.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/211.o" "$BUILD_DIR/tmp/211.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/findfp.c" -o "$BUILD_DIR/tmp/211.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/211.o" "$BUILD_DIR/tmp/211.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/findfp.c" -o "$BUILD_DIR/obj/211.o"
    fi
}

build_unit_212() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fwalk.c" -o "$BUILD_DIR/tmp/212.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/212.i" -o "$BUILD_DIR/tmp/212.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/212.o" "$BUILD_DIR/tmp/212.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fwalk.c" -o "$BUILD_DIR/tmp/212.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/212.o" "$BUILD_DIR/tmp/212.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fwalk.c" -o "$BUILD_DIR/obj/212.o"
    fi
}

build_unit_213() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/malloc.c" -o "$BUILD_DIR/tmp/213.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/213.i" -o "$BUILD_DIR/tmp/213.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/213.o" "$BUILD_DIR/tmp/213.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/malloc.c" -o "$BUILD_DIR/tmp/213.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/213.o" "$BUILD_DIR/tmp/213.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/malloc.c" -o "$BUILD_DIR/obj/213.o"
    fi
}

build_unit_214() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mallocr.c" -o "$BUILD_DIR/tmp/214.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/214.i" -o "$BUILD_DIR/tmp/214.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/214.o" "$BUILD_DIR/tmp/214.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mallocr.c" -o "$BUILD_DIR/tmp/214.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/214.o" "$BUILD_DIR/tmp/214.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mallocr.c" -o "$BUILD_DIR/obj/214.o"
    fi
}

build_unit_215() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/memcpy.s" "$BUILD_DIR/tmp/215.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/215.o" "$BUILD_DIR/tmp/215.s"
}

build_unit_216() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/memset.s" "$BUILD_DIR/tmp/216.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/216.o" "$BUILD_DIR/tmp/216.s"
}

build_unit_217() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mlock.c" -o "$BUILD_DIR/tmp/217.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/217.i" -o "$BUILD_DIR/tmp/217.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/217.o" "$BUILD_DIR/tmp/217.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mlock.c" -o "$BUILD_DIR/tmp/217.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/217.o" "$BUILD_DIR/tmp/217.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mlock.c" -o "$BUILD_DIR/obj/217.o"
    fi
}

build_unit_218() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/printf.c" -o "$BUILD_DIR/tmp/218.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/218.i" -o "$BUILD_DIR/tmp/218.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/218.o" "$BUILD_DIR/tmp/218.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/printf.c" -o "$BUILD_DIR/tmp/218.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/218.o" "$BUILD_DIR/tmp/218.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/printf.c" -o "$BUILD_DIR/obj/218.o"
    fi
}

build_unit_219() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/sbrkr.c" -o "$BUILD_DIR/tmp/219.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/219.i" -o "$BUILD_DIR/tmp/219.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/219.o" "$BUILD_DIR/tmp/219.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/sbrkr.c" -o "$BUILD_DIR/tmp/219.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/219.o" "$BUILD_DIR/tmp/219.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/sbrkr.c" -o "$BUILD_DIR/obj/219.o"
    fi
}

build_unit_220() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/signal" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/signal/signal.c" -o "$BUILD_DIR/tmp/220.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/220.i" -o "$BUILD_DIR/tmp/220.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/220.o" "$BUILD_DIR/tmp/220.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/signal" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/signal/signal.c" -o "$BUILD_DIR/tmp/220.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/220.o" "$BUILD_DIR/tmp/220.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/signal" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/signal/signal.c" -o "$BUILD_DIR/obj/220.o"
    fi
}

build_unit_221() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/signalr.c" -o "$BUILD_DIR/tmp/221.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/221.i" -o "$BUILD_DIR/tmp/221.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/221.o" "$BUILD_DIR/tmp/221.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/signalr.c" -o "$BUILD_DIR/tmp/221.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/221.o" "$BUILD_DIR/tmp/221.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/signalr.c" -o "$BUILD_DIR/obj/221.o"
    fi
}

build_unit_222() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/stdio.c" -o "$BUILD_DIR/tmp/222.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/222.i" -o "$BUILD_DIR/tmp/222.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/222.o" "$BUILD_DIR/tmp/222.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/stdio.c" -o "$BUILD_DIR/tmp/222.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/222.o" "$BUILD_DIR/tmp/222.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/stdio.c" -o "$BUILD_DIR/obj/222.o"
    fi
}

build_unit_223() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/strcmp.s" "$BUILD_DIR/tmp/223.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/223.o" "$BUILD_DIR/tmp/223.s"
}

build_unit_224() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/strcpy.s" "$BUILD_DIR/tmp/224.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/224.o" "$BUILD_DIR/tmp/224.s"
}

build_unit_225() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/strlen.s" "$BUILD_DIR/tmp/225.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/225.o" "$BUILD_DIR/tmp/225.s"
}

build_unit_226() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/vfprintf.c" -o "$BUILD_DIR/tmp/226.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/226.i" -o "$BUILD_DIR/tmp/226.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/226.o" "$BUILD_DIR/tmp/226.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/vfprintf.c" -o "$BUILD_DIR/tmp/226.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/226.o" "$BUILD_DIR/tmp/226.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/vfprintf.c" -o "$BUILD_DIR/obj/226.o"
    fi
}

build_unit_227() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/writer.c" -o "$BUILD_DIR/tmp/227.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/227.i" -o "$BUILD_DIR/tmp/227.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/227.o" "$BUILD_DIR/tmp/227.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/writer.c" -o "$BUILD_DIR/tmp/227.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/227.o" "$BUILD_DIR/tmp/227.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/writer.c" -o "$BUILD_DIR/obj/227.o"
    fi
}

build_unit_228() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/wsetup.c" -o "$BUILD_DIR/tmp/228.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/228.i" -o "$BUILD_DIR/tmp/228.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/228.o" "$BUILD_DIR/tmp/228.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/wsetup.c" -o "$BUILD_DIR/tmp/228.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/228.o" "$BUILD_DIR/tmp/228.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/wsetup.c" -o "$BUILD_DIR/obj/228.o"
    fi
}

build_unit_229() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/closer.c" -o "$BUILD_DIR/tmp/229.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/229.i" -o "$BUILD_DIR/tmp/229.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/229.o" "$BUILD_DIR/tmp/229.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/closer.c" -o "$BUILD_DIR/tmp/229.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/229.o" "$BUILD_DIR/tmp/229.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/closer.c" -o "$BUILD_DIR/obj/229.o"
    fi
}

build_unit_230() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -g -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/dtoa.c" -o "$BUILD_DIR/tmp/230.i"
        run_tool "${EE_CC1}" -quiet -g -O2 -G0 "$BUILD_DIR/tmp/230.i" -o "$BUILD_DIR/tmp/230.s"
        run_tool "${EE_AS}" -EL -O2 -mabi=eabi -g -G 0 -o "$BUILD_DIR/obj/230.o" "$BUILD_DIR/tmp/230.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -g -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/dtoa.c" -o "$BUILD_DIR/tmp/230.s"
        run_tool "${EE_AS}" -EL -O2 -mabi=eabi -g -G 0 -o "$BUILD_DIR/obj/230.o" "$BUILD_DIR/tmp/230.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -g -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/dtoa.c" -o "$BUILD_DIR/obj/230.o"
    fi
}

build_unit_231() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fflush.c" -o "$BUILD_DIR/tmp/231.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/231.i" -o "$BUILD_DIR/tmp/231.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/231.o" "$BUILD_DIR/tmp/231.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fflush.c" -o "$BUILD_DIR/tmp/231.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/231.o" "$BUILD_DIR/tmp/231.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fflush.c" -o "$BUILD_DIR/obj/231.o"
    fi
}

build_unit_232() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/freer.c" -o "$BUILD_DIR/tmp/232.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/232.i" -o "$BUILD_DIR/tmp/232.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/232.o" "$BUILD_DIR/tmp/232.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/freer.c" -o "$BUILD_DIR/tmp/232.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/232.o" "$BUILD_DIR/tmp/232.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/freer.c" -o "$BUILD_DIR/obj/232.o"
    fi
}

build_unit_233() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fvwrite.c" -o "$BUILD_DIR/tmp/233.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/233.i" -o "$BUILD_DIR/tmp/233.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/233.o" "$BUILD_DIR/tmp/233.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fvwrite.c" -o "$BUILD_DIR/tmp/233.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/233.o" "$BUILD_DIR/tmp/233.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/fvwrite.c" -o "$BUILD_DIR/obj/233.o"
    fi
}

build_unit_234() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/locale" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/locale/locale.c" -o "$BUILD_DIR/tmp/234.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/234.i" -o "$BUILD_DIR/tmp/234.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/234.o" "$BUILD_DIR/tmp/234.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/locale" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/locale/locale.c" -o "$BUILD_DIR/tmp/234.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/234.o" "$BUILD_DIR/tmp/234.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/locale" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/locale/locale.c" -o "$BUILD_DIR/obj/234.o"
    fi
}

build_unit_235() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/lseekr.c" -o "$BUILD_DIR/tmp/235.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/235.i" -o "$BUILD_DIR/tmp/235.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/235.o" "$BUILD_DIR/tmp/235.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/lseekr.c" -o "$BUILD_DIR/tmp/235.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/235.o" "$BUILD_DIR/tmp/235.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/lseekr.c" -o "$BUILD_DIR/obj/235.o"
    fi
}

build_unit_236() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/makebuf.c" -o "$BUILD_DIR/tmp/236.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/236.i" -o "$BUILD_DIR/tmp/236.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/236.o" "$BUILD_DIR/tmp/236.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/makebuf.c" -o "$BUILD_DIR/tmp/236.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/236.o" "$BUILD_DIR/tmp/236.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdio" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdio/makebuf.c" -o "$BUILD_DIR/obj/236.o"
    fi
}

build_unit_237() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mbtowc_r.c" -o "$BUILD_DIR/tmp/237.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/237.i" -o "$BUILD_DIR/tmp/237.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/237.o" "$BUILD_DIR/tmp/237.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mbtowc_r.c" -o "$BUILD_DIR/tmp/237.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/237.o" "$BUILD_DIR/tmp/237.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mbtowc_r.c" -o "$BUILD_DIR/obj/237.o"
    fi
}

build_unit_238() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/memchr.s" "$BUILD_DIR/tmp/238.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/238.o" "$BUILD_DIR/tmp/238.s"
}

build_unit_239() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/memmove.s" "$BUILD_DIR/tmp/239.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/239.o" "$BUILD_DIR/tmp/239.s"
}

build_unit_240() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mprec.c" -o "$BUILD_DIR/tmp/240.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/240.i" -o "$BUILD_DIR/tmp/240.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/240.o" "$BUILD_DIR/tmp/240.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mprec.c" -o "$BUILD_DIR/tmp/240.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/240.o" "$BUILD_DIR/tmp/240.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/mprec.c" -o "$BUILD_DIR/obj/240.o"
    fi
}

build_unit_241() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/readr.c" -o "$BUILD_DIR/tmp/241.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/241.i" -o "$BUILD_DIR/tmp/241.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/241.o" "$BUILD_DIR/tmp/241.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/readr.c" -o "$BUILD_DIR/tmp/241.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/241.o" "$BUILD_DIR/tmp/241.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/readr.c" -o "$BUILD_DIR/obj/241.o"
    fi
}

build_unit_242() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_isinf.c" -o "$BUILD_DIR/tmp/242.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/242.i" -o "$BUILD_DIR/tmp/242.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/242.o" "$BUILD_DIR/tmp/242.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_isinf.c" -o "$BUILD_DIR/tmp/242.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/242.o" "$BUILD_DIR/tmp/242.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_isinf.c" -o "$BUILD_DIR/obj/242.o"
    fi
}

build_unit_243() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_isnan.c" -o "$BUILD_DIR/tmp/243.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/243.i" -o "$BUILD_DIR/tmp/243.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/243.o" "$BUILD_DIR/tmp/243.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_isnan.c" -o "$BUILD_DIR/tmp/243.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/243.o" "$BUILD_DIR/tmp/243.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libm" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libm/s_isnan.c" -o "$BUILD_DIR/obj/243.o"
    fi
}

build_unit_244() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -g -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/callocr.c" -o "$BUILD_DIR/tmp/244.i"
        run_tool "${EE_CC1}" -quiet -g -O2 -G0 "$BUILD_DIR/tmp/244.i" -o "$BUILD_DIR/tmp/244.s"
        run_tool "${EE_AS}" -EL -O2 -mabi=eabi -g -G 0 -o "$BUILD_DIR/obj/244.o" "$BUILD_DIR/tmp/244.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -g -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/callocr.c" -o "$BUILD_DIR/tmp/244.s"
        run_tool "${EE_AS}" -EL -O2 -mabi=eabi -g -G 0 -o "$BUILD_DIR/obj/244.o" "$BUILD_DIR/tmp/244.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -g -I"$ROOT/src/lib/libc/stdlib" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/stdlib/callocr.c" -o "$BUILD_DIR/obj/244.o"
    fi
}

build_unit_245() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/fstatr.c" -o "$BUILD_DIR/tmp/245.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/245.i" -o "$BUILD_DIR/tmp/245.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/245.o" "$BUILD_DIR/tmp/245.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/fstatr.c" -o "$BUILD_DIR/tmp/245.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/245.o" "$BUILD_DIR/tmp/245.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libc/reent" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libc/reent/fstatr.c" -o "$BUILD_DIR/obj/245.o"
    fi
}

build_unit_246() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libkernl/klib.s" "$BUILD_DIR/tmp/246.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/246.o" "$BUILD_DIR/tmp/246.s"
}

build_unit_247() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/kernel_runtime.c" -o "$BUILD_DIR/tmp/247.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/247.i" -o "$BUILD_DIR/tmp/247.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/247.o" "$BUILD_DIR/tmp/247.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/kernel_runtime.c" -o "$BUILD_DIR/tmp/247.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/247.o" "$BUILD_DIR/tmp/247.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/kernel_runtime.c" -o "$BUILD_DIR/obj/247.o"
    fi
}

build_unit_248() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/kernel_io.c" -o "$BUILD_DIR/tmp/248.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/248.i" -o "$BUILD_DIR/tmp/248.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/248.o" "$BUILD_DIR/tmp/248.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/kernel_io.c" -o "$BUILD_DIR/tmp/248.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/248.o" "$BUILD_DIR/tmp/248.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/kernel_io.c" -o "$BUILD_DIR/obj/248.o"
    fi
}

build_unit_249() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_command.c" -o "$BUILD_DIR/tmp/249.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/249.i" -o "$BUILD_DIR/tmp/249.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/249.o" "$BUILD_DIR/tmp/249.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_command.c" -o "$BUILD_DIR/tmp/249.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/249.o" "$BUILD_DIR/tmp/249.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_command.c" -o "$BUILD_DIR/obj/249.o"
    fi
}

build_unit_250() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_dispatch.c" -o "$BUILD_DIR/tmp/250.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/250.i" -o "$BUILD_DIR/tmp/250.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/250.o" "$BUILD_DIR/tmp/250.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_dispatch.c" -o "$BUILD_DIR/tmp/250.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/250.o" "$BUILD_DIR/tmp/250.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_dispatch.c" -o "$BUILD_DIR/obj/250.o"
    fi
}

build_unit_251() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libkernl/sif_cache.s" "$BUILD_DIR/tmp/251.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/251.o" "$BUILD_DIR/tmp/251.s"
}

build_unit_252() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_rpc.c" -o "$BUILD_DIR/tmp/252.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/252.i" -o "$BUILD_DIR/tmp/252.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/252.o" "$BUILD_DIR/tmp/252.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_rpc.c" -o "$BUILD_DIR/tmp/252.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/252.o" "$BUILD_DIR/tmp/252.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/sif_rpc.c" -o "$BUILD_DIR/obj/252.o"
    fi
}

build_unit_253() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/file_rpc.c" -o "$BUILD_DIR/tmp/253.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/253.i" -o "$BUILD_DIR/tmp/253.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/253.o" "$BUILD_DIR/tmp/253.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/file_rpc.c" -o "$BUILD_DIR/tmp/253.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/253.o" "$BUILD_DIR/tmp/253.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/sdk/libkernl" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/sdk/libkernl/file_rpc.c" -o "$BUILD_DIR/obj/253.o"
    fi
}

build_unit_254() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_fixunsdfdi.c" -o "$BUILD_DIR/tmp/254.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/254.i" -o "$BUILD_DIR/tmp/254.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/254.o" "$BUILD_DIR/tmp/254.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_fixunsdfdi.c" -o "$BUILD_DIR/tmp/254.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/254.o" "$BUILD_DIR/tmp/254.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_fixunsdfdi.c" -o "$BUILD_DIR/obj/254.o"
    fi
}

build_unit_255() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_floatdidf.c" -o "$BUILD_DIR/tmp/255.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/255.i" -o "$BUILD_DIR/tmp/255.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/255.o" "$BUILD_DIR/tmp/255.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_floatdidf.c" -o "$BUILD_DIR/tmp/255.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/255.o" "$BUILD_DIR/tmp/255.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_floatdidf.c" -o "$BUILD_DIR/obj/255.o"
    fi
}

build_unit_256() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_moddi3.c" -o "$BUILD_DIR/tmp/256.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/256.i" -o "$BUILD_DIR/tmp/256.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/256.o" "$BUILD_DIR/tmp/256.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_moddi3.c" -o "$BUILD_DIR/tmp/256.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/256.o" "$BUILD_DIR/tmp/256.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_moddi3.c" -o "$BUILD_DIR/obj/256.o"
    fi
}

build_unit_257() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_udivdi3.c" -o "$BUILD_DIR/tmp/257.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/257.i" -o "$BUILD_DIR/tmp/257.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/257.o" "$BUILD_DIR/tmp/257.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_udivdi3.c" -o "$BUILD_DIR/tmp/257.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/257.o" "$BUILD_DIR/tmp/257.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_udivdi3.c" -o "$BUILD_DIR/obj/257.o"
    fi
}

build_unit_258() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    if [ -n "${EE_CC1:-}" ]; then
        run_tool "${EE_CC}" -E -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_umoddi3.c" -o "$BUILD_DIR/tmp/258.i"
        run_tool "${EE_CC1}" -quiet -O2 -G0 "$BUILD_DIR/tmp/258.i" -o "$BUILD_DIR/tmp/258.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/258.o" "$BUILD_DIR/tmp/258.s"
    elif [ -n "${EE_AS:-}" ]; then
        run_tool "${EE_CC}" -S -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_umoddi3.c" -o "$BUILD_DIR/tmp/258.s"
        run_tool "${EE_AS}" -EL -mabi=eabi -O2 -G 0 -o "$BUILD_DIR/obj/258.o" "$BUILD_DIR/tmp/258.s"
    else
        run_tool "${EE_CC}" -c -x c -O2 -G8 -O2 -G0 -I"$ROOT/src/lib/libgcc" -I"$ROOT/include" -I"$ROOT/include/app" -I"$ROOT/include/menu" -I"$ROOT/include/race" -I"$ROOT/include/hud" -I"$ROOT/include/physics" -I"$ROOT/include/ai" -I"$ROOT/include/camera" -I"$ROOT/include/sound" -I"$ROOT/include/movie" -I"$ROOT/include/graphics" -I"$ROOT/include/system" -I"$ROOT/include/sdk" -I"$ROOT/src" -I"$BUILD_DIR/generated" $_kit_inc "$ROOT/src/lib/libgcc/_umoddi3.c" -o "$BUILD_DIR/obj/258.o"
    fi
}

build_unit_259() {
    [ -n "$ONLY" ] && [ "$ONLY" != PAPX ] && return 0
    prep_ee_asm 0 1 "$ROOT/src/lib/libc/machine/strncpy.s" "$BUILD_DIR/tmp/259.s"
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/259.o" "$BUILD_DIR/tmp/259.s"
}

extract_assets
build_vu_includes
run_units 260

if [ -z "$ONLY" ] || [ "$ONLY" = PAPX ]; then
cat > "$BUILD_DIR/PAPX.ld" <<'__LINKER_SCRIPT_EOF__'
OUTPUT_FORMAT("elf32-littlemips")
ENTRY(_start)
SECTIONS
{
  .text 0x00200000 : {
    *(.text .text.startup);
  }
  .reginfo : { KEEP(*(.reginfo)) }
  .data ALIGN(128) : {
    *(.data.collect2) *(.data);
    *(.eh_frame);
    *(.ctors);
    *(.dtors);
  }
  .rodata ALIGN(128) : {
    *(.rodata .rodata.*);
  }
  .rdata ALIGN(128) : {
    *(.rdata);
  }
  .gcc_except_table ALIGN(128) : {
    *(.gcc_except_table);
  }
  .lit4 ALIGN(128) : {
    *(.lit4);
  }
  .sdata ALIGN(128) : {
    *(.sdata);
  }
  .sbss ALIGN(128) : {
    *(.sbss) *(.sbss.commons.*) *(.scommon);
  }
  .bss ALIGN(128) : {
    *(.bss) *(.bss.commons.*) *(COMMON);
  }
  _end = ADDR(.bss) + SIZEOF(.bss);
  _fbss = ADDR(.sbss);
  _gp = 0x002ba3f0;
  PROVIDE(_heap_size = 0xffffffff);
  PROVIDE(_stack = 0x01f00000);
  PROVIDE(_stack_size = 0x00100000);
  end = ADDR(.bss) + SIZEOF(.bss);
}
__LINKER_SCRIPT_EOF__
    _kit_archives=
    _p=$(kit_lib LIBGCC.A 0acb1f189484c5340b1dfa63bc0f61dbae69cb1d9b1fd1bcf2a9e6b1224af1c5) || { echo "error: missing kit archive LIBGCC.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBC.A b518f309cfeeada9032e24a1d7903a6b8cf63c8a6283799da92ccabfcef6b527) || { echo "error: missing kit archive LIBC.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBM.A 5f8981d1bfc222699f26b0517f4f6c0d21a47e1b9760e20fdd546e32c990c5ca) || { echo "error: missing kit archive LIBM.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBSTDC__.A 27579052569b015a96de5d2abe92cbdf76ba0aafb9daf06a5f0be5a53a7efa15) || { echo "error: missing kit archive LIBSTDC__.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBKERNL.A 79129dab1b2dd215945463f6a80a838a36376e981a20cae001b450c4df177fb1) || { echo "error: missing kit archive LIBKERNL.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBGRAPH.A a4e68966b2b6454b88027dc2cb076d64c0bfda36e8f6f94cf34c3b750e8f7086) || { echo "error: missing kit archive LIBGRAPH.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBMPEG.A ec02c1a71198098daf048fbb74dd58e62a8627f21e33ec92a742551229bcb0a2) || { echo "error: missing kit archive LIBMPEG.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBIPU.A 4fc71107cc0e556978966e83ecc954ed4a32faadbc3fd97a0808cc5dc14ccbec) || { echo "error: missing kit archive LIBIPU.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBDMA.A e960e9ff2db8448ff797b129539a5444cc00d052117cf2963058e33a28292d96) || { echo "error: missing kit archive LIBDMA.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBVU0.A 2a16ae5e3ef5dcbcc1127277219ac8ca823b1d9fa7d22c8c62b3c08b3f5812c3) || { echo "error: missing kit archive LIBVU0.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBRSPU2.A 4a6b0c24cc7e31849c4937b7bddfc78caf6606ed723e89385f1b937aa64f3da3) || { echo "error: missing kit archive LIBRSPU2.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBDEV.A 36efa5788c1a54b5592db0bf509fd6c6076a124d1f9f3c38acff10973a8767bf) || { echo "error: missing kit archive LIBDEV.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBPKT.A 6f74ef2558cfece7fc38aa394d89f3dcbc902e2bd79f71778d94267eced78804) || { echo "error: missing kit archive LIBPKT.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib LIBPC.A 4feef7ae9021571b637284e75394f76f5e28dbfe515889be991e82ec7acdf771) || { echo "error: missing kit archive LIBPC.A" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libkernl.a 750241265c6efe206f8cbffc17b61cabf7941f60bc0b3fe5c8de10ade3d23af8) || { echo "error: missing kit archive libkernl.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libgraph.a ec996acd4c89db3586e061ca8ac7e22da68a7c420b7870d969a1104bf336a761) || { echo "error: missing kit archive libgraph.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libmpeg.a c270e05882e00abe712ff3a85656f3dc75acece5881223dbf606fd993a612c32) || { echo "error: missing kit archive libmpeg.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libipu.a d827d72969100e8ab8bad047df5ea74132a6540c423f4569c52af77b754b3e5a) || { echo "error: missing kit archive libipu.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libcdvd.a f41e326401244ac4175054672ffd62fb59c60150e6f3604e9e3d2530cf14c55f) || { echo "error: missing kit archive libcdvd.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libpad.a c1a4e9d78139dc0e3ec1fc49f5aed72a4d033fa030b43b4387c92897a5d729c3) || { echo "error: missing kit archive libpad.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libsdr.a 019ea5f17030f11fa561b0ec0e23ac0f20ead37dec617fe85f4accf70cc4cb81) || { echo "error: missing kit archive libsdr.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib librspu2.a 16745e3dc0eb945aac557a6b01add0c6bd4932a6877ef5412264a3015b302b49) || { echo "error: missing kit archive librspu2.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libdma.a 5543566528909753a7c67b0283b20d500125b4796b5763752d9e177948c78d90) || { echo "error: missing kit archive libdma.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libvu0.a eface3a3350c6b779a4f1ee49f9a8cdcd44a93287dd8c169502d284129e894ca) || { echo "error: missing kit archive libvu0.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libdev.a a9bd2910f1baf4197f7d4c41330ebb8bed551d618b8a6d11df018570fb687ace) || { echo "error: missing kit archive libdev.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libpkt.a 4f9575bda077d29603d261a071f871eb61c0621fdc9acd1c54e4247978b7b2d2) || { echo "error: missing kit archive libpkt.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _p=$(kit_lib libpc.a 4325fbcd21a1b4ea3d50663b3a024650035542b8ef527df99fbde51a166ba8aa) || { echo "error: missing kit archive libpc.a" >&2; exit 1; }; _kit_archives="$_kit_archives $_p"
    _kit_link_0=$(kit_lib LIBGCC.A 0acb1f189484c5340b1dfa63bc0f61dbae69cb1d9b1fd1bcf2a9e6b1224af1c5) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBGCC.A >&2; exit 1; }
    _kit_link_1=$(kit_lib LIBC.A b518f309cfeeada9032e24a1d7903a6b8cf63c8a6283799da92ccabfcef6b527) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBC.A >&2; exit 1; }
    _kit_link_2=$(kit_lib LIBM.A 5f8981d1bfc222699f26b0517f4f6c0d21a47e1b9760e20fdd546e32c990c5ca) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBM.A >&2; exit 1; }
    _kit_link_3=$(kit_lib LIBSTDC__.A 27579052569b015a96de5d2abe92cbdf76ba0aafb9daf06a5f0be5a53a7efa15) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBSTDC__.A >&2; exit 1; }
    _kit_link_4=$(kit_lib LIBKERNL.A 79129dab1b2dd215945463f6a80a838a36376e981a20cae001b450c4df177fb1) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBKERNL.A >&2; exit 1; }
    _kit_link_5=$(kit_lib LIBGRAPH.A a4e68966b2b6454b88027dc2cb076d64c0bfda36e8f6f94cf34c3b750e8f7086) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBGRAPH.A >&2; exit 1; }
    _kit_link_6=$(kit_lib LIBMPEG.A ec02c1a71198098daf048fbb74dd58e62a8627f21e33ec92a742551229bcb0a2) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBMPEG.A >&2; exit 1; }
    _kit_link_7=$(kit_lib LIBIPU.A 4fc71107cc0e556978966e83ecc954ed4a32faadbc3fd97a0808cc5dc14ccbec) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBIPU.A >&2; exit 1; }
    _kit_link_8=$(kit_lib LIBDMA.A e960e9ff2db8448ff797b129539a5444cc00d052117cf2963058e33a28292d96) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBDMA.A >&2; exit 1; }
    _kit_link_9=$(kit_lib LIBVU0.A 2a16ae5e3ef5dcbcc1127277219ac8ca823b1d9fa7d22c8c62b3c08b3f5812c3) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBVU0.A >&2; exit 1; }
    _kit_link_10=$(kit_lib LIBRSPU2.A 4a6b0c24cc7e31849c4937b7bddfc78caf6606ed723e89385f1b937aa64f3da3) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBRSPU2.A >&2; exit 1; }
    _kit_link_11=$(kit_lib LIBDEV.A 36efa5788c1a54b5592db0bf509fd6c6076a124d1f9f3c38acff10973a8767bf) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBDEV.A >&2; exit 1; }
    _kit_link_12=$(kit_lib LIBPKT.A 6f74ef2558cfece7fc38aa394d89f3dcbc902e2bd79f71778d94267eced78804) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBPKT.A >&2; exit 1; }
    _kit_link_13=$(kit_lib LIBPC.A 4feef7ae9021571b637284e75394f76f5e28dbfe515889be991e82ec7acdf771) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' LIBPC.A >&2; exit 1; }
    _kit_link_14=$(kit_lib libkernl.a 750241265c6efe206f8cbffc17b61cabf7941f60bc0b3fe5c8de10ade3d23af8) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libkernl.a >&2; exit 1; }
    _kit_link_15=$(kit_lib libgraph.a ec996acd4c89db3586e061ca8ac7e22da68a7c420b7870d969a1104bf336a761) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libgraph.a >&2; exit 1; }
    _kit_link_16=$(kit_lib libmpeg.a c270e05882e00abe712ff3a85656f3dc75acece5881223dbf606fd993a612c32) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libmpeg.a >&2; exit 1; }
    _kit_link_17=$(kit_lib libipu.a d827d72969100e8ab8bad047df5ea74132a6540c423f4569c52af77b754b3e5a) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libipu.a >&2; exit 1; }
    _kit_link_18=$(kit_lib libcdvd.a f41e326401244ac4175054672ffd62fb59c60150e6f3604e9e3d2530cf14c55f) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libcdvd.a >&2; exit 1; }
    _kit_link_19=$(kit_lib libpad.a c1a4e9d78139dc0e3ec1fc49f5aed72a4d033fa030b43b4387c92897a5d729c3) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libpad.a >&2; exit 1; }
    _kit_link_20=$(kit_lib libsdr.a 019ea5f17030f11fa561b0ec0e23ac0f20ead37dec617fe85f4accf70cc4cb81) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libsdr.a >&2; exit 1; }
    _kit_link_21=$(kit_lib librspu2.a 16745e3dc0eb945aac557a6b01add0c6bd4932a6877ef5412264a3015b302b49) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' librspu2.a >&2; exit 1; }
    _kit_link_22=$(kit_lib libdma.a 5543566528909753a7c67b0283b20d500125b4796b5763752d9e177948c78d90) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libdma.a >&2; exit 1; }
    _kit_link_23=$(kit_lib libvu0.a eface3a3350c6b779a4f1ee49f9a8cdcd44a93287dd8c169502d284129e894ca) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libvu0.a >&2; exit 1; }
    _kit_link_24=$(kit_lib libdev.a a9bd2910f1baf4197f7d4c41330ebb8bed551d618b8a6d11df018570fb687ace) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libdev.a >&2; exit 1; }
    _kit_link_25=$(kit_lib libpkt.a 4f9575bda077d29603d261a071f871eb61c0621fdc9acd1c54e4247978b7b2d2) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libpkt.a >&2; exit 1; }
    _kit_link_26=$(kit_lib libpc.a 4325fbcd21a1b4ea3d50663b3a024650035542b8ef527df99fbde51a166ba8aa) || { printf '%s\n' 'error: required SDK link input missing or wrong digest:' libpc.a >&2; exit 1; }
    _ld_bin=$(resolve_tool "${EE_LD}")
    cat > "$BUILD_DIR/tmp/commons_PAPX.list" <<'__COMMONS_ORDER_EOF__'
__ti17ControlDevicePort
__ti10GameObject
__ti11displayMpeg
__tiQ29gt2k_menu6Object
__ti11RaceDisplay
__ti12RaceEntryCar
__ti13RaceEntryBase
__ti9RacePause
__ti10CameraBase
__ti7Control
__ti14_UnitArenaBase
__ti16MaterialCallback
__tiQ26pdistd9Allocator
__tiQ26pdistd21PrintFormatTargetBase
__ti9exception
__ti9type_info
errno
__tit9UnitArena1Ui64
__ti12OpeningImage
__tiQ29gt2k_menu7TopMenu
__tiQ29gt2k_menut5Image1i1
__tiQ29gt2k_menut9Rectangle1i1
__tiQ29gt2k_menut10Transitive1i2
__tiQ29gt2k_menu6TexEnd
__tiQ29gt2k_menu8TexBegin
__tiQ29gt2k_menut5Image1i2
__tiQ29gt2k_menu14TaikenSequence
__tiQ29gt2k_menut10Transitive1i1
__tiQ29gt2k_menu9RulerMpeg
__tiQ29gt2k_menu9RulerUnit
__tiQ29gt2k_menu15SelectColorUnit
__tiQ29gt2k_menu5Model
__tiQ29gt2k_menu9MpegImage
__tiQ29gt2k_menu9SideRuler
__tiQ29gt2k_menu9PeakLight
__tiQ29gt2k_menu9CameraMan
__tiQ29gt2k_menu5Timer
__tiQ29gt2k_menu6Blur2D
__tiQ29gt2k_menu8Drawable
__tiQ29gt2k_menu10ObjectRoot
__ti8RaceBase
__ti9RaceInput
__ti15RacePS2Festival
__ti20RacePS2FestivalEntry
__ti19DynamicEnvmapCamera
__ti16AutomobileCamera
__ti12CourseCamera
__ti14RaceCameraBase
__ti14CameraSwitcher
__ti13MenuCarCamera
__ti16SimpleCameraBase
__tiQ219ControlManagerClass6PSPort
__ti24CarModelMaterialCallback
__ti16displayMpegPath3
__ti16displayMpegPath2
gPglContext
gPglDisplay
__tiQ235_GLOBAL_$N$.._.._vsprintf.cxxaUbw4111PrintTarget
__ti13bad_exception
__ti9bad_alloc
__ti10bad_typeid
__ti8bad_cast
__ti16__user_type_info
__ti14__si_type_info
__ti17__class_type_info
__ti16__func_type_info
__ti16__attr_type_info
__ti16__ptmf_type_info
__ti17__array_type_info
__ti19__pointer_type_info
__ti16__ptmd_type_info
__ti19__builtin_type_info
__COMMONS_ORDER_EOF__
    emit_commons_asm explicit "$BUILD_DIR/tmp/commons_PAPX.list" 1 8 "$BUILD_DIR/tmp/commons_PAPX.s" "$_ld_bin" obj/1.o obj/0.o obj/2.o obj/3.o obj/4.o obj/5.o obj/6.o obj/7.o obj/8.o obj/9.o obj/10.o obj/11.o obj/12.o obj/13.o obj/14.o obj/15.o obj/16.o obj/17.o obj/18.o obj/19.o obj/20.o obj/21.o obj/22.o obj/23.o obj/24.o obj/25.o obj/26.o obj/27.o obj/28.o obj/29.o obj/30.o obj/31.o obj/32.o obj/33.o obj/34.o obj/35.o obj/36.o obj/37.o obj/38.o obj/39.o obj/40.o obj/41.o obj/42.o obj/43.o obj/44.o obj/45.o obj/46.o obj/47.o obj/48.o obj/49.o obj/50.o obj/51.o obj/52.o obj/53.o obj/54.o obj/55.o obj/56.o obj/57.o obj/58.o obj/59.o obj/60.o obj/61.o obj/62.o obj/63.o obj/64.o obj/65.o obj/66.o obj/67.o obj/68.o obj/69.o obj/70.o obj/71.o obj/72.o obj/73.o obj/74.o obj/75.o obj/76.o obj/77.o obj/78.o obj/79.o obj/80.o obj/81.o obj/82.o obj/83.o obj/84.o obj/85.o obj/86.o obj/87.o obj/88.o obj/89.o obj/90.o obj/91.o obj/92.o obj/93.o obj/94.o obj/95.o obj/96.o obj/97.o obj/98.o obj/99.o obj/100.o obj/101.o obj/102.o obj/103.o obj/104.o obj/105.o obj/106.o obj/107.o obj/108.o obj/109.o obj/110.o obj/111.o obj/112.o obj/113.o obj/114.o obj/115.o obj/116.o obj/117.o obj/118.o obj/119.o obj/120.o obj/121.o obj/122.o obj/123.o obj/124.o obj/125.o obj/126.o obj/127.o obj/128.o obj/129.o obj/130.o obj/131.o obj/132.o obj/133.o obj/134.o obj/135.o obj/136.o obj/137.o obj/138.o obj/139.o obj/140.o obj/141.o obj/142.o obj/143.o obj/144.o obj/145.o obj/146.o obj/147.o obj/148.o obj/149.o obj/150.o obj/151.o obj/152.o obj/153.o obj/154.o obj/155.o obj/156.o obj/157.o obj/158.o obj/159.o obj/160.o obj/161.o obj/162.o obj/163.o obj/164.o obj/165.o obj/166.o obj/167.o obj/168.o obj/169.o obj/170.o obj/171.o obj/172.o obj/173.o obj/174.o obj/175.o obj/176.o obj/177.o obj/178.o obj/179.o obj/180.o obj/181.o obj/182.o obj/183.o obj/184.o obj/185.o obj/186.o obj/187.o obj/188.o obj/189.o obj/190.o obj/191.o obj/192.o obj/193.o obj/194.o obj/195.o obj/196.o obj/197.o obj/198.o obj/199.o obj/200.o obj/201.o obj/202.o obj/203.o obj/204.o obj/205.o obj/206.o obj/207.o obj/208.o obj/209.o obj/210.o obj/211.o obj/212.o obj/213.o obj/214.o obj/215.o obj/216.o obj/217.o obj/218.o obj/219.o obj/220.o obj/221.o obj/222.o obj/223.o obj/224.o obj/225.o obj/226.o obj/227.o obj/228.o obj/229.o obj/230.o obj/231.o obj/232.o obj/233.o obj/234.o obj/235.o obj/236.o obj/237.o obj/238.o obj/239.o obj/240.o obj/241.o obj/242.o obj/243.o obj/244.o obj/245.o obj/246.o obj/247.o obj/248.o obj/249.o obj/250.o obj/251.o obj/252.o obj/253.o obj/254.o obj/255.o obj/256.o obj/257.o obj/258.o obj/259.o $_kit_archives
    run_tool "${EE_AS}" -EL -mabi=eabi -o "$BUILD_DIR/obj/commons_PAPX.o" "$BUILD_DIR/tmp/commons_PAPX.s"
    (cd "$BUILD_DIR" && run_tool "$_ld_bin" -G 8 -T "PAPX.ld" -o "out/PAPX.elf" obj/1.o obj/0.o obj/2.o obj/3.o obj/4.o obj/5.o obj/6.o obj/7.o obj/8.o obj/9.o obj/10.o obj/11.o obj/12.o obj/13.o obj/14.o obj/15.o obj/16.o obj/17.o obj/18.o obj/19.o obj/20.o obj/21.o obj/22.o obj/23.o obj/24.o obj/25.o obj/26.o obj/27.o obj/28.o obj/29.o obj/30.o obj/31.o obj/32.o obj/33.o obj/34.o obj/35.o obj/36.o obj/37.o obj/38.o obj/39.o obj/40.o obj/41.o obj/42.o obj/43.o obj/44.o obj/45.o obj/46.o obj/47.o obj/48.o obj/49.o obj/50.o obj/51.o obj/52.o obj/53.o obj/54.o obj/55.o obj/56.o obj/57.o obj/58.o obj/59.o obj/60.o obj/61.o obj/62.o obj/63.o obj/64.o obj/65.o obj/66.o obj/67.o obj/68.o obj/69.o obj/70.o obj/71.o obj/72.o obj/73.o obj/74.o obj/75.o obj/76.o obj/77.o obj/78.o obj/79.o obj/80.o obj/81.o obj/82.o obj/83.o obj/84.o obj/85.o obj/86.o obj/87.o obj/88.o obj/89.o obj/90.o obj/91.o obj/92.o obj/93.o obj/94.o obj/95.o obj/96.o obj/97.o obj/98.o obj/99.o obj/100.o obj/101.o obj/102.o obj/103.o obj/104.o obj/105.o obj/106.o obj/107.o obj/108.o obj/109.o obj/110.o obj/111.o obj/112.o obj/113.o obj/114.o obj/115.o obj/116.o obj/117.o obj/118.o obj/119.o obj/120.o obj/121.o obj/122.o obj/123.o obj/124.o obj/125.o obj/126.o obj/127.o obj/128.o obj/129.o obj/130.o obj/131.o obj/132.o obj/133.o obj/134.o obj/135.o obj/136.o obj/137.o obj/138.o obj/139.o obj/140.o obj/141.o obj/142.o obj/143.o obj/144.o obj/145.o obj/146.o obj/147.o obj/148.o obj/149.o obj/150.o obj/151.o obj/152.o obj/153.o obj/154.o obj/155.o obj/156.o obj/157.o obj/158.o obj/159.o obj/160.o obj/161.o obj/162.o obj/163.o obj/164.o obj/165.o obj/166.o obj/167.o obj/168.o obj/169.o obj/170.o obj/171.o obj/172.o obj/173.o obj/174.o obj/175.o obj/176.o obj/177.o obj/178.o obj/179.o obj/180.o obj/181.o obj/182.o obj/183.o obj/184.o obj/185.o obj/186.o obj/187.o obj/188.o obj/189.o obj/190.o obj/191.o obj/192.o obj/193.o obj/194.o obj/195.o obj/196.o obj/197.o obj/198.o obj/199.o obj/200.o obj/201.o obj/202.o obj/203.o obj/204.o obj/205.o obj/206.o obj/207.o obj/208.o obj/209.o obj/210.o obj/211.o obj/212.o obj/213.o obj/214.o obj/215.o obj/216.o obj/217.o obj/218.o obj/219.o obj/220.o obj/221.o obj/222.o obj/223.o obj/224.o obj/225.o obj/226.o obj/227.o obj/228.o obj/229.o obj/230.o obj/231.o obj/232.o obj/233.o obj/234.o obj/235.o obj/236.o obj/237.o obj/238.o obj/239.o obj/240.o obj/241.o obj/242.o obj/243.o obj/244.o obj/245.o obj/246.o obj/247.o obj/248.o obj/249.o obj/250.o obj/251.o obj/252.o obj/253.o obj/254.o obj/255.o obj/256.o obj/257.o obj/258.o obj/259.o obj/commons_PAPX.o --start-group "${_kit_link_0}" "${_kit_link_1}" "${_kit_link_2}" "${_kit_link_3}" "${_kit_link_4}" "${_kit_link_5}" "${_kit_link_6}" "${_kit_link_7}" "${_kit_link_8}" "${_kit_link_9}" "${_kit_link_10}" "${_kit_link_11}" "${_kit_link_12}" "${_kit_link_13}" "${_kit_link_14}" "${_kit_link_15}" "${_kit_link_16}" "${_kit_link_17}" "${_kit_link_18}" "${_kit_link_19}" "${_kit_link_20}" "${_kit_link_21}" "${_kit_link_22}" "${_kit_link_23}" "${_kit_link_24}" "${_kit_link_25}" "${_kit_link_26}" --end-group)
    mkdir -p "$(dirname "$BUILD_DIR/out/PAPX_902.03")"
    cp "$BUILD_DIR/out/PAPX.elf" "$BUILD_DIR/out/PAPX_902.03"
    if [ -n "${EE_STRIP:-}" ]; then run_tool "$EE_STRIP" "$BUILD_DIR/out/PAPX_902.03" || exit 1; fi
    _got=$(sha256sum "$BUILD_DIR/out/PAPX_902.03" | awk '{print $1}'); [ "$_got" = c9d86b21f27bb9d3fe6ccec4d75c41a7b4300c6163a66116ec24c64aabbc4949 ] || { echo "error: PAPX SHA-256 $_got != c9d86b21f27bb9d3fe6ccec4d75c41a7b4300c6163a66116ec24c64aabbc4949" >&2; exit 1; }
fi
echo 'build.sh: verified all selected outputs'
