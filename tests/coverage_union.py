"""Merge executable physical C source lines across compiler and platform reports."""
import json
from pathlib import Path
import re
import sys

sources=Path(sys.argv[1]).resolve()
reports=[Path(item) for item in sys.argv[2:]]
def read_report(report):
    result={}; name=None
    for line in report.read_text().splitlines():
        if line.startswith("SF:"):
            match=re.search(r"(?:^|/)((?:app|engine)/[^/]+\.(?:c|h))$",line[3:].replace("\\","/"))
            name=match.group(1) if match else None
        elif name and line.startswith("DA:"):
            n,count,*_=line[3:].split(",")
            result.setdefault(name,{})[int(n)]=int(count)>0
    return result
combined={}
for path in reports:
    current=read_report(path)
    assert current, f"Empty first-party C coverage report {path}"
    for name,lines in current.items():
        dest=combined.setdefault(name,{})
        for n,hit in lines.items():dest[n]=dest.get(n,False) or hit
for path in [*sources.glob("app/*.c"),*sources.glob("engine/*.c")]:
    assert path.relative_to(sources).as_posix() in combined,f"Missing source {path.name}"
rows={name:{"covered":sum(lines.values()),"executable":len(lines)}
      for name,lines in sorted(combined.items())}
total=sum(row["executable"] for row in rows.values())
covered=sum(row["covered"] for row in rows.values())
print(json.dumps({"lines":rows,"covered":covered,"executable":total,"percent":round(100*covered/total,2)},indent=2))
if covered*100<total*95:raise SystemExit("First-party cross-platform C line coverage fell below 95%")
