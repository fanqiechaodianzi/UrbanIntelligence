//成员五负责
// Node.js 20+。服务已启动时可运行 node tests/test_http.mjs 8787
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { randomUUID } from "node:crypto";
const port = Number(process.argv[2] || 8787);
const url = "http://127.0.0.1:"+port;
const key = randomUUID();
const read = name=>JSON.parse(readFileSync(new URL("../data/"+name+".json",import.meta.url),"utf8"));
const get = async path=>{
  const response=await fetch(url+path,{signal:AbortSignal.timeout(5000)});
  assert.equal(response.status,200);
  return response;
};
for(const asset of ["/","/app.js","/style.css","/friends.jpg","/solo.jpg","/tianjin.jpg"]) {
  assert((await (await get(asset)).arrayBuffer()).byteLength>1000);
}
assert.equal((await (await get("/api/places")).json()).length,18);
async function cmd(op,fields={},mode="Single",ok=true){
  const r=await fetch(url+"/api/plan",{method:"POST",
    headers:{"Content-Type":"application/json","X-Weekend-Session":key+"-"+mode,Origin:url},
    body:JSON.stringify({op,...fields}),signal:AbortSignal.timeout(5000)});
  assert.equal(r.status,200);
  const data=await r.json();
  assert.equal(data.success,ok,op+" "+data.warnings.join(" "));
  return data;
}
const request=read("request");
const initial=await cmd("plan",{request,form:{date:request.activityDate}});
assert(!initial.canUndo && !initial.canRedo);
const group=await cmd("plan",{request:read("group")},"Group");
assert.equal(group.plans[0].memberEvaluations.length,2);
await cmd("select",{style:"Relaxed"});
const id="demo:cafe";
await cmd("remove",{id},"Single",false);
await cmd("unlock",{id});
const replacement="demo:yard";
const changed=await cmd("replace",{id,replacement});
assert(changed.form.skip.includes(id) && changed.form.must.includes(replacement));
assert(changed.plans.every(p=>p.stops.some(s=>s.poiId===replacement)));
assert((await cmd("undo")).canRedo);
assert.deepEqual(await cmd("redo"),changed);
await cmd("undo");
const locked=await cmd("lock",{id});
assert(!locked.canRedo);
const swapped=await cmd("replan");
assert(swapped.plans[swapped.activeIndex].stops.some(s=>s.poiId===id));
await cmd("unlock",{id});
const removed=await cmd("remove",{id});
assert(removed.plans.every(p=>p.stops.every(s=>s.poiId!==id)));
assert.deepEqual(await cmd("current",{},"Group"),group);
console.log("PASS: assets, catalog, plan, select, lock, unlock, replace, remove, replan, undo, redo, isolated sessions");
