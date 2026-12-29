# final658.sh : second-part step at 542 with the final walk.cpp, then the 7x7 join at 658 with the final list
g++ -O3 -march=native -fopenmp walk.cpp -o tmp/walk6; g++ -O3 -march=native -fopenmp -DKK=20000 join.cpp -o tmp/joinF
export OMP_STACKSIZE=256M
CHAINS=c7b.txt EXTRA=ex1.txt tmp/walk6 7 "0 1 2 7 14" "3 4 5 6 21" logs/7c_A.log tmp/7b "28 35 42" w7.txt tmp/7c 542 6 tmp/L542new2.txt > logs/walk7-542-final.log 2>&1
# states listed there, not in the first list (L658-final2.txt.gz without the two states that this run added), empty cell not at 9 or 15 (columns after the value): tmp/add542.txt
zcat L658-final2.txt.gz | grep -vx -e '543 33 43 21 45 42 6 48 13 5' -e '543 21 43 35 28 42 6 5 48 13' | cut -d' ' -f2- > tmp/old.k
awk 'NR==FNR{a[$0]=1;next}{k=$0;sub(/^[0-9]+ /,"",k);if(!(k in a)&&$2!=9&&$2!=15)print}' tmp/old.k tmp/L542new2.txt > tmp/add542.txt
bash diff542.sh > logs/walk7-542-diff.log 2>&1
gzip -dc L658-final2.txt.gz > tmp/Lfin2.txt
FULLBLANK="9 15" LISTB=tmp/Lfin2.txt LISTORDER="3 4 5 6 21 28 35 42" LISTMIN=543 HARDMIN=641 tmp/joinF 7 "" "0 1 2 7 14" w7a.txt tmp/7a "3 4 5 6 21 28 35 42" w7.txt none 658 0 tmp/leftF.txt > logs/join7-658-final.log 2>&1
