#!/bin/sh
# Compila el programa de la Wii. Lo llama ../../../compilar.sh dentro de la imagen devkitpro/devkitppc.
# VARIOS=1: el programa de a varios (pantalla dividida y entrar por IP a la partida de una PC).
# WIIMOTE=1: lector propio. WIIMOTE=0: solo controles de GameCube. WIIMOTE=wiiuse: el de libogc2, para comparar; no repartir. FALTAN: 1 deja el informe de simbolos sin resolver.
set -e; R=$(cd "$(dirname "$0")/../../.." && pwd); O=$R/sal/wii-${WIIMOTE:-1}${VARIOS:+-varios}; mkdir -p "$O"; P=$DEVKITPPC/bin/powerpc-eabi; G=$DEVKITPRO/libogc2/wii
M=
case "${WIIMOTE:-1}" in
  1) D=; L=-lbte; M=svwii_wiimote ;;
  0) D=-DSVWII_SIN_WIIMOTE; L= ;;
  wiiuse) D=-DSVWII_WIIUSE; L="-lwiiuse -lbte" ;;
  *) echo "WIIMOTE tiene que ser 1, 0 o wiiuse"; exit 1 ;;
esac
[ -z "$VARIOS" ] || D="$D -DVARIOS"
C="$P-gcc -std=gnu11 -w -Os -ffunction-sections -fdata-sections -DDND_COMPACT -DGEKKO -D__wii__ -DHW_RVL -mrvl -mcpu=750 -meabi -mhard-float -DDND_GAMECUBE_STORAGE -DDND_NO_AUTONETWORK $D -I$R/nativo/include -I$R/nativo/include/ryu -I$G/include"
cd "$R/traductor"; rm -f "$O"/*.o
{ for f in md gen mundo nats rt reflejo llamar contenido jugador cambios doblar programa zona; do echo "-O2 -c source/$f.c -o $O/$f.o"; done
  for f in instalar contenido sonido memoria; do echo "-O2 -ffp-contract=off -Dmalloc=ins_malloc -Dfree=ins_free -Dcalloc=ins_calloc -Drealloc=ins_realloc -c wii/juego/instalar/$f.c -o $O/ins_$f.o"; done
  echo "-c wii/trampas.c -o $O/trampas.o"; echo "-c wii/juego/main.c -o $O/principal.o"; echo "-c $R/sal/monton.c -o $O/monton.o"
  [ -z "$VARIOS" ] || { echo "-c wii/juego/red.c -o $O/red.o"; echo "-c $R/nativo/source/network_gamecube_backend.c -o $O/red_placa.o"; }
  for f in text numeric bcl timing reflection async_runtime storage wii_storage network contiguous_write file_optimize xna_wii xna_audio wii_screen $M; do echo "-c $R/nativo/source/$f.c -o $O/$f.o"; done
} | xargs -P 4 -I{} sh -c "$C {}"
$P-gcc -mrvl -mcpu=750 -meabi -mhard-float -Wl,--gc-sections,--wrap=exit,--wrap=__lwp_thread_closeall${VARIOS:+,--wrap=dnd_np_write,--wrap=dnd_np_read},--warn-unresolved-symbols,-Map,"$O/mapa.txt" -o "$O/svwii.elf" "$O"/*.o -L$G/lib -Wl,--start-group $L -lfat -liso9660 -laesnd -logc -lm -Wl,--end-group 2>"$O/faltan.txt" || { tail -20 "$O/faltan.txt"; exit 1; }
"$DEVKITPRO/tools/bin/elf2dol" "$O/svwii.elf" "$O/boot.dol"; ls -la "$O/boot.dol"
