#!/bin/bash
# Dentro de devkitpro/devkitppc: compila libogc2 y libfat una vez (quedan en sal/ogc) y despues el programa.
set -e; export PATH=$DEVKITPRO/tools/bin:$DEVKITPPC/bin:$PATH; git config --global --add safe.directory '*'
if [ ! -d /r/sal/ogc ]; then
  cd /r/sal/libogc2; make -j4 wii > /r/sal/libogc2.log 2>&1; make install >> /r/sal/libogc2.log 2>&1
  cd /r/sal/libfat; make include/libfatversion.h > /r/sal/libfat.log; make -C libogc2 PLATFORM=wii BUILD=wii_release >> /r/sal/libfat.log 2>&1
  cp include/fat.h include/libfatversion.h $DEVKITPRO/libogc2/wii/include/; cp libogc2/wii/lib/libfat.a $DEVKITPRO/libogc2/wii/lib/; cp -r $DEVKITPRO/libogc2 /r/sal/ogc
fi
[ -d $DEVKITPRO/libogc2 ] || cp -r /r/sal/ogc $DEVKITPRO/libogc2
bash /r/traductor/wii/juego/armar.sh; VARIOS=1 bash /r/traductor/wii/juego/armar.sh
