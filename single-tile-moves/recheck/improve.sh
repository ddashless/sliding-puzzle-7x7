# improve.sh listin crit listout : deeper search on the critical second-part states, best values merged into the list
export OMP_STACKSIZE=64M
sort -u -S4G --parallel=4 $2 > tmp/iu.txt
BEAM="100 100 40" LEFT="tmp/iu.txt 1" CHAINS=c7b.txt sh w7run542.sh 200 tmp/i1.txt | tail -4
awk '$1>542' tmp/i1.txt > tmp/i1h.txt
BEAM="1000 120 100" LEFT="tmp/i1h.txt 1" CHAINS=c7b.txt sh w7run542.sh 200 tmp/i2.txt | tail -4
awk '$1>542' tmp/i2.txt > tmp/i2h.txt
BEAM="4000 130 200" LEFT="tmp/i2h.txt 1" CHAINS=c7b.txt sh w7run542.sh 200 tmp/i3.txt | tail -4
python3 merge.py $1 tmp/i1.txt tmp/m1.txt; python3 merge.py tmp/m1.txt tmp/i2.txt tmp/m2.txt; python3 merge.py tmp/m2.txt tmp/i3.txt $3
