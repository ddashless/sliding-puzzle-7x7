# ./run7.sh T from: 7x7 stages 2+3 joined, on top of 370 for the 6x6 rest
L=logs; mkdir -p $L
SL=200000 KEEP=$(($1-461)) NP=1000 MAXW=60000 OPEN=$L/open7b-$1-$2.txt timeout 7000 ./pair2 7 0,1,2,7,14 370 $1 $2 0 3,4,5,6/21,28,35,42 >> $L/seven-b-$1.log 2>&1
tail -2 $L/seven-b-$1.log
