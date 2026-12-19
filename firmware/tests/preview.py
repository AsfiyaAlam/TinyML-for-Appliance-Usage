"""Serve the embedded page with synthetic signals only, on the laptop loopback."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer as HTTPServer
from pathlib import Path
from urllib.parse import parse_qs
import json
import time

base = Path(__file__).resolve().parents[2]
page = (base/'firmware/dashboard/page.h').read_text().split('R"HOME(')[1].split(')HOME"')[0]
page = page.replace('Live room', 'Demo room').replace('Live hardware', 'Mock hardware')
devices = [dict(on=0, pressed=0, presses=i, edges=2*i, score=x, threshold=y, alert=0)
           for i,(x,y) in enumerate([(0.624,.79),(.146,.79),(.039,.83)])]
state = dict(ssid="DEMO", clients=1, uptime=192, heap=128000, minHeap=117220,
             time="2026-12-16 18:45:00", valid=1, d0=0, changes=0, dark=1, covered=-1,
             pir=0, warm=0, pulses=0, ai=1, tick="2026-12-16 18:45:00", us=0,
             days=2, bins=9, storage=0, archive=0, ramLimit=48, flashTotal=0, flashUsed=0, pendingBytes=0, devices=devices, events=[])
columns = 'uptime_s,local_time,event,d0,pir,light,charger,kettle,pir_rises,d0_changes,light_score,charger_score,kettle_score,alerts'
start = time.monotonic()


def log(name):
    row = [state['uptime'],state['time'],name,state['d0'],state['pir'],
           *(d['on'] for d in devices),state['pulses'],state['changes'],'','','','']
    state['events'].insert(0,','.join(map(str,row)))
    del state['events'][48:]


class Handler(BaseHTTPRequestHandler):
    def reply(self, status, text, mime='text/plain'):
        data = text if isinstance(text, bytes) else text.encode()
        self.send_response(status)
        self.send_header('Content-Type',mime+'; charset=utf-8')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path=='/':
            return self.reply(200,page,'text/html')
        if self.headers.get('X-Home-Key')!='DEMO':
            return self.reply(401,'Use DEMO for the simulation.')
        if self.path=='/model':
            return self.reply(200,(base/'ml/hostel/model/float.tflite').read_bytes(),'application/octet-stream')
        if self.path=='/status':
            age=int(time.monotonic()-start)
            state['uptime']=192+age
            for key,period in [('d0',4),('pir',7)]:
                bit=age//period%2
                if state[key]!=bit:
                    state[key]=bit
                    if key=='d0': state['changes']+=1
                    elif bit: state['pulses']+=1
                    log(key+('_high' if bit else '_low'))
            return self.reply(200,json.dumps(state),'application/json')
        if self.path=='/log':
            return self.reply(200,'\n'.join([columns,*reversed(state['events'])]),'text/csv')
        self.reply(404,'Unknown route')

    def do_POST(self):
        if self.path not in ('/action','/verify') or self.headers.get('X-Home-Key')!='DEMO':
            return self.reply(401,'Unauthorized')
        data = dict((k,v[0]) for k,v in parse_qs(self.rfile.read(int(self.headers['Content-Length'])).decode()).items())
        if self.path=='/verify':
            import numpy as np
            x = np.array(data['features'].split(','),dtype='f')
            with np.load(base/'ml/hostel/model/weights.npz') as model:
                arrays = list(model.values())
            for w,b in zip(arrays[::2],arrays[1::2]):
                x = x @ w + b
                if x.size!=3:
                    x = np.maximum(x,0)
            return self.reply(200,json.dumps((1/(1+np.exp(-x))).tolist()),'application/json')
        op = data.get('op')
        if op=='led' and data.get('id') in ('0','1','2') and data.get('on') in ('0','1'):
            d=devices[int(data['id'])]
            d['edges']+=int(d['on']!=int(data['on']))
            d['on']=int(data['on'])
        elif op=='departure': state['departure']=int(data['minute'])
        elif op=='off':
            for d in devices: d['on']=0
        elif op=='d': state['covered']=state['d0']
        elif op=='b':
            if state['covered'] in (-1,state['d0']):
                return self.reply(409,'Sample covered and wait for D0 to change.')
            state['dark'],state['covered']=state['covered'],-1
        elif op not in ('rtc','check'):
            return self.reply(409,'Unsupported preview action')
        log('demo_'+op)
        self.reply(200,'Simulated action only')


if __name__=='__main__':
    log('preview_start')
    print('Preview at http://127.0.0.1:8765 · key DEMO',flush=True)
    HTTPServer(('127.0.0.1',8765),Handler).serve_forever()
