"""Validation-only host adapter for existing named campaign receipt pairs.

No guest acquisition or input. Caller must provide independently acquired
actual reads and an original full transport reply; this cannot establish
their provenance or change the existing campaign acceptance gate.
"""
import struct
from xbox_campaign_collect import LOG,KEY,DIS,POOL,PC,pair,source_log,good_keyboard
ENTRY=(0x454b5544,0x58424f58,0x52544e45,0x54504352,2,96)
ABI={'source_log':LOG,'keyboard':KEY,'display':DIS,'pool':POOL,'entry':ENTRY}
def capture_pair(kind,first,second):
    if kind not in ABI: raise ValueError('unknown existing receipt')
    magic=ABI[kind];size=magic[-1]
    if type(first) is not bytes or type(second) is not bytes or len(first)!=size or len(second)!=size or first!=second:
        raise ValueError('unstable actual receipt pair')
    a=list(struct.unpack('<%dI'%(size//4),first)); b=list(struct.unpack('<%dI'%(size//4),second))
    if kind=='source_log':
        p={'before':a[:10],'words':a,'after':b[:10],'second_words':b}
        source_log(p)
    else:
        p={'before':a,'after':b};pair(p,size//4,magic)
    return p

def check_release(pre,post,qcode,request_id,raw_reply):
    a=pair(pre,20,KEY);b=pair(post,20,KEY)
    if qcode not in PC or type(request_id) is not int or not isinstance(raw_reply,dict) or raw_reply.get('id')!=request_id or type(raw_reply.get('id')) is not int or 'return' not in raw_reply or 'error' in raw_reply:
        return False
    return (good_keyboard(a) and good_keyboard(b) and b[6]>a[6] and a[8:12]==b[8:12]
        and b[12]-a[12]>=2 and b[13]-a[13]==b[14]-a[14]==1 and b[17:19]==[PC[qcode],1])
