#!/bin/bash
# Compila desde el ultimo commit, en una carpeta nueva, y arma en sal/ el zip para repartir: programas, guia, licencias y el codigo fuente exacto.
# uso: bash paquete/armar-zip.sh 0.2-prueba1
set -e; V=${1:?falta la version}; R=$(cd "$(dirname "$0")/.." && pwd); cd "$R"
[ -z "$(git status --porcelain)" ] || { echo "Hay cambios sin guardar en git."; exit 1; }
C=$(git rev-parse HEAD); N=SVWii-$V; T=$(mktemp -d); mkdir -p sal
git archive --prefix=SVWii/ HEAD | tar -x -C "$T"; (cd "$T/SVWii"; WIIMOTE=1 ./compilar.sh); O=$T/SVWii/sal
mkdir "$T/$N"; cp -r "$O/svwii-sd/." "$T/$N/"; git archive --format=zip --prefix=SVWii/ -o "$T/$N/codigo-fuente.zip" HEAD
cat > "$T/$N/FUENTES.txt" <<F
SVWii $V - programa no oficial, con licencia GPL-2.0 (ver LICENSE).

El codigo fuente completo y exacto de estos programas esta en codigo-fuente.zip, en esta misma carpeta.
Commit: $C
Se compila con ./compilar.sh, que baja estas dependencias:
  libogc2  https://github.com/extremscorner/libogc2  $(git -C "$O/libogc2" rev-parse HEAD)
  libfat   https://github.com/extremscorner/libfat  $(git -C "$O/libfat" rev-parse HEAD)
  devkitPPC, imagen de Docker  $(docker image inspect devkitpro/devkitppc --format '{{index .RepoDigests 0}}')

Si repartis este zip, repartilo entero: la licencia pide que el codigo fuente y los avisos vayan con los programas.
No agregues la carpeta svwii que se crea en la tarjeta: contiene el juego.
F
rm -f "sal/$N.zip"; (cd "$T"; zip -qr -X "$R/sal/$N.zip" "$N"); sha256sum "sal/$N.zip"; echo "Compilado en $T"
