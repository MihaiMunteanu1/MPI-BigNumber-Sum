# Creates Nr1.txt and Nr2.txt with random digits (works with Python 2.6 on Rocks).
# Usage: python gen.py 1000000
import random, sys
n = int(sys.argv[1])
for name in ("Nr1.txt", "Nr2.txt"):
    f = open(name, "w")
    f.write("%d\n" % n)
    f.write(" ".join([str(random.randint(0, 9)) for i in range(n)]))
    f.write("\n")
    f.close()
