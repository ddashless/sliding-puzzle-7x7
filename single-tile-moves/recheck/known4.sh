# known4.sh "A tiles" "B tiles" "chain" even targets... : the joining program against exact values on the 4x4
A="$1"; B="$2"; CH="$3"; E=$4; shift 4; T=tmp/t4; J=${J:-tmp/walk6}
python3 - "$A $B" $E > $T/w.txt <<'P'
import sys
s=set(map(int,sys.argv[1].split()));e=int(sys.argv[2])
for c in range(16):
    if c not in s: print("W",c,e-(c//4+c%4)%2)
P
rm -f tmp/c/t4*
tmp/stage2b 4 "" "$A $B" $T/w.txt $T/truth 9999 byte > $T/truth.log; grep -E "MAX|REACH" $T/truth.log
tmp/stage2 4 "$A" "$B" $T/w.txt $T/b ${BMIN:-0} > $T/b.log
tmp/stage2 4 "" "$A" $T/b.log $T/a 0 > $T/a.log; grep MAX $T/a.log
python3 chain.py 4 "" $T/w.txt t4 $T/ch.txt "$CH"
for t in "$@"; do for bm in "" ${BM:+"$BM"}; do
 if [ -n "$bm" ]; then export BEAM="$bm"; else unset BEAM; fi
 CHAINS=$T/ch.txt $J 4 "" "$A" $T/b.log $T/a "$B" $T/w.txt $T/b $t 2 $T/left.txt 2>&1 | tail -1 | cut -c1-400
 python3 known4.py "$A $B" $t
done; done
