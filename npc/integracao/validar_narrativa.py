"""Valida estrutura e regras de entrada sem dependências. Executar após extrair."""
import json, itertools
from pathlib import Path
root=Path(__file__).resolve().parent.parent
data=json.loads((root/'narrativa/dialogos_pt_BR.json').read_text())
def entry(npc, flags):
 return next(e['node'] for e in npc['entries'] if set(e['all'])<=flags and not set(e['none'])&flags)
checked=0
for n in data['npcs']:
 q=n['quest']; a=q['accepted_flag']; r=q['completed_flag']; req=[x['event_flag'] for x in q['objectives']]
 flags=[a,r,'guardian_defeated']+req
 for mask in itertools.product([False,True],repeat=len(flags)):
  f={x for x,v in zip(flags,mask) if v}
  expected=('post' if 'guardian_defeated' in f else 'done') if r in f else 'ready' if a in f and set(req)<=f else ('active_late' if 'guardian_defeated' in f else 'active') if a in f else ('first_late' if 'guardian_defeated' in f else 'first')
  assert entry(n,f)==expected
  checked+=1
 for key,node in n['nodes'].items():
  assert node['lines']
  assert node['portrait'] in ['neutral','attentive','solemn']
  for c in node['choices']: assert c['next'] is None or c['next'] in n['nodes']
  for action in node['on_finish']:
   if action['type']=='complete_quest_once':
    assert key=='ready' and set(action['require_all'])==set([a]+req) and action['set_flag']==r
  # Every menu has a path to a normal close; no infinite-choice dead end.
  todo=[key]; seen=set(); close=False
  while todo:
   k=todo.pop()
   if k in seen: continue
   seen.add(k)
   for c in n['nodes'][k]['choices']:
    if c['next'] is None: close=True
    else: todo.append(c['next'])
  assert close
print(f'OK: {checked} conjuntos de flags, referências, retratos e saídas de diálogo.')
