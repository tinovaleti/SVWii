#!/bin/bash
# Compila las DLL propias en sal/propio (un jugador) y sal/propio-varios (de a varios: con red y otros reemplazos). NS: carpeta con las referencias de netstandard2.0 (paquete NETStandard.Library 2.0.3).
set -e; R=$(cd "$(dirname "$0")/../.." && pwd); S=$R/sal/propio; mkdir -p "$S" "$S-varios"; NS=${NS:-$R/sal/netstandard/build/netstandard2.0/ref}
CSC="dotnet $(ls -d /usr/lib/dotnet/sdk/*/Roslyn/bincore/csc.dll "${DOTNET_ROOT:-/usr/share/dotnet}"/sdk/*/Roslyn/bincore/csc.dll 2>/dev/null | tail -1) -nologo -noconfig -nostdlib -unsafe -o+ -debug- -deterministic -t:library -langversion:latest -warn:0"
REF=$(ls -d /usr/lib/dotnet/packs/Microsoft.NETCore.App.Ref/*/ref/net8.0 "${DOTNET_ROOT:-/usr/share/dotnet}"/packs/Microsoft.NETCore.App.Ref/*/ref/net8.0 2>/dev/null | tail -1); N=$(ls "$REF"/*.dll | sed 's/^/-r:/')
cd "$R/traductor/nucleo"; python3 gen_nucleo.py; $CSC -out:"$S/Nucleo.dll" Nucleo.cs
cd "$R"; $CSC -nullable:enable -define:TRADUCTOR -out:"$S/DolphinDotNet.Core.dll" $(ls "$NS"/*.dll | sed 's/^/-r:/') -recurse:"biblioteca/DolphinDotNet.Core/*.cs"
$CSC -nullable:enable -define:TRADUCTOR,VARIOS -out:"$S-varios/DolphinDotNet.Core.dll" $(ls "$NS"/*.dll | sed 's/^/-r:/') -recurse:"biblioteca/DolphinDotNet.Core/*.cs"
$CSC -nullable:disable -define:TRADUCTOR -nowarn:0433 -out:"$S/MonoGame.Framework.dll" $N -r:"$S/DolphinDotNet.Core.dll" biblioteca/xna/*.cs
$CSC -out:"$S/Cambios.dll" $N -r:"$S/MonoGame.Framework.dll" traductor/cambios/Base.cs traductor/cambios/Juego.cs traductor/cambios/Uno.cs
$CSC -out:"$S-varios/Cambios.dll" $N -r:"$S/MonoGame.Framework.dll" -r:"$S-varios/DolphinDotNet.Core.dll" traductor/cambios/Base.cs traductor/cambios/Juego.cs traductor/cambios/Dos.cs
cp "$S/Nucleo.dll" "$S/MonoGame.Framework.dll" "$S-varios/"
ls -la "$S"/*.dll "$S-varios"/*.dll
