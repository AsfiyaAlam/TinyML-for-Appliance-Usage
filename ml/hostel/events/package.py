"""Make a portable copy with one additional per-week view of eligible rows."""
import csv
import io
import zipfile
from build import OUT, read

rows=read(OUT/"opportunities.csv")
targets=[name for name in rows[0] if name.endswith("_start_next_60min")]
archive=OUT.parent/"hostel_events.zip"
with zipfile.ZipFile(archive,"w",compression=zipfile.ZIP_DEFLATED) as z:
    for path in sorted(OUT.rglob("*")):
        if path.is_file() and path.suffix in {".csv",".json",".md"}:
            z.write(path,path.relative_to(OUT))
    for week in range(1,13):
        batch=[r for r in rows if int(r["week"])==week and any(r[name]!="" for name in targets)]
        text=io.StringIO()
        writer=csv.DictWriter(text,fieldnames=list(rows[0]),lineterminator="\n")
        writer.writeheader()
        writer.writerows(batch)
        z.writestr(f'weekly/week_{week:02}_{batch[0]["split"]}.csv',text.getvalue())
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    ids=[r["opportunity_id"] for name in z.namelist() if name.startswith("weekly/")
         for r in csv.DictReader(io.StringIO(z.read(name).decode()))]
    assert ids==[r["opportunity_id"] for r in rows if any(r[n]!="" for n in targets)]
    print(len(ids),"labelled opportunities in 12 weekly files")
