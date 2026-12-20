//成员五负责
// 运行 node tests/test_transport.mjs，比较固定两站在五种方式下的时间并测试撤销重做。
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
const exe=process.argv[2] || (process.platform==='win32' ? 'build/bin/Release/WeekendExplorer.exe' : 'build/bin/WeekendExplorer');
const invoke=(task,input)=>execFileSync(exe,['data/test_poi.csv',task],{input,encoding:'utf8'});
const models={Walk:[4.5,0],Bike:[12,2],Transit:[20,10],Car:[30,5]};
function cost(a,b,mode) {
  const rad=Math.PI/180;
  const h=Math.sin((a.latitude-b.latitude)*rad/2)**2+Math.cos(a.latitude*rad)*Math.cos(b.latitude*rad)*Math.sin((a.longitude-b.longitude)*rad/2)**2;
  const d=2*6371000*Math.asin(Math.sqrt(Math.min(1,Math.max(0,h))));
  if (!d) return 0;
  if(mode==='Auto') mode=d<=1000?'Walk':d<=3000?'Bike':'Transit';
  const [speed,extra]=models[mode];
  return Math.ceil(d*1.3*60/(1000*speed))+extra;
}
for(const name of ['request','group']){
  const request=JSON.parse(readFileSync('data/'+name+'.json','utf8'));
  request.mandatoryPOIIds=['demo:cafe','demo:book'];
  for(const m of request.members) {
    m.availableStartMinute=request.windowStartMinute;
    m.returnToStart=true;
  }
  const commands=[];
  for(const travelMode of ['Auto','Walk','Bike','Transit','Car']){
    const q={...request,travelMode};
    const result=JSON.parse(invoke('-',JSON.stringify(q)));
    const plan=result.plans.find(p=>p.style==='Relaxed');
    const [a,b]=plan.stops;
    assert.equal(plan.stops.length,2);
    assert.equal(b.travelMinutesFromPrevious,cost(a.location,b.location,travelMode));
    for(const m of request.members) {
      const ev=plan.memberEvaluations.find(e=>e.memberId===m.memberId);
      assert.equal(ev.estimatedOutboundMinutes,cost(m.startLocation,a.location,travelMode));
      assert.equal(ev.estimatedReturnMinutes,cost(b.location,m.startLocation,travelMode));
      assert(plan.endMinute+ev.estimatedReturnMinutes<=m.availableEndMinute);
    }
    commands.push({op:'plan',request:q,form:{travelMode}});
    console.log(name,travelMode,'between stops',b.travelMinutesFromPrevious);
  }
  commands.push({op:'undo'},{op:'redo'},{op:'plan',request:{...request,travelMode:'other'}},{op:'current'});
  const history=invoke('--session',commands.map(c=>JSON.stringify(c)).join('\n')+'\n').trim().split('\n').map(x=>JSON.parse(x));
  assert.equal(history[5].form.travelMode,'Transit');
  assert.equal(history[6].form.travelMode,'Car');
  assert.deepEqual(history[6].plans,history[4].plans);
  assert.equal(history[7].success,false);
  assert.deepEqual(history[6],history[8]);
}
console.log('PASS: travel choices, outbound, inter-stop, return, undo, redo and invalid mode');

// 三人同一出发地，个人步行、个人打车、跟随全组骑行。中间路段仍按骑行。
const mixed=JSON.parse(readFileSync('data/group.json','utf8'));
mixed.travelMode='Bike';
mixed.mandatoryPOIIds=['demo:cafe','demo:book'];
mixed.members=['Walk','Car',undefined].map((travelMode,i)=>({
  ...mixed.members[0],memberId:'person-'+i,travelMode,returnToStart:true
}));
function verifyGroup(plans,q){
  assert(plans.length);
  for(const p of plans){
    const first=p.stops[0].location,last=p.stops.at(-1).location;
    const earliest=[];
    for(const member of q.members){
      const mode=member.travelMode || q.travelMode;
      const ev=p.memberEvaluations.find(e=>e.memberId===member.memberId);
      const out=cost(member.startLocation,first,mode);
      const back=member.returnToStart?cost(last,member.startLocation,mode):0;
      assert.equal(ev.estimatedOutboundMinutes,out);
      assert.equal(ev.estimatedReturnMinutes,back);
      earliest.push(member.availableStartMinute+out);
      assert(p.endMinute+back<=member.availableEndMinute);
    }
    assert.equal(p.startMinute,Math.max(q.windowStartMinute,...earliest));
    p.stops.slice(1).forEach((s,i)=>assert.equal(s.travelMinutesFromPrevious,cost(p.stops[i].location,s.location,q.travelMode)));
  }
}
verifyGroup(JSON.parse(invoke('-',JSON.stringify(mixed))).plans,mixed);
const changed=structuredClone(mixed);
changed.travelMode='Transit';
changed.members[0].travelMode='Auto';
changed.members[1].returnToStart=false;
const bad=structuredClone(mixed);
bad.members[1].travelMode='invalid';
const steps=[{op:'plan',request:mixed},{op:'plan',request:changed},{op:'undo'},{op:'redo'},
  {op:'plan',request:bad},{op:'current'},{op:'undo'},{op:'replan'}];
const replies=invoke('--session',steps.map(v=>JSON.stringify(v)).join('\n')+'\n').trim().split('\n').map(s=>JSON.parse(s));
for(const i of [0,2,6,7])verifyGroup(replies[i].plans,mixed);
for(const i of [1,3,5])verifyGroup(replies[i].plans,changed);
assert.equal(replies[4].success,false);
assert.deepEqual(replies[5],replies[3]);
console.log('PASS: per-member commutes, shared legs, meeting time, history and replan');
