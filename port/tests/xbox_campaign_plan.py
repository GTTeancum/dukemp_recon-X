#!/usr/bin/env python3
"""Observational original route inventory, never executes upstream cheat helpers."""
import argparse, ast, hashlib, json, re
from collections import Counter
from pathlib import Path
PIN="714c2e4258c743141cd1dce707621ead1ba326f2fe2383b5eda2282da16150f4"
OBJECTIVES={"babe","open_lock","take_key","boss","key_of","use_switch","step_in","seconds"}
EXIT_ARITY={"intro":2,"change":3,"finish":3,"won":2,"credits":1}

def require(ok,msg):
    if not ok: raise ValueError(msg)

def build(source):
    raw=source.read_bytes(); digest=hashlib.sha256(raw).hexdigest()
    require(digest==PIN,"upstream route inventory changed; review and repin")
    tree=ast.parse(raw)
    matches=[n for n in tree.body if isinstance(n,ast.Assign) and any(isinstance(x,ast.Name) and x.id=="CAMPAIGN" for x in n.targets)]
    require(len(matches)==1 and isinstance(matches[0].value,ast.List),"campaign syntax")
    rows=[]; totals=Counter(); exits=Counter()
    for ordinal,row in enumerate(matches[0].value.elts,1):
        require(isinstance(row,ast.Tuple) and len(row.elts)==3,"route row")
        name=ast.literal_eval(row.elts[0]); require(isinstance(name,str) and re.fullmatch(r"e[0-9]{2}(?:_intro|p[0-9]{2}_a[0-9]{2}(?:_r[0-9]{2})?)",name),"map name")
        require(isinstance(row.elts[1],ast.List),"objective list")
        types=Counter()
        for item in row.elts[1].elts:
            require(isinstance(item,ast.Tuple) and item.elts and isinstance(item.elts[0],ast.Constant),"objective shape")
            kind=item.elts[0].value;require(kind in OBJECTIVES,"unknown objective")
            types[kind]+=1;totals[kind]+=1
        e=ast.literal_eval(row.elts[2]);require(isinstance(e,tuple) and e and e[0] in EXIT_ARITY and len(e)==EXIT_ARITY[e[0]],"exit shape")
        exits[e[0]]+=1
        rows.append({"ordinal":ordinal,"map":name,"objective_type_counts":dict(sorted(types.items())),"exit_kind":e[0],"next_map":None if e[0]=="credits" else e[-1]})
    require(len(rows)==80 and len({r['map'] for r in rows})==72,"route extent")
    require(rows[0]["map"]=="e01_intro" and rows[-1]["map"]=="e08p03_a03" and rows[-1]["exit_kind"]=="credits","route endpoints")
    require(all(a["next_map"]==b["map"] for a,b in zip(rows,rows[1:])),"route continuity")
    return {"schema":"dukemp-xbox-campaign-plan-v1","source":"port/tests/play.py:CAMPAIGN","source_sha256":digest,"purpose":"observational route inventory only; no source commands or injected game state","route_rows":len(rows),"distinct_maps":len({r['map'] for r in rows}),"exit_counts":dict(sorted(exits.items())),"objective_type_counts":dict(sorted(totals.items())),"checkpoints":rows}

def main():
    p=argparse.ArgumentParser();p.add_argument("--source",type=Path,default=Path(__file__).with_name("play.py"));p.add_argument("--output",type=Path);a=p.parse_args()
    result=json.dumps(build(a.source),sort_keys=True,indent=2)+"\n"
    if a.output:a.output.write_text(result,encoding="utf-8")
    else:print(result,end="")
if __name__=="__main__":main()
