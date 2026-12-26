#!/bin/bash
# cs.sh SALIDA.dll fuente.cs...: compila una prueba contra .NET comun.
o=$1; shift; R=$(ls -d /usr/lib/dotnet/packs/Microsoft.NETCore.App.Ref/*/ref/net8.0 | tail -1); dotnet "$(ls -d /usr/lib/dotnet/sdk/*/Roslyn/bincore/csc.dll | tail -1)" -nologo -noconfig -unsafe -o+ -debug- -langversion:latest -nowarn:1591,1701,0649,0169,0414,8632,0219,0168,0162 $(ls $R/*.dll | sed 's/^/-r:/') -out:"$o" "$@" $EXTRA && echo '{"runtimeOptions":{"tfm":"net8.0","framework":{"name":"Microsoft.NETCore.App","version":"8.0.0"}}}' > "${o%.dll}.runtimeconfig.json"
