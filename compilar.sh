#!/bin/bash
# Arma en sal/ las bibliotecas, el traductor y la carpeta para la SD. Hace falta: Linux, docker, .NET SDK 8, python3, git, curl, unzip.
# uso: ./compilar.sh          con Wiimote
#      WIIMOTE=0 ./compilar.sh       solo controles de GameCube
#      WIIMOTE=wiiuse ./compilar.sh  con el lector de libogc2, para comparar; no se puede repartir (ver LICENCIAS.md)
set -e; R=$(cd "$(dirname "$0")" && pwd); cd "$R"; mkdir -p sal; export WIIMOTE=${WIIMOTE:-1}
LIBOGC2=${LIBOGC2:-dfcb7e4}; LIBFAT=${LIBFAT:-b81830c}
if [ ! -d sal/netstandard ]; then curl -sSfL -o sal/ns.nupkg https://api.nuget.org/v3-flatcontainer/netstandard.library/2.0.3/netstandard.library.2.0.3.nupkg; unzip -qo sal/ns.nupkg -d sal/netstandard; fi
bash traductor/nucleo/biblioteca.sh
python3 traductor/source/monton.py nativo/source/managed_runtime.c sal/monton.c
for r in libogc2 libfat; do v=$LIBOGC2; [ $r = libogc2 ] || v=$LIBFAT; [ -d sal/$r ] || { git clone -q https://github.com/extremscorner/$r sal/$r; git -C sal/$r checkout -q $v; }; done
docker run --rm -e WIIMOTE -v "$R":/r devkitpro/devkitppc bash /r/traductor/wii/juego/en-docker.sh
case $WIIMOTE in 1) S=sal/svwii-sd ;; 0) S=sal/svwii-sd-gamecube ;; *) S=sal/svwii-sd-$WIIMOTE-no-repartir ;; esac; rm -rf "$S"; mkdir -p $S/apps
for v in "" -varios; do A=$S/apps/svwii$v; mkdir -p $A/propio; cp sal/wii-$WIIMOTE$v/boot.dol $A/; cp paquete/meta$v.xml $A/meta.xml; cp sal/propio$v/*.dll $A/propio/; done
cp LICENSE LICENCIAS.md CREDITOS.md INSTALAR.md INSTALL.md $S/; cp -r licencias $S/
echo "Listo: $S"
