# 7x7 at 658. Needs the tables of 7a, 7b, 7c, 7f4/7r4 and the list L542c.txt.
export OMP_STACKSIZE=64M
# 1. the only nine first-part states worth 657 or 658 can all end with the empty cell at 9 (or its mirror 15): list every second-part state above 540 there
ONLYBLANK=9 CHAINS=c7b.txt EXTRA=ex1.txt tmp/join 7 "0 1 2 7 14" "3 4 5 6 21" logs/7c_A.log tmp/7b "28 35 42" w7.txt tmp/7c 540 6 tmp/L540b9.txt > logs/walk7-540-empty9.log 2>&1
# 2. those nine states
awk '$2==9' tmp/L542c.txt > tmp/l9.txt; python3 union.py tmp/l9.txt tmp/L540b9.txt > tmp/L9.txt
FULLBLANK="9 15" LISTB=tmp/L9.txt LISTORDER="3 4 5 6 21 28 35 42" LISTMIN=543 HARDMIN=657 tmp/join 7 "" "0 1 2 7 14" w7a.txt tmp/7a "3 4 5 6 21 28 35 42" w7.txt none 658 0 tmp/left658a.txt > logs/join7-658-top.log 2>&1
# 3. all other first-part states
CRIT=tmp/crit658.txt LISTB=tmp/L542c.txt LISTORDER="3 4 5 6 21 28 35 42" LISTMIN=543 HARDMIN=641 HARDMAX=656 tmp/join 7 "" "0 1 2 7 14" w7a.txt tmp/7a "3 4 5 6 21 28 35 42" w7.txt none 658 0 tmp/left658b.txt > logs/join7-658-rest.log 2>&1
