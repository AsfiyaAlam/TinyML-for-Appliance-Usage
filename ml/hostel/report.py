"""Render offline charts from saved metrics without retraining."""

from pathlib import Path
import json
import csv

root = Path(__file__).resolve().parents[2]
reports = root / "docs/reports"
model = json.loads((root / "ml/hostel/model/config.json").read_text())["selected"]
history = json.loads((reports / "history.json").read_text())[model]
charts = {}
for name in ("test", "windows"):
    with (reports / (name + ".csv")).open() as f:
        charts[name] = list(csv.DictReader(f))
charts["loss"] = history["loss"]
page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Hostel model review</title>
<style>
body{font:16px system-ui;background:#f2f6f5;color:#133343;margin:5% auto;max-width:800px;padding:0 16px}
section{padding:20px;background:white;border-radius:14px;margin:16px 0}
select{font:inherit;padding:6px}h2{font-size:19px;margin-top:0}
.row{display:grid;grid-template-columns:110px 1fr 60px;align-items:center;gap:8px;margin:9px 0;font-size:14px}
i{background:#087c78;height:13px;border-radius:3px}b{text-align:right}
</style>
<h1>Hostel room predictions</h1>Synthetic hostel data · 60-minute predictions · final two weeks previously evaluated
<p><label>Compare by <select id="metric"><option value="f1">F1</option><option value="precision">Precision</option><option value="recall">Recall</option></select></label></p>
<section><h2>Weeks 11–12 · distinct appliance starts</h2><div id="test"></div></section>
<section><h2>Weeks 11–12 · eligible 60-minute windows</h2><div id="windows"></div></section>
<section><h2>Window accuracy</h2><div id="accuracy"></div></section>
<section><h2>Selected network loss · training in teal, calibration in orange</h2>
<svg viewBox="0 0 600 185" width="100%" id="chart"></svg>Epochs from left to right. Hover for loss values.</section>
<script>
const data=DATA, get=id=>document.getElementById(id);
function bar(name,value,color='#087c78'){
return '<div class="row"><span>'+name+'</span><i style="background:'+color+';width:'+100*value+'%"></i><b>'+(100*value).toFixed(1)+'%</b></div>'}
function render(){
const m=get('metric').value;
get('test').innerHTML=data.test.map(r=>bar(r.device==='all'?'Pooled':r.device,r[m])).join('');
get('windows').innerHTML=data.windows.map(r=>bar(r.device==='all'?'Pooled':r.device,r[m])).join('');
}
get('accuracy').innerHTML=data.windows.map(r=>bar(r.device==='all'?'Pooled':r.device,r.accuracy)).join('');
get('metric').onchange=render;render();
const peak=Math.max(...data.loss.flat());
for(const [j,color] of ['#087c78','#ca5c1e'].entries()){
const points=data.loss.map((pair,i)=>[10+i*580/(data.loss.length-1),170-160*pair[j]/peak]);
get('chart').innerHTML+='<polyline stroke="'+color+'" fill="none" stroke-width="2" points="'+points.join(' ')+'"/>'+points.map(([x,y],i)=>'<circle cx="'+x+'" cy="'+y+'" r="4" fill="'+color+'"><title>Epoch '+(i+1)+' · '+data.loss[i][j].toFixed(4)+'</title></circle>').join('');
}
</script></html>"""
(reports / "training.html").write_text(page.replace("DATA", json.dumps(charts)))
