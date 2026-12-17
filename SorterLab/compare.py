import subprocess,sys,statistics,csv
from pathlib import Path

folder=Path(sys.argv[1])
rows=[]
reference=None
for k in range(6):
    pair={}
    for v in (["base","candidate"] if k%2==0 else ["candidate","base"]):
        lines=subprocess.check_output([folder/(v+".exe")],text=True).splitlines()
        output=[x.rsplit(" ",1)[0] for x in lines]
        if reference is None:
            reference=output
        if reference!=output or len(lines)!=6:
            raise ValueError(lines)
        pair[v]={x.split()[0]:float(x.split()[-1]) for x in lines[2:]}
    for case,a in pair["base"].items():
        b=pair["candidate"][case]
        rows.append([k+1,case,a,b,a/b])
with open("results.csv","w",newline="") as f:
    w=csv.writer(f)
    w.writerow(["round","case","base_ms","candidate_ms","ratio"])
    w.writerows(rows)
for case in pair["base"]:
    print(case,*(round(statistics.median(r[j] for r in rows if r[1]==case),3) for j in (2,3,4)))
