# all658.sh list(>542 states) list540(empty 9) log : every first-part state worth 641 or more, second part taken as at most 540 at empty 9 and 15 unless listed
set -e
export OMP_STACKSIZE=64M
awk '$2==9||$2==15' $1 > tmp/l9.txt; python3 union.py tmp/l9.txt $2 > tmp/L9.txt
awk '$2!=9&&$2!=15' $1 | cat - tmp/L9.txt > tmp/Lall.txt; wc -l tmp/l9.txt tmp/L9.txt tmp/Lall.txt
FULLBLANK="9 15" CRIT=tmp/crit3.txt LISTB=tmp/Lall.txt LISTORDER="3 4 5 6 21 28 35 42" LISTMIN=543 HARDMIN=641 tmp/join 7 "" "0 1 2 7 14" w7a.txt tmp/7a "3 4 5 6 21 28 35 42" w7.txt none 658 0 tmp/left3.txt > $3 2>&1; tail -1 $3
