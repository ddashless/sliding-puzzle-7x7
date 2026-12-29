# diff542.sh : clears the states that the rerun of the 542 step lists but the first list did not have.
# Input tmp/add542.txt (those states, empty cell not at 9 or 15). Each round treats only what the round before left.
export OMP_STACKSIZE=256M
f=tmp/add542.txt; r=0
for b in "20 60 20" "100 100 40" "1000 120 100" "3000 150 100" "10000 200 100"; do
  r=$((r+1)); echo "== round $r, beam $b"
  CHAINS=c7b.txt BEAM="$b" LEFT="$f 1" tmp/walk6 7 "0 1 2 7 14" "3 4 5 6 21" logs/7c_A.log tmp/7b "28 35 42" w7.txt tmp/7c 542 6 tmp/o542.$r
  awk '$1>542' tmp/o542.$r > tmp/add542.$r; wc -l < tmp/add542.$r; f=tmp/add542.$r; [ -s $f ] || break
done
echo "DONE, left $(wc -l < $f)"
# The last three states were then searched once more with BEAM="30000 300 200". One was solved within 542. The other two were added to the list at 543.
