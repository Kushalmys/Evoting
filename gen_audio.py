# Rebuilds web/audio.js (needs espeak-ng and ffmpeg)
import re,json,base64,subprocess
h=open('web/index.html',encoding='utf-8').read()
items={}
for k,_,v in re.findall(r'^(\w\w):\["([^"]+)","([^"]+)"\]',h,re.M):
    for x in v.split('|'): items[k+':'+x]=(k,x)
for k,v in re.findall(r'^(\w\w):"([^"]+)"',h,re.M):
    for x in v.split('|'): items[k+':'+x]=(k,x)
for n,p in re.findall(r'add\("([^"]+)","([^"]*)"',open('election.h',encoding='utf-8').read()):
    items['en:'+n]=('en',n+', '+p)
out={}
for key,(lang,text) in items.items():
    wav=subprocess.run(['espeak-ng','-v',lang,'-s','135','--stdout',text],capture_output=True,check=True).stdout
    mp3=subprocess.run(['ffmpeg','-loglevel','error','-i','pipe:0','-ac','1','-b:a','32k','-f','mp3','pipe:1'],input=wav,capture_output=True,check=True).stdout
    out[key]=base64.b64encode(mp3).decode()
open('web/audio.js','w',encoding='utf-8').write('window.AUDIO='+json.dumps(out,ensure_ascii=False)+';')
print(len(out),'clips',len({k[:2] for k in out}),'languages')
