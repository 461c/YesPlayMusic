#!/bin/sh
set -eu
cd "$(dirname "$0")"
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections test.c -o test
./test
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections network-test.c -o network-test
./network-test
if command -v node >/dev/null 2>&1; then node service-test.cjs; fi
python3 build.py
objdump -p YesPlayMusic-Next-x64.exe | grep -q 'Windows GUI'
nm -u main.obj | awk '{print $2}' | sort > needs
objdump -p YesPlayMusic-Next-x64.exe | awk '/<none>/{print $4}' | sort > got
diff needs got
rm -f needs got
sha256sum YesPlayMusic-Next-x64.exe
