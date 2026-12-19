"""Exercise the simulated dashboard in a temporary Chromium profile."""
from preview import Handler, HTTPServer, devices
from threading import Thread
from urllib.request import Request, urlopen
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess, time, json, base64, os

server=HTTPServer(('127.0.0.1',0),Handler)
Thread(target=server.serve_forever,daemon=True).start()

def call(path, body=None):
    req=Request('http://127.0.0.1:19571/'+path,
                data=None if body is None else json.dumps(body).encode(),
                headers={'Content-Type':'application/json'})
    with urlopen(req,timeout=12) as r:
        return json.load(r)['value']

def js(code):
    return call(session+'execute/sync',dict(script=code,args=[]))

def wait(condition):
    for _ in range(50):
        if js('return '+condition):return
        time.sleep(.1)
    raise AssertionError(condition)

with TemporaryDirectory() as tmp:
    driver=subprocess.Popen([os.getenv('DRIVER','/opt/helium/chromedriver'),'--port=19571'])
    try:
        time.sleep(.5)
        opts=dict(binary=os.getenv('CHROME','/opt/helium/helium'),
                  args=['--headless','--disable-background-networking','--disable-gpu','--no-first-run',
                        '--user-data-dir='+tmp+'/profile'],
                  prefs={'download.default_directory':tmp})
        result=call('session',{'capabilities':{'alwaysMatch':{'goog:chromeOptions':opts}}})
        session='session/'+result['sessionId']+'/'
        time.sleep(4)  # Allow Helium to finish its first-run reload before login.
        call(session+'url',dict(url='http://127.0.0.1:'+str(server.server_port)))
        js("$('pin').value='bad';$('unlock').click()")
        wait("$('hint').textContent==='Incorrect password'")
        js("$('pin').value='demo';$('unlock').click()")
        wait("state && !waiting")
        assert js("return !test && $('cards').innerText.includes('Kettle') && $('cards').innerText.includes('62.4%')")
        js("document.querySelectorAll('[role=switch]')[2].click()")
        wait("state.devices[2].on && !waiting && !busy")
        assert [d['on'] for d in devices]==[0,0,1]
        js("allOff()")
        wait("!state.devices[2].on && !waiting && !busy")
        js("$('simulate').click()")
        wait("test && !busy")
        # Force OFF represents a missed start, not a new OFF edge.
        for j in range(3):
            js(f"move(sessions[{j}].find(([a])=>a>=0)[0]+1)")
            assert js(f"return inputs(ix)[13+5*{j}]===1")
            js(f"const el=$('scenarioState{j}');el.value='off';el.dispatchEvent(new Event('change'))")
            assert js(f"""const j={j}, x=inputs(ix), prior=sessions[j].filter(([a,b])=>b<=ix);
                return x[13+j*5]===0 && Math.abs(x[14+j*5]-Math.min(1,(ix-prior.at(-1)[0])/1440))<1e-7 &&
                    $('metrics').hidden && $('reveal').hidden && overrides.filter(v=>v==='off').length===1""")
            js(f"setOverride({j},'on')")
            assert js(f"return inputs(ix)[13+{j}*5]===1")
            js("clearOverrides()")
        js("move(1380);setOverride(0,'off');move(1381)")
        assert js("return inputs(ix)[13]===0 && $('scenarioState0').value==='off'")
        for w in [1200,860,390,320]:
            call(session+'window/rect',dict(width=w,height=900))
            assert js("return [...document.querySelectorAll('.card')].every(e=>e.scrollWidth<=e.clientWidth)")
        js("$('newScenario').click()")
        assert js("return !manualScenario() && !$('reveal').hidden")
        js("$('slider').value=567;$('slider').dispatchEvent(new Event('input'));$('verify').click()")
        wait("$('dialog').open")
        assert js("return ix===567 && $('body').innerText.includes('Scores match')")
        js("$('close').click();$('reveal').click();$('room').click();$('notice').hidden=true")
        assert [d['on'] for d in devices]==[0,0,0]
        assert js("return !test && state.events.length>0")
        for w in [1200,390]:
            call(session+'window/rect',dict(width=w,height=850 if w==1200 else 900))
            for tab in ['overview','setup','logs']:
                js("document.querySelector('nav [data-art="+tab+"]').click()")
                assert js("return document.documentElement.scrollWidth<=innerWidth")
                assert js("return !$('"+tab+"').hidden")
                Path('/tmp/house-'+tab+str(w)+'.png').write_bytes(base64.b64decode(call(session+'screenshot')))
        js("$('download').click()")
        for _ in range(40):
            if list(Path(tmp).glob('*.csv')):break
            time.sleep(.1)
        assert 'demo_led' in next(Path(tmp).glob('*.csv')).read_text()
        js("$('lock').click()")
        wait("!state && document.querySelector('main').inert && !$('unlockStrip').hidden")
        print('PASS login, LED, all off, layout, tabs, CSV and lock')
    finally:
        if 'session' in globals():
            urlopen(Request('http://127.0.0.1:19571/'+session.rstrip('/'),method='DELETE')).close()
        driver.terminate()
        driver.wait()
        server.shutdown()
