#pragma once
static const char page[] PROGMEM=R"HOME(<!doctype html><html lang=en><head><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><link rel="icon" href="data:,"><title>TinyML for Appliances Usage (IoT) · ESP32</title>
<style>
:root{color-scheme:dark;--ink:#f1f5f3;--soft:#a1aaa6;--lime:#85f99e;--line:#2a302d;--card:#141715;--dim:#829089;--gold:#ffbe77}
*{box-sizing:border-box}body{background:#090b0a;color:var(--ink);font:15px Lato,Arial,sans-serif;margin:0;font-variant-numeric:tabular-nums}main,header{width:min(1150px,93%);margin:auto}
header,.row,.group,button,.logo,.icon,.switcher{display:flex;align-items:center}.row,header{justify-content:space-between;gap:12px}.group{gap:12px}header{height:72px;border-bottom:1px solid var(--line)}.logo{gap:11px;font-size:21px;font-weight:800;letter-spacing:-.6px}.logo svg{color:var(--lime);width:30px;height:30px}svg{width:19px;height:19px;flex:none}
button,select{font:inherit;font-size:14px;background:#191d1b;border:1px solid #343a36;cursor:pointer;color:inherit;min-height:36px;border-radius:9px;padding:0 13px;gap:8px;justify-content:center}button:hover,select:hover{background:#25342a;border-color:#59715e}button:disabled{opacity:.35;cursor:default}button:focus-visible,select:focus-visible,input:focus-visible{outline:2px solid var(--lime);outline-offset:4px}.ghost{background:transparent;border-color:transparent;color:#cad2ce}.square{width:36px;padding:0}.switcher{border:1px solid var(--line);border-radius:12px;padding:4px;background:#101311}.switcher button{border:none;color:#b8c2bd;background:none;font-weight:700;min-width:108px}.switcher .active,.accent{color:#0a2110;background:var(--lime);border-color:transparent}.accent:hover{background:#afffbc}.offline{color:var(--soft);font-size:13px;border-left:1px solid #37413b;padding-left:15px;margin-left:4px;font-weight:400;letter-spacing:.2px}
h1,h2,h3,p{margin:0}h1{font-size:clamp(26px,3vw,34px);letter-spacing:-1.2px;line-height:1.2}h2{font-size:19px;letter-spacing:-.3px}h3{font-size:20px;letter-spacing:-.4px}.sub,small{font-size:13px;color:var(--soft);line-height:1.5}.heading{margin:22px 0 18px}.heading p{margin-top:5px;font-size:14px}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:16px}
article,.panel{background:var(--card);border:1px solid var(--line);border-radius:17px;padding:20px}.sensor{display:flex;align-items:center;gap:14px;padding:15px 19px}.sensor b{font-size:19px;display:block;letter-spacing:-.3px;margin-top:2px}.sensor small{margin-left:auto;text-align:right}.icon{height:43px;width:43px;border-radius:12px;justify-content:center;background:#202723;color:var(--lime)}.icon svg{height:24px;width:24px}.sensor .icon{background:transparent;width:auto;color:#bdc9c1}
.sectionHead{margin:22px 0 12px}.sectionHead .sub{font-size:14px} .card{background:linear-gradient(125deg,#171b18,#131514 78%)}.card.positive{background:linear-gradient(120deg,#17261c,#121714 76%);border-color:#314739}.positive .icon{background:#203e29}.state{font-size:12px;letter-spacing:.6px;font-weight:700;display:flex;align-items:center;gap:7px;color:#b5bdb9}.dot{height:8px;width:8px;border-radius:50%;background:#69746d}.on .dot{background:var(--lime);box-shadow:0 0 10px #49dd7f88}.on{color:var(--lime)}.big{font-size:38px;font-weight:700;letter-spacing:-1.4px;line-height:1.2}.positive .big,.ok{color:var(--lime)}.score{margin-top:17px;align-items:baseline}.score b{font-size:15px}.bar{height:7px;border-radius:9px;background:#303732;margin:12px 0 7px;position:relative}.bar div{height:100%;background:#93a29b;border-radius:8px}.positive .bar div{background:var(--lime)}.bar i{position:absolute;top:-3px;height:13px;width:2px;background:white;box-shadow:0 0 0 1px #0006}.result{border-top:1px solid #ffffff18;margin-top:14px;padding-top:14px;font-size:14px;min-height:36px}.result strong{display:flex;align-items:center;gap:5px;font-size:14px}.result svg{width:16px;height:16px}.bad{color:var(--gold)}
.panel{margin:18px 0 12px;padding:18px 22px}.time{font-size:21px;letter-spacing:-.4px;font-weight:bold}.time span{color:var(--lime)}.scale{margin:16px 7px 0;position:relative;height:69px}.wave{width:100%;height:52px;display:block}.cursor{position:absolute;bottom:14px;top:0;border-left:2px solid var(--lime);pointer-events:none}.band{height:54px;position:absolute;top:0;background:#85f99e21;pointer-events:none;border-right:1px dashed #85f99e88}.rail{position:absolute;top:52px;left:0;width:100%;background:#333c35;height:4px;border-radius:5px;pointer-events:none}.rail div{background:var(--lime);height:100%}
input[type=range]{position:absolute;left:-9px;top:-4px;width:calc(100% + 18px);height:74px;margin:0;appearance:none;background:transparent;cursor:ew-resize;touch-action:pan-y}input::-webkit-slider-runnable-track{height:4px;margin-top:42px;background:transparent}input::-webkit-slider-thumb{appearance:none;border-radius:100%;width:18px;height:18px;background:var(--lime);box-shadow:0 0 0 4px #85f99e24;border:3px solid #101912;margin-top:-7px}input::-moz-range-thumb{background:var(--lime);border:2px solid black;border-radius:50%;transform:translateY(21px)}
.axis{display:flex;justify-content:space-between;font-size:12px;color:#9ba7a0}.bottom{margin-top:13px;padding-top:12px;border-top:1px solid var(--line)}.bottom button{min-height:32px;font-size:13px}.meta{padding:0 4px 24px;flex-wrap:wrap}.meta button{font-size:13px;color:var(--soft);padding:0}.pill{font-size:13px;color:var(--lime);background:#1a3221;border-radius:8px;padding:6px 9px}.pill.warn{background:#382819;color:var(--gold)}
dialog{background:#151916;color:inherit;border:1px solid #39453c;border-radius:18px;width:min(560px,94vw);max-height:88vh;padding:24px}dialog::backdrop{background:#000b}dialog p{margin:14px 0;line-height:1.55;color:#bec9c1}dialog .row{padding:10px 0;border-bottom:1px solid var(--line)}dialog b{font-size:14px}dialog small{display:block;margin-top:16px}
[hidden]{display:none!important}
@media(max-height:820px) and (min-width:821px){header{height:58px}.heading{margin:14px 0}.sensor{padding:11px 16px}.sectionHead{margin:15px 0 10px}.card{padding:16px 19px}.score{margin-top:10px}.big{font-size:33px}.result{margin-top:10px;padding-top:10px}.panel{margin:13px 0 5px;padding:13px 19px}.scale{margin-top:9px}.bottom{margin-top:8px;padding-top:8px}}
@media(max-width:920px){.grid{gap:9px}.sensor{gap:8px;padding:12px}.sensor small{font-size:12px}.card{padding:14px}.result{font-size:13px}}
@media(max-width:820px){header{height:58px}.offline{display:none}.heading,.sectionHead,.bottom,.tools{align-items:flex-start;flex-wrap:wrap}.grid{grid-template-columns:1fr}.sensors{grid-template-columns:repeat(3,1fr)}.sensor{display:block}.sensor b{font-size:16px}.sensor small{display:block;text-align:left}.sensor .icon{height:28px;justify-content:start;margin-bottom:4px}.sensor .icon svg{width:20px}.sensor div.sub{font-size:12px}.heading{margin:14px 0}.switcher{width:100%}.switcher button{flex:1}.card{padding:14px 16px}.score{margin-top:7px}.result{margin-top:9px;padding-top:9px}.bar{margin:7px 0 3px}.big{font-size:30px}.panel{padding:15px}.sectionHead{margin-top:16px}.bottom .group{flex-wrap:wrap;gap:6px}.bottom button{padding:0 8px}.group{gap:8px}.time{font-size:18px}.axis{font-size:11px}.logo{font-size:19px}.meta{gap:3px}.tools .group{width:100%}.tools select{flex:1}.sectionHead{gap:6px}.sectionHead h2{font-size:17px}.sensor{padding:10px}.sensor small{font-size:11px}}
.meta{padding-bottom:3px}.meta button{min-height:26px}.panel{margin-bottom:5px}
@media(min-width:821px) and (max-height:760px){header{height:53px}.heading{margin:10px 0}.sectionHead{margin:11px 0 8px}.panel{margin:10px 0 4px;padding:10px 18px}.card{padding:13px 17px}.sensor{padding:9px 16px}.heading p{margin-top:1px}}
@media(max-width:480px){.time{font-size:15px}.tools h2{font-size:16px}.tools{gap:8px}.tools .group{justify-content:space-between}}
/* Concept navigation */
.logo{font-weight:600;font-size:19px;white-space:nowrap}.logo strong{color:var(--lime);font-weight:900;font-size:22px}.logo em{font:inherit;color:var(--soft)}
nav{display:flex;gap:5px}nav button{border:0;color:#aab5ae;background:transparent;font-weight:bold;white-space:nowrap}
nav button[aria-current]{background:#203927;color:var(--lime)}
header .group{gap:3px}.offline{display:flex;color:#a7b7ac;border:0;padding:0;gap:6px;align-items:center;margin-right:8px}
#lockbar{position:fixed;right:10px;top:48%;z-index:5;display:flex;gap:8px;align-items:center}
#lock{background:#19271e;color:var(--lime);border-color:#435e4b;box-shadow:0 4px 20px #0009;width:42px;height:46px;border-radius:14px;padding:0}
#lock:hover{background:#2b4432}
#unlockStrip{padding:9px;border-radius:14px;background:#18241c;border:1px solid #47604d;display:flex;align-items:center;gap:8px;box-shadow:0 6px 30px #0009}
#unlockStrip input{font-size:16px;width:76px;background:#080c09;border:1px solid #526058;padding:8px;border-radius:8px}
body.secured main{filter:blur(10px);opacity:.25;pointer-events:none;user-select:none}
body.secured{overflow:hidden}
.page{padding-bottom:20px}.page .heading{margin-bottom:20px}
.page .heading p{color:var(--soft)}
.page h3{font-size:17px}.page .icon{width:36px;height:36px;border-radius:10px}
.page .icon svg{width:20px;height:20px}
.page .group{gap:10px}.page article{padding:18px 20px}
.page .major{font-weight:700;font-size:26px;letter-spacing:-.7px;margin:16px 0 2px}
.page .actions{display:flex;gap:8px;margin-top:16px}.page .actions button{flex:1}
.pair{display:grid;grid-template-columns:1.1fr 1fr;gap:16px;margin:16px 0}
.pair .deviceRow{padding:11px 0;border-bottom:1px solid var(--line);min-height:62px}
.pair .deviceRow:last-child{border:0;padding-bottom:0}.deviceRow small{display:block}
.deviceRow>button{min-width:80px}.page .pair h2{margin-bottom:6px}
#testState{color:var(--lime);font-weight:bold}.cutoffs{display:flex;gap:12px;margin:16px 0}.cutoffs div{flex:1;background:#1b221d;padding:10px 12px;border-radius:10px}.cutoffs b{display:block;font-size:18px}
details{border:1px solid var(--line);border-radius:14px;background:#111512}
summary{cursor:pointer;padding:15px 20px;font-weight:bold}details .grid{padding:0 20px 16px;line-height:1.65}
.page .minor{color:#aab5ae;font-size:13px}
.page .bar div{background:var(--lime)}
.logbox{margin-top:16px;border:1px solid var(--line);background:#121513;border-radius:16px;overflow:hidden}
.logbox .toolbar,.logbox footer{padding:12px 18px}.logbox footer{border-top:1px solid var(--line)}
.logbox table{width:100%;border-collapse:collapse;font-size:14px;text-align:left}
th,td{padding:11px 18px;border-top:1px solid #252b27;white-space:nowrap}
th{background:#1a201c;font-weight:600;font-size:13px;color:#b6c2b9}
td:first-child{color:#b2bdb6}td:nth-child(n+5){font-size:12px;font-weight:700}
td .state{font-size:12px}.scroll{overflow:auto}.logbox .dot{display:inline-block;margin-right:8px}
.logbox .b {color:#94f9b2}.logbox .s{color:#bdc9c1}.logbox .f{color:#b6ddff}
#notice{position:fixed;bottom:18px;left:50%;transform:translateX(-50%);background:#213829;color:#d3ffdc;border:1px solid #41694b;padding:10px 18px;border-radius:12px;box-shadow:0 8px 24px #0007;z-index:3}
@media(min-width:821px) and (max-width:1270px){main,header{width:calc(100% - 120px)}.logo{font-size:16px;gap:6px}.logo strong{font-size:18px}.offline{display:none}nav button{padding:0 9px}#lockbar{right:6px}.page article{padding:15px}.card,.sensor{padding:12px}.sensor{gap:6px}.sensor small{font-size:11px}.sensor b{font-size:16px}}
@media(max-width:1020px){nav button svg,header .offline{display:none}nav button{font-size:13px}.logo{letter-spacing:-.5px}header #details{padding:0 5px}header{gap:3px}}
@media(max-width:950px){header{height:auto;flex-wrap:wrap;padding:10px 0}nav{order:3;flex-basis:100%;margin-top:8px}nav button{flex:1}nav button svg{display:block}header .offline{display:none}#lockbar{top:auto;bottom:14px;right:12px}main{padding-bottom:60px}main,header{width:93%}.pair{grid-template-columns:1fr}.page .heading,.toolbar{flex-wrap:wrap;gap:12px}.page article{padding:15px}.page .heading{margin-bottom:14px}.page .major{margin-top:10px}.cutoffs{gap:6px}.page .actions{margin-top:12px}.logbox .toolbar,.logbox footer{padding:10px 12px}th,td{padding:11px 12px}.page .group{gap:7px}#notice{width:max-content;max-width:70vw}}
@media(max-width:570px){.logo{font-size:15px;gap:6px}.logo strong{font-size:17px}.logo svg{width:24px}.logo em{font-size:13px}header #details{font-size:12px}header #info{display:none}nav button{padding:0 6px;font-size:13px}nav button svg{display:none}.page .heading .group{flex-wrap:wrap}.page .heading h1{font-size:25px}.logbox footer{flex-wrap:wrap}.page .major{font-size:23px}.cutoffs div{padding:8px}.page .heading button{font-size:13px;padding:0 9px}}
@media(max-width:380px){.logo{font-size:13px}.logo strong{font-size:15px}.logo svg{display:none}nav button{font-size:12px;padding:0}.page .group{gap:4px}.page .deviceRow .icon{display:none}}
@media(min-width:951px) and (max-height:790px){th,td{padding:8px 15px}.logbox .toolbar,.logbox footer{padding:8px 16px}.page .heading{margin-bottom:12px}.page article{padding:14px 17px}.page .major{margin-top:10px}.logbox{margin-top:12px}}
@media(max-width:640px){
 .logbox table,.logbox tbody{display:block}.logbox thead{display:none}
 .logbox tr{display:grid;grid-template-columns:repeat(6,1fr);border-top:1px solid var(--line);padding:10px;gap:5px 2px}
 .logbox td{border:0;padding:0;grid-column:span 2;font-size:12px;line-height:1.5}
 .logbox td:first-child{order:1;grid-column:span 2;text-align:right}
 .logbox td:nth-child(2){grid-column:span 4;font-size:14px;font-weight:bold}
 .logbox td:nth-child(n+3){order:2}
 .logbox td:nth-child(3),.logbox td:nth-child(4){grid-column:span 3;color:#a8b9af}
 .logbox td:before{color:var(--soft);font-weight:400}
 .logbox td:nth-child(3):before{content:'D0   '}.logbox td:nth-child(4):before{content:'PIR   '}
 .logbox td:nth-child(5):before{content:'Light   '}.logbox td:nth-child(6):before{content:'Charger   '}.logbox td:nth-child(7):before{content:'Kettle   '}
 .logbox td[colspan]{grid-column:1/-1;text-align:center}
 .logbox .toolbar{gap:5px}.logbox .toolbar h2{font-size:16px}.toolbar small{display:block;font-size:11px}
 .toolbar select{max-width:112px;padding:0 6px;font-size:12px}
 .logbox .toolbar>div{flex:1}.logbox .toolbar small{max-width:175px}
 #unlockStrip{gap:5px;padding:6px;font-size:13px}
}
#unlockStrip{width:min(322px,90vw);padding:28px;flex-direction:column;gap:14px;border:1px solid #374b3e;background:#141915;border-radius:22px}
#unlockStrip label{font-size:22px;font-weight:700}
#unlockStrip input,#unlockStrip button{width:100%;height:44px;text-align:center}
#unlockStrip input{letter-spacing:.3em}#unlockStrip input::placeholder{letter-spacing:0;color:#afb9b1}
#hint{color:#ffc28c;font-size:14px}#hint:empty{display:none}
body.secured #lockbar{inset:0;background:#03060496;justify-content:center;overflow:auto}
body.secured header{filter:blur(8px);opacity:.3}
.bottom select{min-height:32px;font-size:13px}
@media(max-width:1100px){.bottom{flex-wrap:wrap;gap:9px}.bottom .group{gap:6px}.bottom button,.bottom select{padding:0 7px}}
@media(max-width:640px){.bottom .group{width:100%;display:flex;flex-wrap:nowrap}.bottom button,.bottom select{flex:1;white-space:nowrap}.bottom .accent{flex:1.5}}
@media(max-width:370px){.bottom button,.bottom select{font-size:12px;padding:0 4px}}
body.secured main{visibility:hidden}
#connection.ok{color:var(--lime)}nav .bad{color:var(--gold)}
#verify{color:var(--lime)}.meta small{flex:1}
#pin{text-transform:none}
@media(max-width:570px){.tools .group:has(#day){display:grid;grid-template-columns:1fr auto auto}.tools #simPlan{grid-column:1/-1}.tools #day{min-width:0}}
.simState{min-height:34px;border-radius:9px;font-size:13px;padding:0 7px;color:#b9c8bf;max-width:122px}
.simState.manual{color:var(--lime);border-color:#497657;background:#1c3122}
.simState option{color:var(--ink);background:var(--card)}
#summary .reset{min-height:28px;color:var(--lime);font-size:13px}
@media(max-width:1080px){.simState{max-width:101px;font-size:12px}.card .group{gap:6px}.card h3{font-size:17px}}
@media(min-width:821px) and (max-width:940px){.card .icon{width:28px}.card{padding:11px}}
@media(max-width:360px){.card .icon{width:28px}.card{padding:11px}}
</style></head>
<body class=secured><header><div class=logo><svg viewBox="0 0 32 32" fill="none" stroke="currentColor" stroke-linejoin="round" stroke-width="2.3"><path d="M3 14 16 3l13 11v14H3Z"/><path d="M3 19h8l3-6 4 11 3-5h8"/></svg><span><strong>TinyML</strong> for Appliances Usage <em>(IoT)</em></span></div>
<nav aria-label="Dashboard"><button data-art=overview data-label="Overview"></button><button data-art=setup data-label="Setup &amp; tests"></button><button data-art=logs data-label="Event log"></button></nav>
<div class=group><span class=offline id=connection>Locked</span><button class=ghost id=details>Readings</button><button class=square aria-label="About the simulator" id=info>?</button></div></header>
<main><section id=overview>
<div class="row heading"><div><h1>Room overview</h1><p class=sub id=subtitle></p></div><div class=switcher><button id=room>Live room</button><button id=simulate>Time simulator</button></div></div>
<div class="grid sensors" id=sensors></div>
<div class="row sectionHead"><h2>Appliances <span class=sub> · Next 60 minutes</span></h2><div id=summary></div></div>
<div class=grid id=cards></div>
<section class=panel id=timeline aria-label="Time simulator">
<div class="row tools"><div class=group><h2>Time window</h2><span class=time id=windowTime></span></div>
<div class=group><select id=simPlan aria-label="Simulated departure"><option>No plan</option><option>07:50</option><option>09:40</option></select><select id=day aria-label="Simulation day"></select><button class=square id=prev aria-label="Back 15 minutes">←</button><button class=square id=next aria-label="Forward 15 minutes">→</button></div></div>
<div class=scale><svg id=wave class=wave viewBox="0 0 1440 52" preserveAspectRatio=none aria-label="Highest eligible model score every ten minutes"></svg><div class=band id=band></div><div class=cursor id=cursor></div><div class=rail><div id=fill></div></div><input type=range id=slider min=0 max=1439 step=1 aria-label="Simulated minute of day"></div>
<div class=axis><span>00:00</span><span>06:00</span><span>12:00</span><span>18:00</span><span>24:00</span></div>
<div class="row bottom"><div class=group><button data-step=60>+1 h</button><button data-step=360>+6 h</button><button data-step=1440>+1 day</button></div>
<div class=group><select id=sky aria-label="Simulated light"><option value=auto>Light · Auto</option><option value=dark>Dark</option><option value=bright>Bright</option></select><select id=activity aria-label="Simulated motion"><option value=auto>Motion · Auto</option><option value=recent>Motion now</option><option value=quiet>Quiet</option></select></div>
<div class=group><button id=newScenario>New scenario</button><button id=reveal class=accent>Compare outcomes</button></div></div>
</section>
<div class="row meta"><small id=foot></small><button id=verify>Check on ESP32</button><button id=metrics>Simulated day results ↗</button></div>
</section>
<section class=page id=setup hidden>
<div class="row heading"><div><h1>Setup &amp; tests</h1><p class=sub>ESP32-WROOM-32 · Live hardware</p></div>
<div class=group><label for=plan>Today’s departure</label><select id=plan><option>No plan</option><option>07:50</option><option>09:40</option></select></div></div>
<div class=grid>
<article><div class=row><div class=group><span class=icon data-art=clock></span><h3>Room clock</h3></div><small>DS3231</small></div><div class=major id=rtc>—</div><small id=dateLabel>PKT</small><div class=actions><button id=sync>Sync clock</button></div></article>
<article><div class=row><div class=group><span class=icon data-art=sun></span><h3>Light sensor</h3></div><small>GPIO 34</small></div><div class=major id=ldr>Bright</div><small id=cal>—</small><div class=actions><button id=cover>Covered</button><button id=bright>Bright</button></div></article>
<article><div class=row><div class=group><span class=icon data-art=motion></span><h3>Motion sensor</h3></div><small>GPIO 27</small></div><div class=major id=pir>Detected</div><small id=pulse>—</small><div class=actions><button id=walk>Start walk test</button></div></article>
</div>
<div class=pair>
<article><div class=row><h2>Buttons &amp; LEDs</h2><small>Button / LED pins</small></div><div id=controls></div></article>
<article><div class=row><h2>Model check</h2><span class=pill id=testState>Ready</span></div><p class=sub id=inference>—</p>
<div class=cutoffs><div><small>Light</small><b>79%</b></div><div><small>Charger</small><b>79%</b></div><div><small>Kettle</small><b>83%</b></div></div>
<div class="row minor"><span>Alert thresholds</span><span>6 reference cases</span></div>
<div class=actions><button id=check class=accent>Run model check</button></div></article>
</div>
<details><summary>System &amp; connectivity</summary><div class=grid><div><small>Network</small><p id=network></p><p id=campus></p></div><div><small>Memory</small><p id=memory></p><p id=uptime></p></div><div><small>Latest inference</small><p id=last></p><p>RTC · SDA 21 / SCL 22</p></div></div></details>
</section>
<section class=page id=logs hidden>
<div class="row heading"><div><h1>Event log</h1><p class=sub>ESP32 storage · Karachi time</p></div>
<div class=group><button id=flush>Flush to flash</button><button id=previous>Previous CSV</button><button class=accent id=download><span data-art=download></span>Download CSV</button></div></div>
<div class=grid id=storageCards></div>
<div class=logbox>
<div class="row toolbar"><div><h2>Recent events</h2><small id=storageNote></small></div><select id=filter aria-label="Event type"><option value="">All events</option><option value="b">Appliances</option><option value="s">Sensors</option><option value="f">Forecasts</option><option value="t">System</option></select></div>
<div class=scroll><table><thead><tr><th>Time</th><th>Event</th><th>D0</th><th>PIR</th><th>Light</th><th>Charger</th><th>Kettle</th></tr></thead><tbody id=rows></tbody></table></div>
<footer class=row><small id=pageLabel></small><div class=group><button id=olderBack aria-label="Newer events" class=square>←</button><button id=older aria-label="Older events" class=square>→</button></div></footer>
</div>
</section>
<div id=notice role=status hidden></div>
</main>
<div id=lockbar><div id=unlockStrip><span class=icon data-art=lock></span><label for=pin>Dashboard locked</label><input id=pin aria-label="Dashboard password" placeholder="Enter password" type=password maxlength=16 required autocomplete=off><span role=status id=hint></span><button type=button id=unlock class=accent>Unlock</button></div>
<button id=lock hidden title="Lock dashboard" aria-label="Lock dashboard" data-art=lock></button></div>

<dialog id=dialog><div class=row><h2 id=title></h2><button class=square aria-label="Close dialog" id=close>✕</button></div><div id=body></div></dialog>
<script>
// Fetch the deployed float model once per session. The exporter puts four
// output-major dense matrices and their biases in TFLite buffers 1 through 8.
let weights;
function readModel(buf){
 const dv=new DataView(buf),u32=i=>dv.getUint32(i,true),ref=i=>i+u32(i);
 function vector(table,field){
  const vt=table-dv.getInt32(table,true),off=dv.getUint16(vt+4+2*field,true);
  if(!off)throw Error('Missing model data');
  return ref(table+off)
 }
 if(dv.getUint32(4,false)!==0x54464c33)throw Error('Invalid model');
 const buffers=vector(u32(0),4),out=[];
 let k=1,prev=28;
 function tensor(n){
  const a=vector(ref(buffers+4+4*k++),0);
  if(u32(a)!==n*4)throw Error('Unexpected model dimensions');
  return new Float32Array(buf,a+4,n)
 }
 for(const width of [68,64,32,3]){
  const w=tensor(prev*width);
  for(let i=0;i<prev;i++)for(let j=0;j<width;j++)out.push(w[j*prev+i]);
  out.push(...tensor(width));prev=width
 }
 return Float32Array.from(out)
}
const $=id=>document.getElementById(id), names=['Light','Charger','Kettle'],cuts=[79,79,83];
const icons={
clock:'<circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/>',
sun:'<circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5"/>',
motion:'<circle cx="14" cy="4" r="2"/><path d="m4 12 3-4 5-1 3 5 5 1m-8-6-3 8 6 2 1 5M9 15l-2 5-5 1"/>',
Light:'<path d="M8 15a7 7 0 1 1 8 0l-1 2H9zM9 20h6m-5 3h4"/>',
Charger:'<path d="M8 2v5m8-5v5M5 7h14v4a7 7 0 0 1-14 0zM12 18v4m1-13-3 3h4l-3 3"/>',
Kettle:'<path d="M7 7h10l2 11q0 2-2 2H6q-2 0-2-2l2-6-4-5 5 2m10 0q9-1 3 7M7 4h9m-6-2h3M4 23h15"/>',
tick:'<path d="m5 12 4 4L19 6"/>',error:'<path d="M6 6l12 12M18 6 6 18"/>',
replay:'<path d="M3 4v6h6M3 10a9 9 0 1 1 1 7m8-10v5l4 2"/>',
home:'<path d="M3 11 12 3l9 8v10H3zM9 21v-8h6v8"/>'};
const svg=k=>'<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">'+icons[k]+'</svg>';
// The model is frozen. No training or test rows are loaded by this page.
function infer(x){
 let p=0;
 for(const width of [68,64,32,3]){
  const bias=p+x.length*width,y=weights.slice(bias,bias+width);
  for(let i=0;i<x.length;i++)for(let j=0;j<width;j++)y[j]+=x[i]*weights[p++];
  p+=width;
  x=y.map(v=>width===3?1/(1+Math.exp(-v)):Math.max(0,v))
 }
 return Array.from(x)
}
const stamp=()=>new Date().toLocaleString('sv-SE',{timeZone:'Asia/Karachi'}).replace(' ','T');
const origin=Date.parse(stamp().slice(0,10)+'T00:00:00Z'),dayName=d=>new Date(origin+d*86400000).toLocaleDateString('en-GB',{timeZone:'UTC',weekday:'short',day:'numeric',month:'short'}),weekday=d=>(new Date(origin+d*86400000).getUTCDay()+6)%7;
const clock=m=>new Date(m*60000).toISOString().slice(11,16);
let ix=1110,test=false,visible=false,version=1,sessions,chartKey='',bins=[];
const last=8*1440-1,dayOf=m=>Math.floor(m/1440);
$('day').innerHTML=Array.from({length:8},(_,d)=>'<option value="'+d+'">'+(d===0?'Today · ':d===1?'Tomorrow · ':'')+dayName(d)+'</option>').join('');
$('room').insertAdjacentHTML('afterbegin',svg('home'));$('simulate').insertAdjacentHTML('afterbegin',svg('clock'));
function sensor(icon,label,value,note){return '<article class=sensor><span class=icon>'+svg(icon)+'</span><div><div class=sub>'+label+'</div><b>'+value+'</b></div><small>'+note+'</small></article>'}
// Generate a separate, reproducible hypothetical routine before evaluating any forecast.
function buildRoutine(){
 let seed=(origin/86400000+version*317)>>>0;
 const rnd=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
 const around=(t,n)=>Math.round(t+n*(2*rnd()-1));
 sessions=[[],[],[]];
 for(let d=-8;d<=8;d++){
  const base=d*1440,weekend=weekday(d)>4;
  function add(j,t,len){sessions[j].push([base+t,base+t+len])}
  const wake=around(weekend?525:395,35),back=around(1140,25);
  if(rnd()<.76)add(0,around(385,26),around(54,14));
  add(0,around(1115,28),around(270,43));
  if(rnd()<(weekend?.45:.93))add(1,wake,around(80,20));
  if(rnd()<.93)add(1,back,around(97,23));
  if(rnd()<.72)add(2,wake+around(38,16),6);
  if(rnd()<.68)add(2,around(1250,85),6);
 }
 chartKey=''
}
// An override is a what-if at each selected instant, never a physical switch edge.
const overrides=['auto','auto','auto'];
function manualScenario(){return overrides.some(mode=>mode!=='auto')}
function setOverride(j,mode){
 overrides[j]=mode;visible=false;render();
 $('scenarioState'+j)?.focus({preventScroll:true})
}
function clearOverrides(){
 overrides.fill('auto');visible=false;render()
}
function stateControl(j){
 const choice=overrides[j];
 const autoOn=sessions[j].some(([s,e])=>s<=ix&&ix<e);
 return '<select class="simState '+(choice==='auto'?'':'manual')+'" aria-label="Simulated '+names[j]+' state" id="scenarioState'+j+'" onchange="setOverride('+j+',this.value)">'+
 [['auto','Auto · '+(autoOn?'ON':'OFF')],['off','Force OFF'],['on','Force ON']].map(([v,l])=>'<option value="'+v+'" '+(choice===v?'selected':'')+'>'+l+'</option>').join('')+'</select>'
}
function assumedSessions(j,t){
 const events=sessions[j],mode=overrides[j];
 if(mode==='auto')return events;
 const active=([s,e])=>s<=t&&t<e;
 // Skip only the current start, keeping earlier completed sessions intact.
 if(mode==='off')return events.filter(event=>!active(event));
 return events.some(active)?events:[...events,[t,t+1]]
}
// Only information available through minute t enters the 28 input features.
function inputs(t){
 const d=dayOf(t),m=t%1440,w=weekday(d),a=m*Math.PI/720,b=w*2*Math.PI/7;
 const departure=[0,470,580][$('simPlan').selectedIndex],delta=departure-m;
 const busy=m>=360&&m<560||m>=1080&&m<1380;
 const dark=$('sky').value==='auto'?m<405||m>=1065:$('sky').value==='dark';
 const mode=$('activity').value,age=mode==='auto'?(busy?2:32):mode==='recent'?0:45;
 const pulses=age===0?1:age<15?4:0;
 const history=overrides.map((_,j)=>assumedSessions(j,t));
 const x=[Math.sin(a),Math.cos(a),Math.sin(b),Math.cos(b),+(w>=5),+!!departure,departure&&delta>=0&&delta<180?1-delta/180:0,
 +history[2].some(([s])=>s>=d*1440+240&&s<=t),+dark,age/120,pulses/10,+(age===0),1];
 for(const events of history){
  const starts=events.filter(([s])=>s<=t),stops=events.filter(([,e])=>e<=t);
  const ageOf=last=>last==null?1:Math.min(1,(t-last)/1440);
  let hits=0;
  for(let k=1;k<=7;k++){
   const anchor=t-k*1440;
   if(starts.some(([s])=>s>anchor&&s<=anchor+60))hits++
  }
  x.push(+(starts.length>stops.length),ageOf(starts.at(-1)?.[0]),ageOf(stops.at(-1)?.[1]),Math.min(5,starts.filter(([s])=>s>t-1440).length)/5,hits/7)
 }
 return x
}
function predictAt(t){
 const x=inputs(t),scores=infer(x);
 return scores.map((score,j)=>({on:x[13+j*5],val:score*100,yes:score>=cuts[j]/100}))
}
// Outcome lookup stays separate from the model inputs.
function compare(t,cards){
 return cards.map(({on,yes},j)=>{
  if(on)return null;
  const start=sessions[j].find(([s])=>s>t&&s<=t+60)?.[0];
  return {start,match:yes===(start!==undefined)}
 })
}
function render(){
 const s=state;if(!s)return;
 const d=dayOf(ix),m=ix%1440,x=inputs(ix),cards=test?predictAt(ix):s.devices.map(a=>({on:a.on,val:a.score*100,yes:a.score>=a.threshold}));
 const issue=!s.valid?'Check RTC and history':!s.ai?'Model unavailable':s.dark<0?'Calibrate the LDR':s.warm?'Sensor warmup · '+s.warm+' s':!s.tick?'Waiting for forecast':'';
 const ageSec=(Date.parse(s.time.replace(' ','T')+'Z')-Date.parse(s.tick.replace(' ','T')+'Z'))/1000;
 const expired=ageSec>=3600||ageSec<0;
 const manual=test&&manualScenario();
 const results=test&&visible&&!manual?compare(ix,cards):[],n=results.filter(Boolean).length;
 for(let id of ['room','simulate']){const active=(id==='simulate')===test;$(id).classList.toggle('active',active);$(id).setAttribute('aria-pressed',active)}
 $('subtitle').textContent=test?'Simulated room · '+dayName(d)+' · Pakistan time':(issue||('Last forecast · '+s.tick+(expired?' · Expired':' · PKT')));
 $('timeline').hidden=!test;$('verify').hidden=!test;
 const age=Math.round(x[9]*120),pulses=Math.round(x[10]*10);
 $('sensors').innerHTML=test?
  sensor('clock','Simulated clock',clock(ix),dayName(d)+'<br>PKT')+sensor('sun','Light sensor',x[8]?'Dark':'Bright','LDR<br>Digital')+sensor('motion','Motion',age?age+' min ago':'Detected',pulses+(pulses===1?' pulse':' pulses')+'<br>Last 15 min'):
  sensor('clock','Room clock',s.valid?s.time.slice(11):'Check RTC',s.valid?s.time.slice(0,10)+'<br>PKT':'RTC')+sensor('sun','Light sensor',light,'D0 = '+s.d0)+sensor('motion','Motion',motion,'PIR = '+s.pir);
 $('summary').innerHTML=manual?'<button class=reset onclick="clearOverrides()">Reset to Auto</button>':test?visible?'<span class=pill>'+(n?results.filter(a=>a?.match).length+' of '+n+' simulated matches':'No eligible starts')+'</span>':'<span class=pill>Scenario '+version+'</span>':'<button onclick="allOff()">All off</button>';
 $('cards').innerHTML=cards.map(({on,val,yes},j)=>{
 let valid=!on&&(test||(!issue&&!expired)),right=on?'Already on':expired?'Expired':'Waiting',result=results[j];
 return '<article class="card '+(valid&&yes?'positive':'')+'"><div class=row><div class=group><span class=icon>'+svg(names[j])+'</span><h3>'+names[j]+'</h3></div>'+
 (test?stateControl(j):'<button role=switch aria-label="'+names[j]+' LED" aria-checked="'+!!on+'" class="'+(on?'accent':'')+'" onclick="changeLED('+j+')">'+(on?'On':'Off')+'</button>')+
 '</div><div class="row score"><span class=big>'+(valid?(val<.05?'&lt;0.1':val.toFixed(1))+'%':'—')+'</span><b>'+(valid?yes?'Start expected':'No start':right)+'</b></div><div class=bar><div style="width:'+(valid?val:0)+'%"></div><i style="left:'+cuts[j]+'%"></i></div><div class="row sub"><span>Model score</span><span>Cutoff '+cuts[j]+'%</span></div><div class="row result">'+
 (result?'<span>'+(result.start==null?'No simulated start':'Simulated · '+clock(result.start))+'</span><strong class="'+(result.match?'ok':'bad')+'">'+svg(result.match?'tick':'error')+(result.match?'Match':yes?'False alarm':'Missed')+'</strong>':'<span class=sub>'+(test?valid?'Window · '+clock(ix)+' – '+clock(ix+60):'Excluded while on':(s.devices[j].alert&&!expired&&!issue?'Alert · ':'')+'Button '+[18,19,23][j]+' · LED '+[25,26,33][j])+'</span>')+'</div></article>'
 }).join('');
 $('foot').textContent=test?'Peak score every 10 min · Outcomes are simulated':'Manual LEDs · '+s.bins+' forecasts · '+(s.tick?s.us+' µs':'Awaiting inference');
 $('metrics').hidden=!test||manual;
 $('reveal').hidden=manual;
 if(manual)$('foot').textContent='What-if prediction · No known outcome for manual states';
 if(!test)return;
 $('day').value=d;$('prev').disabled=ix===0;$('next').disabled=ix===last;
 $('windowTime').innerHTML='<span>'+clock(ix)+'</span> → '+clock(ix+60)+(m>=1380?' +1d':'');
 $('slider').value=m;$('slider').setAttribute('aria-valuetext',dayName(d)+' '+clock(ix)+' PKT');
 $('fill').style.width=$('cursor').style.left=$('band').style.left=m/14.4+'%';$('band').style.width=Math.min(60,1440-m)/14.4+'%';
 const key=[d,$('sky').value,$('activity').value,$('simPlan').value,version,...overrides].join(':');
 if(chartKey!==key){
  chartKey=key;
  bins=Array.from({length:144},(_,k)=>Math.max(0,...predictAt(d*1440+k*10).filter(a=>!a.on).map(a=>a.val)));
  $('wave').innerHTML=bins.map((v,k)=>{const h=Math.max(3,v*.49);return '<rect x="'+(k*10+2)+'" y="'+(51-h)+'" width="6" height="'+h+'" rx="2" fill="'+(v>=75?'#80ed99':v<5?'#394c3e':'#49885b')+'"/>'}).join('')
 }
 $('reveal').textContent=visible?'Hide outcomes':'Compare outcomes';
 document.querySelectorAll('[data-step]').forEach(b=>b.disabled=ix+Number(b.dataset.step)>last)
}
function move(t){ix=Math.min(last,Math.max(0,t));render()}
$('slider').oninput=e=>move(dayOf(ix)*1440+Number(e.target.value));
$('prev').onclick=()=>move(ix-15);$('next').onclick=()=>move(ix+15);
$('day').onchange=e=>move(Number(e.target.value)*1440+ix%1440);
$('newScenario').onclick=()=>{version++;overrides.fill('auto');visible=false;buildRoutine();render()};
$('reveal').onclick=()=>{visible=!visible;render()};
$('sky').onchange=$('activity').onchange=$('simPlan').onchange=render;
document.querySelectorAll('[data-step]').forEach(b=>b.onclick=()=>move(ix+Number(b.dataset.step)));
$('metrics').onclick=()=>{
 let tp=0,fp=0,fn=0,tn=0;
 const start=dayOf(ix)*1440;
 for(let t=start;t<start+1440;t+=60){
  const predictions=predictAt(t);
  compare(t,predictions).forEach((r,i)=>{if(!r)return;if(predictions[i].yes)r.match?tp++:fp++;else r.match?tn++:fn++})
 }
 const pct=(x,n)=>n?(100*x/n).toFixed(1)+'%':'—';
 openBox('Simulated day · '+dayName(dayOf(ix)),'<p>24 hourly windows · Scenario '+version+'<br>Appliances already on are excluded.</p>'+line('Matching decisions',(tp+tn)+' / '+(tp+tn+fp+fn))+line('Simulated accuracy',pct(tp+tn,tp+tn+fp+fn))+line('Precision',pct(tp,tp+fp))+line('Recall',pct(tp,tp+fn))+line('F1',pct(2*tp,2*tp+fp+fn))+line('Missed / false alarms',fn+' / '+fp)+'<small>Generated outcomes only. Measuring real accuracy requires logged starts after each forecast.</small>')
};
$('info').onclick=()=>openBox('Time simulator','<p>Choose a time today or up to seven days ahead. Each score covers the following hour. Force OFF skips the current session as if you forgot to start it. Force ON assumes the appliance is already in use. Overrides follow the slider until you choose Auto or a new scenario.</p><p>A generated room routine supplies past usage and assumed LED states. Sensor settings apply to the simulated day. The model only receives information through the selected minute.</p><p>Compare outcomes reveals the simulated starts. Changing the scenario generates another routine. Check on ESP32 runs the selected inputs on the board without saving a live event.</p>');
$('details').onclick=()=>{const x=inputs(ix);openBox('Readings',test?line('Simulated time',dayName(dayOf(ix))+' · '+clock(ix))+line('Motion age',Math.round(x[9]*120)+' min')+line('Light',x[8]?'Dark':'Bright')+line('Assumed departure',$('simPlan').value)+line('Generated history','7 days')+names.map((n,j)=>line(n+' · Starts in past day',Math.round(x[16+j*5]*5))).join(''):line('Clock',$('rtc').textContent)+line('D0 / PIR',light+' / '+motion)+line('Stored transitions',edges.join(' · ')))};
function openBox(title,html){$('title').textContent=title;$('body').innerHTML=html;$('dialog').showModal()}
$('close').onclick=()=>$('dialog').close();
const line=(a,b)=>'<div class=row><span>'+a+'</span><b>'+b+'</b></div>';
Object.assign(icons,{
 overview:'<rect x="3" y="3" width="7" height="7" rx="2"/><rect x="14" y="3" width="7" height="7" rx="2"/><rect x="3" y="14" width="7" height="7" rx="2"/><rect x="14" y="14" width="7" height="7" rx="2"/>',
 setup:'<path d="M3 7h5m4 0h9M3 17h9m4 0h5"/><circle cx="10" cy="7" r="2.5"/><circle cx="14" cy="17" r="2.5"/>',
 logs:'<path d="M9 6h12M9 12h12M9 18h12M3 6h1m-1 6h1m-1 6h1"/>',
 download:'<path d="M12 3v12m-5-5 5 5 5-5M4 16v5h16v-5"/>',
 lock:'<rect x="5" y="10" width="14" height="11" rx="3"/><path d="M8 10V7a4 4 0 0 1 8 0v3m-4 4v3"/>'
});
document.querySelectorAll('[data-art]').forEach(el=>el.innerHTML=svg(el.dataset.art));
const nav=[...document.querySelectorAll('nav button')];
function view(id){
 nav.forEach(b=>{
  const active=b.dataset.art===id;
  $(b.dataset.art).hidden=!active;
  if(active)b.setAttribute('aria-current','page');else b.removeAttribute('aria-current')
 });
 if(id==='logs'&&state)drawLog();
 if(id==='setup')updateSetup();
 $('details').hidden=id!=='overview';
 window.scrollTo(0,0)
}
nav.forEach(b=>{b.insertAdjacentText('beforeend',b.dataset.label);b.onclick=()=>view(b.dataset.art)});
let timeout;
function notify(msg){
 clearTimeout(timeout);$('notice').textContent=msg;$('notice').hidden=false;
 timeout=setTimeout(()=>$('notice').hidden=true,2300)
}
function secure(locked){
 document.body.classList.toggle('secured',locked);if(locked)text('connection','Locked');
 document.querySelector('main').inert=locked;document.querySelector('header').inert=locked;
 $('unlockStrip').hidden=!locked;$('lock').hidden=locked;$('pin').value='';
 $('hint').textContent='';
 $(locked?'pin':'lock').focus()
}
let key='',state=null,waiting=false,busy=false,page=0,walkStart=null,epoch=0;
const text=(id,v)=>$(id).textContent=v;
const size=n=>n<1024?n+' B':n<1048576?(n/1024).toFixed(1)+' KiB':(n/1048576).toFixed(2)+' MiB';
function lock(){
 ++epoch;overrides.fill('auto');visible=false;key='';state=null;weights=null;test=false;walkStart=null;
 $('dialog').close();$('notice').hidden=true;
 $('cards').replaceChildren();$('rows').replaceChildren();$('pin').value='';
 secure(true)
}
$('lock').onclick=lock;
async function request(path,params,bytes=false){
 const attempt=epoch,controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),path==='/log'||path==='/archive'?60000:15000);
 try{
  const res=await fetch(path,{method:params?'POST':'GET',headers:{'X-Home-Key':key},body:params?new URLSearchParams(params):undefined,signal:controller.signal,cache:'no-store'});
  if(attempt!==epoch)throw Error('Locked');
  if(res.status===401){lock();text('hint','Incorrect password');throw Error('Incorrect password')}
  if(!res.ok)throw Error(await res.text());
  const result=await (bytes?res.arrayBuffer():res.text());
  if(attempt!==epoch)throw Error('Locked');
  return result
 }finally{clearTimeout(timeout)}
}
$('pin').onkeydown=e=>{if(e.key==='Enter')$('unlock').click()};
$('unlock').onclick=async e=>{
 e.preventDefault();if(waiting||busy)return;
 key=$('pin').value.trim().toUpperCase();$('pin').value='';
 text('hint','Connecting…');await poll()
};
function changeLED(i){act('led',{id:i,on:state.devices[i].on?0:1})}
function allOff(){act('off')}
async function poll(){
 if(!key||waiting||busy)return;
 waiting=true;
 try{
  const fresh=JSON.parse(await request('/status'));
  const first=!state;state=fresh;signal(state);cuts.splice(0,3,...state.devices.map(a=>Math.round(a.threshold*100)));
  if(first){secure(false);view('overview')}
  text('connection','Connected');$('connection').classList.add('ok');
  document.querySelector('main').inert=false;
  if(!test||first||$('subtitle').textContent.startsWith('Connection lost')){const focus=document.activeElement?.matches('[role=switch]')?document.activeElement.getAttribute('aria-label'):null;render();if(focus)document.querySelector('[role=switch][aria-label="'+focus+'"]')?.focus({preventScroll:true})}
  updateSetup();
  if(!$('logs').hidden)drawLog()
 }catch(e){
  if(!key)return;
  if(!state){lock();text('hint','Connection failed. Try again.')}
  else{text('connection','Disconnected');text('subtitle','Connection lost · Readings paused');document.querySelector('main').inert=true}
 }finally{waiting=false}
}
async function task(fn){
 if(busy||!state)return;
 busy=true;
 try{await fn()}catch(e){if(key)notify(e.message)}
 finally{busy=false;poll()}
}
function act(op,extra={}){
 task(async()=>{
  const response=await request('/action',{op,...extra});
  notify(response);
  if(op==='check')text('testState','6/6 passed')
 })
}
$('room').onclick=()=>{test=false;render()};
$('simulate').onclick=async()=>{
 if(!weights){
  await task(async()=>{text('simulate','Loading…');weights=readModel(await request('/model',null,true))});
  text('simulate','Time simulator')
 }
 if(!weights||!state)return;
 test=true;render()
};
$('verify').onclick=()=>task(async()=>{
 const features=inputs(ix),scores=infer(features),label=dayName(dayOf(ix))+' · '+clock(ix);
 const actual=JSON.parse(await request('/verify',{features:features.join(',')}));
 const match=actual.every((v,j)=>Math.abs(v-scores[j])<0.0001);
 openBox('ESP32 · '+label,'<p>Simulated inputs · '+(match?'Scores match':'Scores differ')+'</p>'+
 line('Appliance','ESP32 / Browser')+names.map((n,j)=>line(n,features[13+5*j]?'Already on':(100*actual[j]).toFixed(3)+'% / '+(100*scores[j]).toFixed(3)+'%')).join('')+
 '<small>Read-only inference. No LEDs, alerts or logs changed.</small>')
});
$('plan').onchange=()=>act('departure',{minute:[0,470,580][$('plan').selectedIndex]});
$('sync').onclick=()=>{if(confirm('Sync the RTC to Karachi time and restart the ESP32? Turn off all LEDs first.'))act('rtc',{epoch:Math.floor(Date.now()/1000)})};
$('cover').onclick=()=>act('d');$('bright').onclick=()=>act('b');
$('walk').onclick=()=>{walkStart=state.pulses;updateSetup()};
$('check').onclick=()=>act('check');
function updateSetup(){
 const s=state;
 text('rtc',s.valid?s.time.slice(11):'Check RTC');text('dateLabel',s.valid?s.time.slice(0,10)+' · PKT':'Clock or history unavailable');
 text('ldr',light);text('cal','D0 = '+s.d0+' · '+s.changes+' changes · '+(s.covered>=0?'Covered = '+s.covered:s.dark<0?'Uncalibrated':'Dark = '+s.dark));
 $('bright').disabled=s.covered<0;
 text('pir',motion);text('pulse','OUT = '+s.pir+' · '+s.pulses+' detections');
 $('walk').disabled=!!s.warm;
 if(walkStart!==null&&s.pulses>walkStart){walkStart=null;notify('Motion detected · Walk test passed')}
 text('walk',walkStart===null?'Start walk test':'Waiting for next motion…');
 if(document.activeElement!==$('plan'))$('plan').selectedIndex=[0,470,580].indexOf(s.departure||0);
 text('inference','28 inputs · 3 outputs · '+(s.tick?(s.us/1000).toFixed(3)+' ms':'Awaiting forecast'));
 if(!s.ai)text('testState','Unavailable');
 else if($('testState').textContent!=='6/6 passed')text('testState','Ready');
 text('network',s.ssid+' · '+s.clients+' hotspot clients');
 text('campus',s.stationIP?'Campus IP '+s.stationIP:'Campus Wi-Fi offline');
 text('memory',size(s.heap)+' free · Min '+size(s.minHeap));
 text('uptime','History '+s.days+' d · Uptime '+Math.floor(s.uptime/60)+' min');
 text('last',s.tick||'Waiting for first forecast');
 $('controls').innerHTML=names.map((name,i)=>{
  const a=s.devices[i];
  return '<div class="row deviceRow"><div class=group><span class=icon>'+svg(name)+'</span><div><b>'+name+'</b><small>GPIO '+[18,19,23][i]+' / '+[25,26,33][i]+' · '+a.presses+' presses · '+(a.pressed?'Pressed':'Released')+'</small></div></div><button aria-label="'+name+' LED" aria-pressed="'+!!a.on+'" class="'+(a.on?'accent':'')+'" onclick="changeLED('+i+')">'+(a.on?'On':'Off')+'</button></div>'
 }).join('');
 const alert=s.storage!==1||s.dropped||s.flashUsed>=.8*s.flashTotal&&s.flashTotal;
 nav[2].classList.toggle('bad',!!alert)
}
function signal(s){
 light=s.dark<0?'Uncalibrated':s.dark===s.d0?'Dark':'Bright';
 motion=s.warm?'Ready in '+s.warm+'s':s.pir?'Detected':'Clear';
 edges=s.devices.map(a=>a.edges)
}
let light,motion,edges;
function drawLog(){
 const s=state;
 const ram=s.events.map(raw=>{
  const a=raw.split(','),kind=a[2],type=kind==='forecast'?'f':/^(pir|ldr)_/.test(kind)?'s':/^(web|button)_/.test(kind)?'b':'t';
  return {type,ts:a[1]||'           '+a[0]+'s',v:a.slice(3,8).map(Number),label:kind.replaceAll('_',' ')}
 });
 const used=s.flashUsed,total=s.flashTotal,pending=s.pendingBytes,percent=total?(100*used/total).toFixed(1):null;
 const meter=(label,value,note,width)=>'<article><div class="row minor">'+label+'</div><div class=major>'+value+'</div>'+(width!=null?'<div class=bar><div style="width:'+width+'%"></div></div>':'')+'<small>'+note+'</small></article>';
 $('storageCards').innerHTML=meter('Flash · LittleFS',s.storage<0?'Write error':!s.storage?'RAM only':total?percent+'% used':'Unavailable',total?size(used)+' of '+size(total)+' · '+size(total-used)+' free':'Check flash storage',percent)+
 meter('Recent events · RAM',ram.length+' / '+s.ramLimit,'Waiting to write · '+size(pending),ram.length/s.ramLimit*100)+
 meter('Appliance history · NVS',s.valid?edges.reduce((a,b)=>a+b,0)+' transitions':'Paused',names.map((n,i)=>n+' '+edges[i]).join(' · '),null);
 $('flush').disabled=!s.storage||!pending;$('previous').hidden=!s.archive;
 text('storageNote',(s.storage?'Current CSV '+size(s.currentBytes)+' · Previous '+size(s.archiveBytes):'Export RAM before restart')+(s.dropped?' · '+s.dropped+' dropped':'')+(percent>=80?' · Export soon':''));
 const rows=ram.filter(x=>!$('filter').value||x.type===$('filter').value);
 page=Math.min(page,Math.max(0,Math.ceil(rows.length/7)-1));const start=page*7;
 $('rows').innerHTML=rows.slice(start,start+7).map(r=>'<tr><td title="'+r.ts.slice(0,10)+'">'+r.ts.slice(11)+'</td><td class="'+r.type+'">'+r.label+'</td><td>'+r.v[0]+'</td><td>'+r.v[1]+'</td>'+r.v.slice(2).map(x=>'<td class="'+(x?'ok':'minor')+'">'+(x?'ON':'OFF')+'</td>').join('')+'</tr>').join('')||'<tr><td colspan=7>No matching events</td></tr>';
 $('pageLabel').textContent=rows.length?(start+1)+'–'+Math.min(start+7,rows.length)+' of '+rows.length+' events':'0 events';
 $('olderBack').disabled=!page;$('older').disabled=start+7>=rows.length
}
$('filter').onchange=()=>{page=0;drawLog()};
$('older').onclick=()=>{page++;drawLog()};$('olderBack').onclick=()=>{page--;drawLog()};
$('flush').onclick=()=>act('save');
function download(path){
 task(async()=>{
  const csv=await request(path),link=document.createElement('a');
  link.download='tinyml-'+path.slice(1)+'.csv';
  link.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));link.click();setTimeout(()=>URL.revokeObjectURL(link.href),1500)
 })
}
$('download').onclick=()=>download('/log');$('previous').onclick=()=>download('/archive');
buildRoutine();view('overview');lock();setInterval(poll,1500)
</script></body></html>
)HOME";
