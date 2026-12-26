"""Download finished ElevenLabs takes: fetch_voice.py <flow_run_status.json>. Names are matched by session id via assets/voice/manifest.json."""
import json,sys,subprocess,pathlib
root=pathlib.Path(__file__).resolve().parent.parent/'assets/voice'
man=json.loads((root/'manifest.json').read_text(encoding='utf-8'))
data=json.loads(pathlib.Path(sys.argv[1]).read_text(encoding='utf-8'))
by={v['session']:k for k,v in man.items()}
for m in data['media']:
    s=m['url'].split('/content_generation/')[1].split('/')[0]
    if s in by:
        subprocess.run(['curl','-sfL','-o',str(root/(by[s]+'.mp3')),m['url']],check=True)
        man[by[s]].update(generation=m['generation_id'],voice=m['voice']['name'],seconds=m['duration_secs']); print(by[s],m['duration_secs'])
(root/'manifest.json').write_text(json.dumps(man,ensure_ascii=False,indent=1),encoding='utf-8')
