#!/bin/bash
# Pruebas propias en la PC, sin ningun archivo de juego: cada programa corre con .NET y traducido a PowerPC (qemu-ppc), y tiene que dar lo mismo.
R=$(cd "$(dirname "$0")/../.." && pwd); S=$R/sal/pruebas; mkdir -p "$S"; cd "$R/traductor"; P=$R/sal/propio; mal=0
corre() { FALTAN=1 timeout 100 qemu-ppc "$R/sal/trad" "$P/Nucleo.dll" "$P/DolphinDotNet.Core.dll" "$P/MonoGame.Framework.dll" "$@"; }
for t in b c l; do
  bash pc/cs.sh "$S/$t.dll" pruebas/$t.cs > "$S/$t.log" 2>&1 || { echo "NO COMPILA $t"; mal=1; continue; }; dotnet "$S/$t.dll" > "$S/$t.net" 2>&1
  for a in 0 1; do if [ $a = 1 ]; then export APRETAR=1; else unset APRETAR; fi; corre "$S/$t.dll" > "$S/$t.$a" 2>&1; if cmp -s <(grep -v '^#' "$S/$t.net") <(grep -v '^#' "$S/$t.$a"); then echo "BIEN $t recolector-apretado=$a"; else echo "DISTINTO $t $a"; mal=1; fi; done
done; unset APRETAR
bash pc/cs.sh "$S/programa.dll" pruebas/cambios/programa.cs > /dev/null 2>&1; EXTRA="-t:library -nowarn:0626,0436" bash pc/cs.sh "$S/Cambios.dll" cambios/Base.cs pruebas/cambios/cambios.cs > /dev/null 2>&1
INFORME=1 corre "$S/Cambios.dll" "$S/programa.dll" 2>&1 | grep -v '^ *dll\|cambio\|^FALTA\|^traduc\|^reflexion\|^codigo\|^gasto\|^correr\|^mapas' | diff - pruebas/cambios/esperado.txt && echo "BIEN reemplazos" || mal=1
exit $mal
