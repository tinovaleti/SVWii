#!/bin/bash
# Compila el traductor para probarlo en la PC con qemu-ppc.
R=$(cd "$(dirname "$0")/../.." && pwd); cd "$R/traductor"; mkdir -p ../sal/pc; ln -sfn ../sal/pc sal; NA=$R/nativo
C="powerpc-linux-gnu-gcc -O1 -g -mcpu=750 -fno-pie -fno-pic -fno-stack-protector -Wall -Wno-misleading-indentation -Wno-parentheses -Wno-format-overflow -Wno-unused-function -Wno-builtin-declaration-mismatch -I$NA/include -I$NA/include/ryu"
for f in md gen mundo nats rt reflejo llamar contenido jugador cambios doblar programa zona; do [ -z "$(find source/$f.c source/*.h source/*.inc -newer sal/$f.o 2>&1)" ] || $C -c source/$f.c -o sal/$f.o & done
$C -c pc/main.c -o sal/main.o &
[ sal/monton.o -nt "$NA/source/managed_runtime.c" -a sal/monton.o -nt source/monton.py ] || { python3 source/monton.py "$NA/source/managed_runtime.c" sal/monton.c && $C -w -c sal/monton.c -o sal/monton.o; } &
for f in text numeric bcl timing reflection async_runtime storage network network_posix contiguous_write file_optimize xna_wii xna_audio; do [ -f sal/$f.o ] || $C -w -c "$NA/source/$f.c" -o sal/$f.o & done
wait; powerpc-linux-gnu-gcc -static -no-pie -Wl,--unresolved-symbols=ignore-all sal/{main,md,gen,mundo,nats,rt,reflejo,llamar,contenido,jugador,cambios,doblar,programa,zona,monton,reflection,async_runtime,text,numeric,bcl,timing,storage,network,network_posix,contiguous_write,file_optimize,xna_wii,xna_audio}.o -lm -o ../sal/trad; rm sal
