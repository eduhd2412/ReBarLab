#!/bin/sh
# Compila el banco de pruebas (simulador de firmware UEFI con la topologia PCI real de la placa de prueba)
# con gcc (ASan + UBSan) y con clang -O2, y lo ejecuta con las dos formas de numerar los BAR.
# Necesita: gcc, clang, Linux. Sale con error si falla alguna comprobacion.
set -e
cd "$(dirname "$0")"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
gcc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer \
    -Wno-unused-function -o "$OUT/h_gcc" harness.c > "$OUT/gcc.txt" 2>&1 || { cat "$OUT/gcc.txt"; exit 1; }
clang -O2 -Wno-unused-function -o "$OUT/h_clang" harness.c > "$OUT/clang.txt" 2>&1 || { cat "$OUT/clang.txt"; exit 1; }
for h in h_gcc h_clang; do
  for m in phys logical; do
    echo "== $h, numeracion de BAR: $m"
    ASAN_OPTIONS=detect_leaks=0 "$OUT/$h" "$OUT/run_$h$m" "$m" | tail -n 2
  done
done
echo "Todas las configuraciones pasaron."
