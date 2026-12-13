#!/bin/bash
# SGE job: the number of nodes comes from qsub -pe orte <n>
#$ -cwd
#$ -j y
#$ -S /bin/bash
#$ -o $JOB_NAME.$JOB_ID.out
N="--mca btl tcp,self --mca btl_tcp_if_include eth0"
mpirun -np $NSLOTS $N ./v2
