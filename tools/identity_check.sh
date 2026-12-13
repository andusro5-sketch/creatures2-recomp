#!/bin/bash
# Recompiler identity check: runs scripted and random situations (title, high scores and credits, the first stage
# with several random players, long games with unlimited lives, game over, the game's own pause and giving up,
# parts ended with -skip) twice -- pure 6502 emulation and recompiled C -- and compares the whole 64K RAM
# afterwards. Every line must say "0 diff".
#   usage: tools/identity_check.sh path/to/creatures2-headless path/to/creatures2_tape.bin [jobs]
# With MODE=cov it instead collects coverage (.cov) and executed-code images (.img) for tools/recomp.py.
H=${1:?creatures2-headless}; T=${2:?creatures2_tape.bin}; J=${3:-2}; D=${OUT:-identity_out}; mkdir -p "$D"
S="$D/start.txt"; printf '0 -\n400 C\n410 -\n700 C\n710 -\n1000 C\n1010 -\n' > "$S"   # title, "stage 1", "get ready": fire
P="$D/pause.txt"; printf '0 -\n400 C\n410 -\n700 C\n710 -\n1000 C\n1010 -\n1400 R\n1600 -\n1700 P\n1710 -\n1900 P\n1910 -\n2000 RP\n2010 R\n2100 -\n2200 R\n2300 P\n2310 -\n2400 Q\n2410 -\n' > "$P"
list() {
  echo "title|8000|"
  for s in 1 2 3 4 5 6; do echo "stage1_$s|9000|-i $S -r $s"; done
  for s in 7 8; do echo "stage1_lives_$s|20000|-i $S -r $s -lives"; done
  echo "gameover|12000|-i $S -p 1100:B29A=00 -r 9"
  echo "pause|3000|-i $P"
  echo "skip_1|12000|-i $S -r 5 -lives -skip 1500"     # parts ended with -skip (see docs/ARCHITECTURE.md)
  echo "skip_2|12000|-i $S -r 7 -lives -skip 2200"
}
run() {
  IFS='|' read n f a <<< "$1"
  if [ "$MODE" = cov ]; then "$H" "$T" $f $a -noport -cov "$D/$n.cov" -cimg "$D/$n.img" > "$D/$n.log" 2>&1
  else "$H" "$T" $f $a -noport -dumpram "$D/$n.ref" >/dev/null 2>&1; "$H" "$T" $f $a -dumpram "$D/$n.rc" > "$D/$n.rlog" 2>&1
       echo "$n: $(cmp -l "$D/$n.ref" "$D/$n.rc" | wc -l) diff, $(grep -o '[0-9.]*% of' "$D/$n.rlog") native"; fi
}
export -f run; export H T D MODE
list | xargs -P "$J" -I{} bash -c 'run "{}"' | sort
