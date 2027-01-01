#!/bin/bash
# Builds tests/host.cpp into the folder given, with the sanitizers on.
set -e
cd "$(dirname "$0")/.."
ids=(); T="$1"; mkdir -p "$T/br" "$T/data"
F="-w -O1 -Ithird_party/bearssl/inc -Ithird_party/bearssl/src -DBR_USE_URANDOM=0 -DBR_USE_UNIX_TIME=0 -DBR_USE_GETENTROPY=0 -DBR_LE_UNALIGNED=0 -DBR_BE_UNALIGNED=0"
for f in third_party/bearssl/src/{int,hash,kdf,mac,codec,symcipher,ec,rand}/*.c; do clang $F -c "$f" -o "$T/br/$(basename "$f" .c).o" & done; wait
mkdir -p "$T/op"; O=third_party/opus
for f in $(find $O -name '*.c') src/speech.c; do echo "$f"; done | xargs -P 8 -I{} sh -c 'clang -w -O1 -g -include src/opus-port.h -I'$O'/include -I'$O'/celt -I'$O'/silk -I'$O'/silk/fixed -fsanitize=address -c "$1" -o "$2/op/$(echo "$1" | tr / -).o"' _ {} "$T"
clang++ -std=c++17 -O1 -g -Wall -fsanitize=address,undefined tests/speech.cpp "$T"/op/*.o -o "$T/speech"; "$T/speech" "$T/data/voice" > "$T/speech.out"
mkdir -p "$T/fa"
for f in third_party/faad2/*.c src/music.c; do clang -w -O1 -g -include src/music-port.h -Ithird_party/faad2 -fsanitize=address -c "$f" -o "$T/fa/$(basename "$f" .c).o" & done; wait
ffmpeg -v error -y -f lavfi -i "aevalsrc=0.2441*sin(2*PI*440*t)|0.2441*sin(2*PI*1000*t):s=44100:d=3" -c:a aac -b:a 256k -f adts "$T/tone.aac"
clang++ -std=c++17 -O1 -g -Wall -fsanitize=address,undefined tests/music.cpp "$T"/fa/*.o -o "$T/music"; "$T/music" "$T/tone.aac" "$T/data/music" > "$T/music.out"
clang $F -g -fsanitize=address,undefined -c src/crypto.c -o "$T/crypto.o"
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined -Itests/fake tests/host.cpp "$T/crypto.o" "$T"/br/*.o "$T"/op/*.o "$T"/fa/*.o -o "$T/host" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/receiver.cpp "$T/crypto.o" "$T"/br/*.o "$T"/op/*.o "$T"/fa/*.o -o "$T/receiver" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/decoder.cpp -o "$T/decoder" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/voice.cpp -o "$T/voice" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/plane.cpp -o "$T/plane" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/quiet.cpp -o "$T/quiet" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/title.cpp -o "$T/title" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/under.cpp -o "$T/under" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/route.cpp -o "$T/route" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/wheel.cpp -o "$T/wheel" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/bluetooth.cpp -o "$T/bluetooth" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/fourth.cpp -o "$T/fourth" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/choice.cpp -o "$T/choice" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/home.cpp -o "$T/home" & ids+=($!)
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -Itests/fake tests/names.cpp -o "$T/names" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/boot.cpp -o "$T/boot" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -fsanitize=address,undefined tests/dns.cpp -o "$T/dns" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined -Itests/fake tests/cluster.cpp -o "$T/cluster" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined -Itests/fake tests/night.cpp -o "$T/night" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -fsanitize=address,undefined tests/full.cpp -o "$T/full" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined -Itests/fake tests/live.cpp -o "$T/live" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -Wno-unused-const-variable -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/lever.cpp -o "$T/lever" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -Wno-unused-const-variable -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/questions.cpp -o "$T/questions" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -Wno-unused-const-variable -fsanitize=address,undefined -fno-sanitize=function -Itests/fake tests/watch.cpp -o "$T/watch" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -fsanitize=address,undefined tests/thumb.cpp -o "$T/thumb" & ids+=($!)
clang++ -std=c++17 -O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined -Itests/fake tests/guidance.cpp -o "$T/guidance" & ids+=($!)
for i in "${ids[@]}"; do wait "$i"; done
