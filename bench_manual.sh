# Manual mode: runs v2 with mpirun on 1, 2 and 4 compute nodes, 3 times each.
N="--mca btl tcp,self --mca btl_tcp_if_include eth0"
for n in 1 2 4; do
  for run in 1 2 3; do
    mpirun -np $n --hostfile hosts4 $N ./v2 | tr '\n' ' '
    echo
  done
done | tee manual.txt
