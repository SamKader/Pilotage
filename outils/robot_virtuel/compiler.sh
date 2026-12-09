#!/bin/sh
# Compile le robot virtuel. A lancer depuis un terminal MSYS2 UCRT64 (Windows)
# ou un terminal Linux, dans le dossier outils/robot_virtuel.
set -e
cd "$(dirname "$0")"

SOURCES="robot_virtuel.cpp ../../src/coeur/crc16.cpp ../../src/coeur/trame.cpp ../../src/coeur/mixeur.cpp ../../src/coeur/coeur.cpp"

case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) LIBS="-lws2_32" ;;
  *) LIBS="" ;;
esac

g++ -std=c++11 -Wall -O2 -I../../src $SOURCES -o robot_virtuel $LIBS
echo "OK : ./robot_virtuel"
