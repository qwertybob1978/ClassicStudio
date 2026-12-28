#!/bin/bash
# Builds Panels for the Amiga (Kickstart 1.3 and later) in WSL.   build.sh <output-folder>
# CPU=68000 (default, runs everywhere) or CPU=68020. Objects are cached in the output folder.
# PANELSPP=1 adds the C++ examples of platforms/panelspp to the Start menu (needs m68k-amigaos-g++).
# CPPSHELL=1 builds the desktop shell from its C++ classes (platforms/panelspp/shell) in place of dwm_shell.c.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="$1"; CPU="${CPU:-68000}"
PREFIX="${AMIGA_GCC_PREFIX:-$HOME/amiga/opt}"; export PATH="$PREFIX/bin:$PATH"
DESKTOP="$HERE/../../dos/desktop"
LVGL="$HERE/../../dos/runtime/third_party/lvgl-v8.3"
OBJ="$OUT/obj-$CPU"; mkdir -p "$OBJ"
CRT13="-mcrt=nix13"
# Arrays: the project's folder, and so these paths, may hold spaces.
BASE=(-Os -msoft-float "-m$CPU" -fomit-frame-pointer -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -DLV_BIG_ENDIAN_SYSTEM=1 "-I$HERE" "-I$DESKTOP" "-I$LVGL" "-I$LVGL/src")
objs=()
compile() { # source object flags...
  if [ ! -f "$2" ] || [ "$1" -nt "$2" ] || [ "$DESKTOP/lv_conf.h" -nt "$2" ] || [ "$HERE/lv_conf.h" -nt "$2" ]; then m68k-amigaos-gcc "${BASE[@]}" "${@:3}" -w -c "$1" -o "$2"; fi
}
for dir in core draw hal misc font widgets extra; do
  while IFS= read -r f; do
    case "$f" in *lv_font_montserrat*|*lv_font_dejavu*|*lv_font_simsun*|*lv_font_unscii_16*) continue;; esac
    o="$OBJ/$(echo "${f#$LVGL/src/}" | tr '/' '_').o"
    compile "$f" "$o" "$CRT13" &
    objs+=("$o")
    while [ "$(jobs -r | wc -l)" -ge 8 ]; do sleep 0.05; done
  done < <(find "$LVGL/src/$dir" -name '*.c' | sort)
done
wait
# The shared desktop, seen through the DOS words of compat/.
SHARED=("-I$HERE" "-I$HERE/compat" "-I$HERE/../../dos/runtime" "-I$HERE/../runtime" -include "$HERE/compat/panels_compat.h")
SHELL_C="$DESKTOP/dwm_shell.c"; if [ "${CPPSHELL:-0}" = 1 ]; then SHELL_C=""; rm -f "$OBJ/dwm_shell.c.o"; fi
for f in $SHELL_C "$DESKTOP"/dwm_{color,cursor,icon,icon_data,lvgl,support}.c "$DESKTOP"/apps/app_{taskman,control,clock,calc}.c "$HERE"/apps_table.c "$HERE"/panels_rtos.c; do
  o="$OBJ/$(basename "$f").o"; compile "$f" "$o" "${SHARED[@]}" "$CRT13"; objs+=("$o")
done
# Tracker and Tune Deck: the DOS desktop's windows and music engine, the DOS tracker's sequencer and song loader, and a
# Paula driver. The project's own copy of the sequencer is used when it has one (PLAYERS).
PLAYERS="${PLAYERS:-$HERE/../../../src/ClassicMacIde.Core/Sound/Players}"
MUSIC="$DESKTOP/music"
for f in "$DESKTOP"/apps/app_{tracker,deck}.c "$MUSIC"/{dwm_music,dwm_music_ui,song_data}.c "$PLAYERS"/{dosplayer,dossongs}.c; do
  o="$OBJ/$(basename "$f").o"; compile "$f" "$o" "${SHARED[@]}" "-I$MUSIC" "-I$PLAYERS" "$CRT13"; objs+=("$o")
done
o="$OBJ/music_paula.c.o"; compile "$HERE/music_paula.c" "$o" "-I$HERE" "-I$PLAYERS" "-I$MUSIC" -include "$HERE/compat/panels_compat.h" -idirafter "$HERE/compat" -noixemul; objs+=("$o")
# The machine side reads the 3.x headers (for the AGA screen calls); the program still starts on Kickstart 1.3.
MACHINE=("-I$HERE" "-I$DESKTOP" "-I$HERE/../../dos/runtime" "-I$HERE/../runtime" -idirafter "$HERE/compat" -include "$HERE/compat/panels_compat.h")
for f in "$HERE/panels_amiga.c" "$HERE/../runtime/c2p.c"; do
  o="$OBJ/$(basename "$f").o"; compile "$f" "$o" "${MACHINE[@]}" -noixemul; objs+=("$o")
done
# C++: PanelsPP's programs and the C++ shell.
PP="$HERE/../../panelspp"
CXX=(-Os -msoft-float "-m$CPU" -fomit-frame-pointer -std=gnu++98 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fpermissive
     -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -DLV_BIG_ENDIAN_SYSTEM=1 -DSS_FIXED -mcrt=nix13)
CXX+=("-I$PP/include" "-I$DESKTOP" "-I$PP/dos" "-I$MUSIC" "-I$PLAYERS" "-I$LVGL" "-I$LVGL/src" "${SHARED[@]}")
compilexx() { # source object flags...
  if [ ! -f "$2" ] || [ "$1" -nt "$2" ] || [ -n "$(find "$PP" -name '*.hpp' -newer "$2")" ]; then
    m68k-amigaos-g++ "${CXX[@]}" "${@:3}" -w -c "$1" -o "$2"
  fi
}
if [ "${CPPSHELL:-0}" = 1 ]; then
  for f in "$PP"/shell/*.cpp; do
    o="$OBJ/shell_$(basename "$f").o"; compilexx "$f" "$o"; objs+=("$o")
  done
else
  rm -f "$OBJ"/shell_*.o
fi
if [ "${PANELSPP:-0}" = 1 ]; then
  for f in "$PP"/src/*.cpp "$PP"/dos/*.cpp; do
    o="$OBJ/pp_$(basename "$f").o"; compilexx "$f" "$o"; objs+=("$o")
  done
  for program in stopwatch:stopwatch temperature:temperature calculator:calculator clock:clock tasks:tasks mixer:mixer \
                 taskman:taskman deck:deck sheet:spreadsheet; do
    id="${program%%:*}"; folder="$PP/examples/${program#*:}"
    for f in "$folder"/*.cpp; do
      o="$OBJ/pp_${id}_$(basename "$f").o"; compilexx "$f" "$o" "-I$folder" "-DPP_ENTRY=app_pp_${id}_main"; objs+=("$o")
    done
  done
  o="$OBJ/pp_engine.o"; compile "$PP/examples/spreadsheet/engine.c" "$o" -DSS_FIXED -mcrt=nix13; objs+=("$o")
  o="$OBJ/pp_pure.o"; compile "$HERE/../../cpp/common/pure_virtual.c" "$o" -mcrt=nix13; objs+=("$o")
  # The table of programs, with the C++ ones.
  o="$OBJ/apps_table.c.o"; rm -f "$o"; compile "$HERE/apps_table.c" "$o" "${SHARED[@]}" -DPANELS_PP -mcrt=nix13
else
  rm -f "$OBJ"/pp_*.o
  o="$OBJ/apps_table.c.o"; rm -f "$o"; compile "$HERE/apps_table.c" "$o" "${SHARED[@]}" "$CRT13"
fi

# Software floating point: a bare boot disk has none of Workbench's math libraries.
m68k-amigaos-gcc -mcrt=nix13 -msoft-float -m$CPU -o "$OUT/Panels" "${objs[@]}"
ls -l "$OUT/Panels"
