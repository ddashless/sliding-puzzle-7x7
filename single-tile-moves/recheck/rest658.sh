# rest658.sh list outprefix : first-part states worth 641 to 656
export OMP_STACKSIZE=64M
CRIT=tmp/crit658.txt LISTB=$1 LISTORDER="3 4 5 6 21 28 35 42" LISTMIN=543 HARDMIN=641 HARDMAX=656 tmp/join 7 "" "0 1 2 7 14" w7a.txt tmp/7a "3 4 5 6 21 28 35 42" w7.txt none 658 0 tmp/left658b.txt > logs/$2.log 2>&1; tail -1 logs/$2.log
