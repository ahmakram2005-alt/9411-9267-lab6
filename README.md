# Lab 6: CPU Scheduling

Simulates FCFS, RR, SPN, SRT, HRRN, FB-1, FB-2i and Aging.

## Compile
```
make
```

## Run
```
./lab6 < 01a-input.txt
```

## Test
```
cat 01a-input.txt | ./lab6 | diff 01a-output.txt -
```
No output from `diff` means the test passed.