"""Apply the declared comparison budgets and keep every individual observation visible."""
import csv
import io
from pathlib import Path
from statistics import median
import subprocess
import sys

raw = subprocess.check_output([sys.argv[1], sys.argv[2]], text=True)
rows = {r["case"]: r for r in csv.DictReader(io.StringIO(raw))}
Path(sys.argv[3]).write_text(raw)
print(raw, end="")
def error(name):
    return abs(float(rows[name]["error_percent"]))
assert error("rice-blot-radius-mm") <= 15
assert error("rice-line-half-width-mm") <= 15
assert error("oxford-wet-stub-uL-per-m") <= 15
assert error("carbon-fine-smudge-s") <= 20 and error("amber-fine-smudge-s") <= 20
assert median([error("rhodia-fine-smudge-s"), error("life-fine-smudge-s")]) <= 20
for coarse, refined in [("rice-blot-radius-mm","rice-blot-refined-mm"),
                        ("rice-line-half-width-mm","rice-line-refined-mm")]:
    assert abs(float(rows[coarse]["predicted"])-float(rows[refined]["predicted"])) <= .10
