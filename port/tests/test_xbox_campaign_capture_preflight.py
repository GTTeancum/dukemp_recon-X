"""Host-only synthetic preflight. Never writes an accepted native record."""
from xbox_campaign_capture_preflight import ABI,PC,capture_pair,check_release
from test_xbox_campaign_collect import log_payload,keyboard,MENU
import struct
if not __debug__: raise SystemExit("HOLD: source fixture requires assertions")
def packed(words):return struct.pack('<%dI'%len(words),*words)
def kb(a,b):return capture_pair('keyboard',packed(a),packed(b))
def synthetic_tests():
 checks=0
 def ck(v):
  nonlocal checks
  assert v,checks;checks+=1
 def reject(kind,a,b):
  try:capture_pair(kind,a,b)
  except ValueError:return True
  return False
 for kind,magic in ABI.items():
  if kind=='source_log':w=log_payload([MENU])['words']
  else:w=list(magic)+[2]+[0]*(magic[-1]//4-7)
  a=packed(w);b=packed(list(w))
  x=capture_pair(kind,a,b);ck(x['before']==w[:10] if kind=='source_log' else x['before']==w)
  ck(reject(kind,a,b[:-4]))
  bad=w.copy();bad[6]|=1;ck(reject(kind,packed(bad),packed(bad)))
  bad=w.copy();bad[0]^=1;ck(reject(kind,packed(bad),packed(bad)))
  bad=w.copy();bad[-1]^=1;ck(reject(kind,a,packed(bad)))
 for qcode,pc in sorted(PC.items()):
  a=keyboard(seq=4,reports=2);b=keyboard(seq=8,reports=4,down=1,up=1,pc=pc,last_type=1)
  pre=kb(a,a);post=kb(b,b);ack={'return':{},'id':17}
  ck(check_release(pre,post,qcode,17,ack))
  ck(not check_release(pre,post,qcode,18,ack))
  ck(not check_release(pre,post,qcode,17,{'error':{},'id':17}))
  ck(not check_release(pre,post,qcode,17,{'return':{},'id':'17'}))
  for index,value in ((6,4),(7,1),(8,2),(11,0),(12,3),(13,2),(14,0),(15,1),(16,1),(17,0),(18,0),(19,1)):
   x=b.copy();x[index]=value
   ck(not check_release(pre,kb(x,x),qcode,17,ack))
 print('PASS host-only prospective capture payload checks',checks)
 assert checks==729
if __name__=='__main__': synthetic_tests()
