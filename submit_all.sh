# Scheduler mode: sends v2_job.sh to SGE on 1, 2 and 4 nodes, 3 times each.
# -sync y waits for each job to finish, so two jobs never run at the same time.
for n in 1 2 4; do
  for run in 1 2 3; do
    qsub -sync y -pe orte $n -N v2_$n v2_job.sh
  done
done
for f in v2_*.out; do echo "$f: $(tr '\n' ' ' < $f)"; done | tee sge.txt
