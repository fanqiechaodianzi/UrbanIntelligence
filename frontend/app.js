// 地点、规划结果和编辑历史由本机 C++ 程序提供。
const places = [];
// 与 C++ TravelMode.h 共用的出行方式、速度（公里/小时）和额外分钟数。
const transportNames={Auto:"智能安排",Walk:"步行",Bike:"骑行",Transit:"公共交通",Car:"打车/驾车"};
const transportParams={Walk:[4.5,0],Bike:[12,2],Transit:[20,10],Car:[30,5]};
function travelMeters(a,b) {
  const rad=Math.PI/180;
  const h=Math.sin((a.latitude-b.latitude)*rad/2)**2+Math.cos(a.latitude*rad)*Math.cos(b.latitude*rad)*Math.sin((a.longitude-b.longitude)*rad/2)**2;
  return 2*6371000*Math.asin(Math.sqrt(Math.min(1,Math.max(0,h))));
}
function segmentMode(choice,meters) {
  if (choice && choice!=="Auto") return choice;
  return meters<=1000 ? "Walk" : meters<=3000 ? "Bike" : "Transit";
}
function segmentLabel(choice,meters) {
  return meters>0 ? transportNames[segmentMode(choice,meters)] : "";
}
function howTravelWorks(choice,people=[]) {
  const choices=new Set([choice || "Auto",...people.map(p=>p.travelMode).filter(m=>m && m!=="Follow")]);
  const auto=choices.delete("Auto");
  if(auto) ["Walk","Bike","Transit"].forEach(key=>choices.add(key));
  const modes=[...choices];
  const rule=modes.map(mode=>{
    const [speed,extra]=transportParams[mode];
    return transportNames[mode]+"按每小时 "+speed+" 公里"+(extra?"，每段另加 "+extra+" 分钟":"");
  }).join("。");
  return (auto?"智能安排按直线距离分段选择，1 公里以内步行，超过 1 公里到 3 公里骑行，更远乘公共交通。":"")+rule+"。";
}

const origins = [
  { id:"station", name:"天津站", location:{latitude:39.135,longitude:117.209} },
  { id:"center", name:"营口道站", location:{latitude:39.120,longitude:117.195} },
  { id:"culture", name:"文化中心站", location:{latitude:39.086,longitude:117.212} }
];

const interests = {
  Citywalk:"逛老街", CafeBookstore:"咖啡书店", Culture:"看展览", Nature:"逛公园",
  Food:"尝美食", Shopping:"去购物", Entertainment:"找乐子"
};
const categoryNames = {
  Restaurant:"餐厅", Cafe:"咖啡馆", Bookstore:"书店", Shopping:"购物", Park:"公园",
  Museum:"博物馆", Entertainment:"娱乐", HistoricSite:"历史街区", ScenicSpot:"城市风景", Other:"活动"
};
const styles = [
  { id:"Relaxed", name:"轻松型", title:"轻松散步", description:"少一点奔波，多一点停留。" },
  { id:"Balanced", name:"均衡型", title:"刚刚好的周末", description:"把兴趣、时间与移动距离搭配起来。" },
  { id:"Explorer", name:"探索型", title:"多看几个地方", description:"用更多站点探索不同的周末活动。" }
];

const byId = new Map(places.map(place => [place.id, place]));
const toMinutes = value => {
  const [hours, minutes] = value.split(":").map(Number);
  return hours * 60 + minutes;
};
const clock = minute =>
  String(Math.floor(minute / 60)).padStart(2,"0") + ":" + String(minute % 60).padStart(2,"0");

const scoreLabels = ["兴趣覆盖率","兴趣匹配度","交通效率","活动丰富度","出行公平性"];
const weights = {
  Relaxed:  [15,20,35,10,20],
  Balanced: [20,25,20,15,20],
  Explorer: [25,25,10,25,15]
};
const icons = {
  river:'<path d="M2 15q2.5-3 5 0t5 0t5 0t5 0M2 20q2.5-3 5 0t5 0t5 0t5 0M6 11a6 6 0 0 1 12 0M12 1v1M4 4l1 1m14 0 1-1"/>',
  book:'<path d="M12 7Q8 4 2 5v14q6-1 10 2 4-3 10-2V5q-6-1-10 2v14M6 9l2 .5M6 13l2 .5m8-4 2-.5m-2 4.5 2-.5"/>',
  watch:'<circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/>',
  Citywalk: '<path d="M2 21h20M4 21V9l6-5 6 5v12M16 10l4 2v9M8 21v-6h4v6M7 10h.5m4.5 0h.5M18 4v2m-1-1h2"/>',
  CafeBookstore:'<path d="M3 9h14v4a7 7 0 0 1-14 0zM17 10h2a3 3 0 0 1 0 6h-2M3 21h16M7 6c2-2-2-2 0-4m5 4c2-2-2-2 0-4"/>',
  Culture:'<rect x="3" y="4" width="18" height="16" rx="2"/><path d="m3 16 6-6 5 5 3-3 4 4M15 8h.3M6 23h12"/>',
  Nature:'<path d="M3 20h18M9 20v-6m-3-2 3 3 3-3M6 16C1 16 1 10 4 9c-1-8 10-8 10 0 4 2 2 7-2 7M19 3v4m-2-2h4"/>',
  Food:'<path d="M2 12h20a10 10 0 0 1-20 0Zm6 9h8M5 12V9a4 4 0 0 1 8 0v3M8 12V9a1 1 0 0 1 2 0v3m2-6 9-4m-8 6 9-2"/>',
  Shopping:'<path d="M5 8h14l2 13H3L5 8Zm4 2V6a3 3 0 0 1 6 0v4M9 14q3 5 6 0"/>',
  Entertainment:'<path d="m7 22 5-10 5 10M3 12h2m14 0h2M12 3v2M5 5l2 2m12-2-2 2"/><circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="1.5"/>',
  any:'<path d="M10 3q0 9 8 9-8 0-8 9 0-9-8-9 8 0 8-9Zm9-2v6m-3-3h6m-3 13v4m-2-2h4"/>',
  pin:'<path d="M20 10q0 5-8 12-8-7-8-12a8 8 0 1 1 16 0Z"/><circle cx="12" cy="10" r="3"/>',
  date:'<rect x="3" y="5" width="18" height="16" rx="3"/><path d="M7 3v4m10-4v4M3 10h18M7 14h.5M12 14h.5M17 14h.5M7 17h.5M12 17h.5"/>',
  extras:'<path d="M4 7h5m4 0h7M4 17h9m4 0h3"/><circle cx="11" cy="7" r="2.5"/><circle cx="15" cy="17" r="2.5"/>',
  undo:'<path d="m8 4-5 5 5 5M3 9h11a6 6 0 0 1 0 12h-3"/>',
  redo:'<path d="m16 4 5 5-5 5m5-5H10a6 6 0 0 0 0 12h3"/>',
  replan:'<path d="M3 10a9 9 0 0 1 16-4l2 2m0-5v5h-5M21 14a9 9 0 0 1-16 4l-2-2m0 5v-5h5"/>'
};

function initPage() {
  const $ = id => document.getElementById(id);
  // Share one embedded photo across all group views, with the original file as a fallback.
  const friendsPhoto = $("friendsPhoto");
  function useGroupFile() {
    if (!friendsPhoto.src.startsWith("data:")) return;
    const previous = friendsPhoto.src;
    for (const img of [friendsPhoto, $("formPhoto"), $("routePhoto")]) {
      if (img.src === previous) img.src = "friends.jpg";
    }
  }
  friendsPhoto.addEventListener("error",useGroupFile,{once:true});
  if (friendsPhoto.complete && !friendsPhoto.naturalWidth) useGroupFile();
  const sessionKey = crypto.randomUUID();
  const node = (tag, text = "", cls = "") => {
    const el = document.createElement(tag);
    el.className = cls;
    el.textContent = text;
    return el;
  };
  function icon(key) {
    const el = node("span", "", "icon");
    el.setAttribute("aria-hidden","true");
    el.innerHTML = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round">' + icons[key] + '</svg>';
    return el;
  }
  function button(title, fn, cls = "") {
    const b = node("button", title, cls);
    b.type = "button";
    b.onclick = fn;
    return b;
  }
  function nextWeekend() {
    const d = new Date();
    if (d.getDay() === 0 && d.getHours() >= 13) d.setDate(d.getDate()+6);
    else if (d.getDay() === 6 && d.getHours() >= 13) d.setDate(d.getDate()+1);
    else if (d.getDay() !== 0) d.setDate(d.getDate()+6-d.getDay());
    return [d.getFullYear(),String(d.getMonth()+1).padStart(2,"0"),String(d.getDate()).padStart(2,"0")].join("-");
  }
  const mealTypes = {None:"不安排正餐",Flexible:"吃一顿，时间灵活",First:"先吃饭",Middle:"中途吃饭",Last:"最后吃饭"};
  const defaults = () => ({
    date:nextWeekend(), travelMode:"Auto", origin:origins[0].id, start:"13:00", duration:240, back:false,
    interests:[], meal:"None", must:[], skip:[], people:[null,null], names:[]
  });
  const session = () => ({draft:defaults(), current:null});
  const sessions = {Single:session(), Group:session()};
  let mode = "Single", screen = "welcome", tick = 0;
  const state = () => sessions[mode];
  const group = () => mode === "Group";
  const origin = id => origins.find(item => item.id === id) || byId.get(id);
  const titleFor = id => byId.get(id)?.name || id;
  const sheet = $("sheet");
  const fields = $("fields");
  const defaultName = i => i ? "朋友 " + i : "我";
  // 称呼只用于显示，恢复共同安排时保留名字，成员编号始终不变。
  const personName = (d,i) => d.names?.[i]?.trim() || defaultName(i);
  const personalDefaults = d => ({origin:d.origin,
    back:d.back, interests:[], preferred:[]});
  const screens = ["welcome","modes","request","results"];
  function display(next) {
    if (sheet.open) sheet.close();
    ++tick;
    if (next === "results" && !state().current) next = "request";
    screen = next;
    $("requestForm").inert = $("results").inert = false;
    $("journey").hidden = next === "welcome";
    screens.forEach(id => { $(id).hidden = id !== next; });
    $("modeTag").hidden = next === "modes";
    $("backLabel").textContent = {modes:"返回封面", request:"返回上一步", results:"修改条件"}[next] || "";
    if (next === "request") {
      $("formError").hidden = true;
      $("generateButton").disabled = false;
      renderForm();
    }
    if (next === "results") {
      state().draft = structuredClone(state().current.settings);
      renderResult();
    }
    $({welcome:"enterWeekend",modes:"mode-title",request:"request-title",results:"results-title"}[next]).focus({preventScroll:true});
    window.scrollTo(0,0);
  }
  function visit(next) {
    history.pushState({screen:next,mode},"","#"+next);
    display(next);
  }
  history.replaceState({screen,mode},"","#welcome");
  window.addEventListener("popstate", e => {
    mode = e.state?.mode === "Group" ? "Group" : "Single";
    display(screens.includes(e.state?.screen) ? e.state.screen : "welcome");
  });
  $("journeyBack").onclick = () => history.back();
  $("enterWeekend").onclick = () => visit("modes");
  $("chooseSolo").onclick = () => { mode = "Single"; visit("request"); };
  $("chooseGroup").onclick = () => { mode = "Group"; visit("request"); };
  $("resume").onclick = () => { state().draft = structuredClone(state().current.settings); visit("results"); };
  $("modeTag").textContent = "C++ 本地规划";

  function choices(target, selected, large=false) {
    target.replaceChildren();
    const names = {...interests, any:"随心逛逛"};
    const refresh = () => Array.from(target.children).forEach(b =>
      b.setAttribute("aria-pressed", b.dataset.key === "any" ? !selected.length : selected.includes(b.dataset.key)));
    Object.entries(names).forEach(([key,name]) => {
      const b = button(name, () => {
        if (key === "any") selected.splice(0);
        else if (selected.includes(key)) selected.splice(selected.indexOf(key),1);
        else selected.push(key);
        refresh();
      }, large ? "tile" : "pill");
      b.dataset.key = key;
      if (large) b.prepend(icon(key));
      target.append(b);
    });
    refresh();
  }
  function dateLabel(s) {
    const d = new Date(s + "T12:00");
    return (d.getMonth()+1) + "月" + d.getDate() + "日 周" + "日一二三四五六"[d.getDay()];
  }
  // 直接放在时间、出发地下一行，默认智能选择。多人共用一次选择。
  const transport=node("fieldset","","travel-picker");
  const transportTitle=node("legend","出行方式");
  const options=node("div","","travel-options");
  transport.append(transportTitle,options);
  const travelChoices=Object.entries(transportNames).map(([value,label])=>{
    const radio=node("input");
    radio.type="radio";
    radio.name="travelMode";
    radio.value=value;
    radio.onchange=()=>{if(radio.checked) state().draft.travelMode=value;};
    const option=node("label");
    option.append(radio,node("span",label));
    options.append(option);
    return radio;
  });
  $("when").after(transport);
  function renderForm() {
    const d = state().draft;
    $("formPhoto").src = group() ? friendsPhoto.src : "solo.jpg";
    $("district").replaceChildren(icon("pin"),group() ? "天津 · 海河" : "天津 · 五大道");
    $("quote").textContent = group() ? "同一条路，有人同行，就多了几段故事。" : "走慢一点，把时间留给自己。";
    $("selectedMode").textContent = group() ? "一群人的周末" : "一个人的周末";
    $("request-title").textContent = group() ? "大家想一起做什么？" : "这次，想做点什么？";
    choices($("interestChoices"),d.interests,true);
    transportTitle.replaceChildren("出行方式");
    if(group()) transportTitle.append(node("small","集合后一起出行"));
    travelChoices.forEach(r=>r.checked=r.value===(d.travelMode || "Auto"));
    $("groupFields").hidden = !group();
    $("less").disabled = d.people.length <= 2;
    $("count").textContent = d.people.length + " 人同行";
    const custom = d.people.filter((p,i)=>p || d.names?.[i]?.trim()).length;
    $("personal").textContent = custom ? custom + " 人已单独设置" : "有人安排不同？";
    $("timing").replaceChildren(icon("date"), dateLabel(d.date) + " · " + d.start + " · " + d.duration/60 + " 小时");
    const loc = node("span",origin(d.origin).name + "出发" + (d.back ? "，需返回" : ""));
    loc.prepend(icon("pin"));
    $("timing").append(loc);
    const extra = [d.meal!=="None" && mealTypes[d.meal],d.must.length && "必去 "+d.must.length+" 处",d.skip.length && "避开 "+d.skip.length+" 处"].filter(Boolean);
    $("preferences").replaceChildren(icon("extras"), extra.join(" · ") || "用餐、必去和不想去的地方");
    $("extraLabel").textContent = extra.length ? "修改" : "选填";
    $("resume").hidden = !state().current;
  }
  $("more").onclick = () => { state().draft.people.push(null); renderForm(); };
  $("less").onclick = () => {
    const d = state().draft;
    const list = d.people;
    if (list.length <= 2) return;
    const removeLast = () => {
      list.pop();
      if (d.names) d.names.splice(list.length);
      renderForm();
    };
    if (list.at(-1) || d.names?.[list.length-1]?.trim()) {
      openSheet("移除" + personName(d,list.length-1) + "？", removeLast, "确认移除");
      fields.append(node("p","这位朋友的单独设置也会移除。"));
    } else removeLast();
  };

  // All dialogs edit a draft. Closing without saving leaves the trip untouched.
  function openSheet(title, save, action = "完成") {
    $("sheetTitle").textContent = title;
    $("save").textContent = action || "";
    $("save").hidden = !action;
    $("editError").textContent = "";
    fields.replaceChildren();
    $("editForm").onsubmit = e => {
      e.preventDefault();
      if (!action) return;
      try { save(); sheet.close(); }
      catch (err) { $("editError").textContent = err.message; }
    };
    if (!sheet.open) sheet.showModal();
    sheet.scrollTop = 0;
  }
  $("closeSheet").onclick = () => sheet.close();
  sheet.onclick = e => { if(e.target === sheet) sheet.close(); };
  function field(parent, label, model, key, options, change) {
    const el = node("label",label,"field");
    const input = node(typeof options === "string" ? "input" : "select");
    if (typeof options === "string") input.type = options;
    else Object.entries(options).forEach(([k,v]) => input.add(new Option(v,k)));
    input.required = key !== "place";
    input.value = model[key];
    input.oninput = () => {
      model[key] = typeof model[key] === "number" ? Number(input.value) : input.value;
      $("editError").textContent = "";
      if (change) change();
    };
    el.append(input);
    parent.append(el);
    return input;
  }
  function check(parent, label, model, key, change) {
    const el = node("label","","check-line");
    const input = node("input");
    input.type = "checkbox";
    input.checked = model[key];
    input.onchange = () => { model[key] = input.checked; if (change) change(); };
    el.append(input,label);
    parent.append(el);
  }
  function originField(parent, label, model) {
    const wrap = node("div", "", "field");
    wrap.append(node("span", label));

    // 创建搜索框
    const search = node("input");
    search.type = "search";
    search.placeholder = "搜索学校、商场、景点等";
    search.setAttribute("aria-label", label + "搜索");

    // 创建地点选择菜单
    const select = node("select");
    select.required = true;
    select.setAttribute("aria-label", label);

    function renderOptions() {
        const keyword = search.value.trim().toLowerCase();

        // 保留原来的三个常用地点，并加入真实 POI
        const candidates = [...origins, ...places].filter(p =>
            p.location &&
            Number.isFinite(p.location.latitude) &&
            Number.isFinite(p.location.longitude) &&
            (
                p.name.toLowerCase().includes(keyword) ||
                (p.address || "").toLowerCase().includes(keyword)
            )
        );

        // 保留当前已选择的地点
        const current = origin(model.origin);

        // 每次最多展示50条，避免下拉框过于庞大
        const results = new Map();

        if (current) {
            results.set(current.id, current);
        }

        candidates.slice(0, 50).forEach(p => {
            results.set(p.id, p);
        });

        select.replaceChildren();

        results.forEach(p => {
            const detail = p.address ||
                (byId.has(p.id) ? p.id : "");

            const option = new Option(
                p.name + (detail ? " · " + detail : ""),
                p.id
            );

            select.add(option);
        });

        select.value = model.origin;
    }

    // 根据用户输入实时筛选地点
    search.oninput = renderOptions;

    search.onkeydown = e => {
        if (e.key === "Enter") e.preventDefault();
    };

    // 用户选择地点后保存真实地点ID
    select.onchange = () => {
        model.origin = select.value;
    };

    wrap.append(search, select);
    parent.append(wrap);

    renderOptions();
}
  $("when").onclick = () => {
    const d = structuredClone(state().draft);
    openSheet(group() ? "大家的出发安排" : "什么时候出发？", () => {
      if (toMinutes(d.start)+d.duration > 1440) throw Error("行程会跨天，试试早点出发或少玩一会儿。");
      state().draft = d;
      renderForm();
    });
    const grid = node("div","","form-grid");
    fields.append(grid);
    field(grid,"日期",d,"date","date");
    originField(grid, "从哪里出发", d);
    field(grid,"最早出发",d,"start","time");
    field(grid,"能玩多久",d,"duration",Object.fromEntries([60,90,120,180,240,300,360,480].map(n => [n,n/60+" 小时"])));
    check(fields,"结束后回到出发地",d,"back");
    if (group()) fields.append(node("p","填大家最早能出发的时间。我们会按各自路程倒推出发时间，方便一起到达。","hint"));
  };
  $("personal").onclick = () => {
    const draft = structuredClone(state().draft);
    const selected = {index:0};
    openSheet("单独安排",() => { state().draft = draft; renderForm(); });
    const body = node("div","","personal-options");
    draft.names = draft.people.map((_,i) => draft.names?.[i]?.trim() || "");
    const names = Object.fromEntries(draft.people.map((_,i) => [i,personName(draft,i)]));
    const select = field(fields,"选一位同行人",selected,"index",names,renderPerson);
    fields.append(body);
    function renderPerson() {
      const i = selected.index;
      body.replaceChildren();
      const nickname = field(body,"怎么称呼（选填）",draft.names,i,"text",()=>{
        select.options[i].textContent = personName(draft,i);
      });
      nickname.required = false;
      nickname.placeholder = defaultName(i);
      nickname.maxLength = 16;
      nickname.autocomplete = "off";
      const saved=draft.people[i];
      const shared=!saved || saved.onlyTravel;
      const p=shared ? personalDefaults(draft) : saved;
      p.travelMode=saved?.travelMode || "Follow";
      const common=transportNames[draft.travelMode || "Auto"];
      field(body,"个人交通方式",p,"travelMode",{Follow:"跟随大家（"+common+"）",...transportNames},()=>{
        // 单独选交通方式时，不固定出发地、返程勾选或个人兴趣。
        if(shared) draft.people[i]=p.travelMode==="Follow" ? null : {onlyTravel:true,travelMode:p.travelMode};
      });
      body.append(node("p","仅用于前往首站和返程。集合后"+(draft.travelMode==="Auto"?"由系统按距离安排交通方式。":"统一选择「"+common+"」。"),"personal-hint"));
      const flip=()=>{ draft.people[i]=shared ? p : null; renderPerson(); };
      if (shared) {
        body.append(button("另设出发地、返程和兴趣",flip,"link"));
        return;
      }
      originField(body, "出发地", p);
      check(body,"结束后回到出发地",p,"back");
      const wrap = node("div","","pills");
      body.append(node("p","个人兴趣（可选）","hint"),wrap);
      choices(wrap,p.interests);
      const fav = {place:p.preferred[0] || ""};
      field(body,"特别想去（尽量安排）",fav,"place",{"":"都可以",...Object.fromEntries(places.filter(place => !draft.skip.includes(place.id)).map(place=>[place.id,place.name]))},()=>{p.preferred=fav.place?[fav.place]:[];});
      body.append(button("恢复为大家的安排",flip,"link reset"));
    }
    select.value = "0";
    renderPerson();
  };
  $("extra").onclick = () => {
    const d = structuredClone(state().draft);
    openSheet("用餐和地点偏好",()=>{ state().draft=d; renderForm(); });
    field(fields,"吃饭怎么安排？",d,"meal",mealTypes);
    const tabs = node("div","","switch");
    const search = node("input","","search");
    search.type = "search";
    search.placeholder = "搜地点，或直接点选";
    search.setAttribute("aria-label","搜索地点");
    const list = node("div","","place-list");
    let filter = "must";
    function render() {
      Array.from(tabs.children).forEach((b,i)=>{
        const key = i ? "skip" : "must";
        b.textContent = (i ? "不想去" : "一定要去") + (d[key].length ? " · "+d[key].length : "");
        b.setAttribute("aria-pressed", filter===key);
      });
      list.replaceChildren();
      const other = filter==="must" ? "skip" : "must";
      const catalog = new Map([...d.skip,...d.must,...places.map(p=>p.id)].map(id=>[id,titleFor(id)]));
      for (const [id,name] of catalog) {
        if (!name.includes(search.value.trim())) continue;
        const on = d[filter].includes(id);
        const b = button(name,()=>{
          if(on) d[filter].splice(d[filter].indexOf(id),1);
          else d[filter].push(id);
          render();
          Array.from(list.children).find(el=>el.dataset.id===id)?.focus({preventScroll:true});
        },"place");
        b.dataset.id = id;
        b.disabled = d[other].includes(id);
        b.setAttribute("aria-pressed",on);
        b.append(node("span",b.disabled ? (filter==="must" ? "已排除" : "已必去") : on ? "✓" : "+"));
        list.append(b);
      }
      if(!list.children.length) list.append(node("p","没找到这个地点，换个关键词试试。","hint"));
    }
    for (const k of ["must","skip"]) tabs.append(button("",()=>{filter=k;search.value="";render();list.scrollTop=0;}));
    search.oninput = render;
    search.onkeydown = e=>{if(e.key==="Enter")e.preventDefault();};
    fields.append(tabs,search,list);
    render();
  };

  function makeRequest(d) {
    const start = toMinutes(d.start);
    const end = start + d.duration;
    const members = (group() ? d.people : [null]).map((custom,i) => {
      const p = !custom || custom.onlyTravel ? d : custom;
      const from = origin(p.origin);
      return {memberId:i ? "member-"+i : "A", displayName:personName(d,i), startLocationName:from.name,
        startLocation:from.location, availableStartMinute:start, availableEndMinute:end,
        ...(custom?.travelMode && custom.travelMode!=="Follow" ? {travelMode:custom.travelMode} : {}),
        interests:custom && !custom.onlyTravel ? p.interests : group() ? [] : d.interests, preferredPOIIds:(custom?.preferred || []).filter(id => !d.skip.includes(id)),
        returnToStart:p.back};
    });
    return {mode, travelMode:d.travelMode || "Auto", activityDate:d.date, windowStartMinute:start,windowEndMinute:end, mealTiming:d.meal,
      mandatoryPOIIds:d.must, excludedPOIIds:d.skip,sharedInterests:group()?d.interests:[],allowDiscovery:true,members};
  }


  const activePlan = snapshot => snapshot.data.plans[snapshot.data.activeIndex];
  async function command(op,args={},message="") {
    const s=state();
    if (s.pending) return;
    const editing=screen==="results";
    const busy=editing ? $("results") : $("requestForm");
    const feedback=editing ? $("planLive") : $("formError");
    const token=++tick;
    feedback.classList.remove("error");
    feedback.textContent="正在规划…";
    feedback.hidden=false;
    busy.inert=s.pending=true;
    try {
      const response=await fetch("/api/plan", {
        method:"POST",
        headers:{"Content-Type":"application/json","X-Weekend-Session":sessionKey+"-"+mode},
        body:JSON.stringify({op,...args})
      });
      if (!response.ok) throw Error("本地服务不可用，请重新运行 start_demo.bat。");
      const data=await response.json();
      if (!data.success) throw Error(data.warnings.join(" ") || "无法生成可行行程。");
      const active=data.plans[data.activeIndex].style;
      s.current={settings:data.form,data,active};
      s.draft=structuredClone(data.form);
      if(token!==tick) {
        if(s===state() && screen==="results") renderResult();
        return;
      }
      if(editing) renderResult(message);
      else visit("results");
    } catch(err) {
      if(token===tick) {
        feedback.textContent=err instanceof TypeError ? "连接中断，请检查本地服务后刷新页面。" :
          err.message+(s.current?" 原方案已保留。":"");
        feedback.classList.add("error");
      }
    } finally {
      s.pending=false;
      if(token===tick) busy.inert=false;
    }
  }
  $("undo").onclick=()=>command("undo",{},"已撤销上一步。");
  $("redo").onclick=()=>command("redo",{},"已恢复上一步。");
  $("replan").onclick=()=>command("replan",{},"已换一条路线。");
  ["undo","redo","replan"].forEach(key=>$(key).prepend(icon(key)));
  $("requestForm").onsubmit=e=>{
    e.preventDefault();
    const form=structuredClone(state().draft);
    return command("plan",{request:makeRequest(form),form});
  };

  function editStop(stop) {
    const current=state().current;
    const d=current.settings;
    const id=stop.poiId;
    const name=stop.poiName || titleFor(id);
    const locked=d.must.includes(id);
    openSheet(name,null,null);
    const apply=(op,message,replacement)=>{
      sheet.close();
      return command(op,{id,replacement},message);
    };
    fields.append(button(locked ? "解除必去" : "锁定为必去",()=>
      locked ? apply("unlock","已解除必去，可以替换或删除这一站。") :
               apply("lock","已锁定"+name+"，重新规划时会保留。"),"soft"));
    if(locked) {
      fields.append(node("p","这站已设为必去。先解除必去，就能替换或删除。","hint"));
      return;
    }
    fields.append(button("删除这一站",()=>apply("remove","已排除"+name+"，并重新安排了时间。"),"soft danger"),
      node("p","换成同类地点并设为必去","hint"));
    const replacements=places.filter(p=>p.category===stop.poiCategory && !d.skip.includes(p.id) &&
      !activePlan(current).stops.some(x=>x.poiId===p.id));
    if(!replacements.length) fields.append(node("p","暂时没有其他可选的同类地点。","hint"));
    for(const p of replacements) fields.append(button(p.name+"  →",()=>
      apply("replace","已换成"+p.name+"，并设为必去。",p.id),"place"));
  }

  function showScore(plan,style) {
    openSheet("评分依据",null,null);
    const summary=node("div","","score-summary");
    summary.append(node("span",style.name+" · 行程匹配度"),node("strong",Math.round(plan.totalScore)+" 分"));
    fields.append(summary);
    for (const line of plan.explanations) fields.append(node("p",line,"hint"));
    const table=node("table","","score-table");
    table.setAttribute("aria-label",style.name+"评分权重");
    const body=table.createTBody();
    scoreLabels.forEach((label,i)=>{
      body.insertRow().append(node("th",label),node("td",weights[style.id][i]+"%"));
    });
    fields.append(table,node("p","五项按权重相加，正餐偏离常规时段时最多扣 10 分。","hint"));
  }

  // Use the actual stops in visit order. Unknown POIs fall back to their names.
  const moments = {
    "demo:cafe":"在意风区喝杯咖啡", "demo:yard":"在小院喝杯咖啡",
    "demo:river":"去海河吹吹风", "demo:wheel":"去看天津之眼",
    "demo:book":"去滨江道挑本书", "demo:books":"去河边翻几页书",
    "demo:avenue":"漫步五大道", "demo:italy":"逛逛意式风情区",
    "demo:museum":"去天津博物馆看展", "demo:natural":"去自然博物馆探秘",
    "demo:park":"去水上公园散步", "demo:garden":"去睦南公园走走",
    "demo:mall":"逛逛和平路", "demo:shop":"逛逛滨江道",
    "demo:snacks":"去西北角尝小吃", "demo:market":"去古文化街找小吃",
    "demo:meal":"在意风区吃顿饭", "demo:bistro":"在五大道吃顿饭"
  };
  const artwork = {Cafe:"CafeBookstore",Bookstore:"book",Restaurant:"Food",Museum:"Culture",
    Shopping:"Shopping",Park:"Nature",ScenicSpot:"river",HistoricSite:"Citywalk",Entertainment:"Entertainment"};
  const stopName = stop=>stop.poiName || titleFor(stop.poiId);
  // 使用当前方案返回的个人通勤时间，与调度结果保持一致。
  function travelSummary(plan,d) {
    const evaluations=new Map((plan.memberEvaluations || []).map(e=>[e.memberId,e]));
    const people=makeRequest(d).members.map(m=>{
      const estimate=evaluations.get(m.memberId);
      const goVia=segmentLabel(m.travelMode || d.travelMode,travelMeters(m.startLocation,plan.stops[0].location));
      const backVia=segmentLabel(m.travelMode || d.travelMode,travelMeters(plan.stops.at(-1).location,m.startLocation));
      return {...m,goVia,backVia,out:estimate?.estimatedOutboundMinutes,back:estimate?.estimatedReturnMinutes};
    });
    const start=toMinutes(d.start);
    const longest=plan.startMinute-start;
    const varied=people.some(p=>Number.isFinite(p.out) && p.out!==longest);
    const returning=people.filter(p=>p.returnToStart && Number.isFinite(p.back));
    const maxBack=Math.max(0,...returning.map(p=>p.back));
    const first=stopName(plan.stops[0]);
    const meta=$("routeMeta");
    const time=node("span",group() && varied ? "分别出发" : d.start+" 出发","out-leave");
    const via=node("span",longest ? (varied?"最长约 ":"约 ")+longest+" 分钟" : "已在首站","out-via");
    if(longest && !varied && people.every(p=>p.goVia===people[0].goVia)) via.prepend(node("span",people[0].goVia,"via-mode"));
    const meet=node("span",clock(plan.startMinute)+(group()?" 集合":" 到首站"),"out-meet");
    const info=button(group()?"出发安排":"路程估算",()=>{
      openSheet(group()?"各自出发时间":"路程估算",null,null);
      fields.append(node("p",clock(plan.startMinute)+"  "+(group()?first+"集合":"到达"+first),"travel-meet"));
      for(const p of people) {
        const row=node("div","","traveler");
        const label=node("div","","traveler-head");
        label.append(node("strong",p.displayName+" · "+p.startLocationName));
        if(Number.isFinite(p.out)) label.append(node("span","去程"+p.goVia+"约 "+p.out+" 分钟"));
        row.append(label);
        if(Number.isFinite(p.out)) {
          if (group()) {
            // 后端已保证集合时刻不早于任何人的最早到达时刻。
            const leave = plan.startMinute - p.out;
            const line = node("p");
            line.append(node("strong","建议 "+clock(leave)+" 出发")," · 预计 "+clock(plan.startMinute)+" 到达");
            row.append(line);
          } else {
            row.append(node("p",d.start+" 出发 → "+clock(start+p.out)+" 到达"));
          }
        } else row.append(node("p","暂无个人去程估算"));
        if(p.returnToStart && Number.isFinite(p.back)) {
          row.append(node("p",clock(plan.endMinute)+" "+p.backVia+"返程 → "+clock(plan.endMinute+p.back)+" 返回出发地（约 "+p.back+" 分钟）"));
        } else if(p.returnToStart) row.append(node("p","暂无个人返程估算"));
        else if(returning.length) row.append(node("p","不安排返程"));
        fields.append(row);
      }
      const note=node("details","","travel-method");
      note.append(node("summary","路程时间怎么算？"),
        node("p",howTravelWorks(d.travelMode,people)),
        node("p","按直线距离的 1.3 倍估算路程，时间向上取整到分钟。仅供行程规划参考，不含实时路况。"));
      fields.append(note);
    },"link travel-more");
    info.setAttribute("aria-haspopup","dialog");
    meta.replaceChildren(time,via,meet,info);
    const end=node("div","","trip-end");
    const finish=node("span","","trip-finish");
    finish.append(icon("watch"),clock(plan.endMinute)+" "+(group()?"活动结束":"结束"));
    if(plan.bufferMinutes) finish.append(node("small","含 "+plan.bufferMinutes+" 分钟预留"));
    end.append(finish);
    if(returning.length) {
      const home=clock(plan.endMinute+maxBack);
      const different=returning.some(p=>p.back!==maxBack);
      const who=group() && returning.length<people.length ? returning.length+" 人" : "";
      const sameMode=returning.every(p=>p.backVia===returning[0].backVia);
      const duration=who+(sameMode?returning[0].backVia:"")+"返程"+(different?"最长":"")+"约 "+maxBack+" 分钟";
      end.append(node("span",duration+" · "+(different?"最晚 ":"")+home+" 回到"+(group()?"出发地":returning[0].startLocationName),"trip-home"));
    }
    return end;
  }
  function routeCover(plan,d,style) {
    const stops = plan.stops;
    const first = stops[0];
    const second = style.id==="Explorer" && stops.length>2 ? stops.at(-1) : stops.slice(1).find(s=>s.poiCategory!==first.poiCategory) || stops[1];
    const heading = $("results-title");
    const phrase = stop=>moments[stop.poiId] || "去"+stopName(stop);
    heading.replaceChildren(node("span",phrase(first)+(second ? "，" : "")));
    if(second) heading.append(node("span","再"+phrase(second)));
    if(style.id==="Relaxed" && first.poiId==="demo:cafe" && second?.poiId==="demo:river"){
      heading.replaceChildren(node("span","喝完咖啡，"),node("span","沿海河慢慢走"));
    }
    const river = stops.some(s=>["demo:river","demo:wheel","demo:books"].includes(s.poiId));
    $("routePhoto").src = river ? "tianjin.jpg" : group() ? friendsPhoto.src : "solo.jpg";
    $("resultSubtitle").textContent = dateLabel(d.date)+"  ·  "+(group()? d.people.length+" 人同行" : origin(d.origin).name+"出发");
    $("resultSubtitle").append("  ·  "+stops.length+" 站  ·  "+(group() && d.people.some(p=>p?.travelMode && p.travelMode!=="Follow") ? "站间" : "")+transportNames[d.travelMode || "Auto"]);
    const score = $("scoreLink");
    score.textContent = "匹配度 "+Math.round(plan.totalScore)+" 分";
    score.setAttribute("aria-label",score.textContent+"，查看评分依据");
    score.onclick = ()=>showScore(plan,style);
  }

  function renderResult(message="") {
    const {data:result,settings:d,active} = state().current;
    $("undo").disabled = !result.canUndo;
    $("redo").disabled = !result.canRedo;
    $("planLive").classList.remove("error");
    $("planLive").textContent = message;
    Array.from($("styleTabs").children).forEach(button => {
      button.disabled = !result.plans.some(p => p.style === button.dataset.style);
      const selected = active === button.dataset.style;
      button.setAttribute("aria-selected", String(selected));
      button.tabIndex = selected ? 0 : -1;
    });
    const panel = $("planPanel");
    panel.replaceChildren();
    const plan = activePlan(state().current);
    panel.setAttribute("aria-labelledby", "tab-" + active);
    const style = styles.find(item => item.id === plan.style);
    routeCover(plan,d,style);
    const timeline = node("ol", "", "timeline");
    timeline.setAttribute("aria-label","路线和到达时间");
    timeline.style.setProperty("--stops",plan.stops.length);
    timeline.classList.toggle("many",plan.stops.length>=4);
    timeline.classList.toggle("long-route",plan.stops.length>5);
    plan.stops.forEach((stop,i)=>{
      const li = node("li");
      const kind = stop.poiId==="demo:wheel" ? "Entertainment" :
        stop.poiId==="demo:market" || stop.poiId==="demo:snacks" ? "Food" : artwork[stop.poiCategory] || "pin";
      const stamp = node("div","","stamp "+kind);
      stamp.append(icon(kind));
      const body = node("div","","stop-body");
      const name = stopName(stop);
      const title = node("strong",name);
      if(d.must.includes(stop.poiId)) title.append(node("small","必去","locked"));
      const time = node("time",clock(stop.arrivalMinute)+"–"+clock(stop.departureMinute),"stop-time");
      const stay = node("span",(stop.type==="Meal" ? "用餐 " : "停留 ")+stop.stayMinutes+" 分钟","stay");
      body.append(title,time,stay);
      const edit = button("调整",()=>editStop(stop),"adjust");
      edit.setAttribute("aria-label","调整"+name);
      li.append(stamp,body,edit);
      const next = plan.stops[i+1];
      if (next) {
        const hop = node("span","","hop");
        const how=segmentLabel(d.travelMode,next.distanceFromPreviousMeters);
        if(how) hop.append(node("b",how));
        hop.append(node("small","路上约 "+next.travelMinutesFromPrevious+" 分钟"));
        li.append(hop);
      }
      timeline.append(li);
    });
    panel.append(timeline,travelSummary(plan,d));
    const notes = node("div", "", "notes");
    result.warnings.forEach(line => notes.append(node("p", line)));
    if (notes.children.length) panel.append(notes);
  }

  styles.forEach(style => {
    const tab = node("button", style.name);
    tab.type = "button";
    tab.id = "tab-" + style.id;
    tab.dataset.style = style.id;
    tab.setAttribute("role", "tab");
    tab.setAttribute("aria-controls", "planPanel");
    tab.addEventListener("click", () => { command("select",{style:style.id}); });
    $("styleTabs").append(tab);
  });

  $("styleTabs").addEventListener("keydown", event => {
    const available = Array.from($("styleTabs").children).filter(button => !button.disabled);
    const from = available.indexOf(event.target);
    if (from < 0 || !["ArrowLeft", "ArrowRight", "Home", "End"].includes(event.key)) return;
    event.preventDefault();
    let next = from;
    if (event.key === "ArrowLeft") next = (from + available.length - 1) % available.length;
    if (event.key === "ArrowRight") next = (from + 1) % available.length;
    if (event.key === "Home") next = 0;
    if (event.key === "End") next = available.length - 1;
    available[next].click();
    available[next].focus();
  });

  display("welcome");
}


async function startPage() {
  try {
    const response=await fetch("/api/places");
    if (!response.ok) throw Error("地点载入失败");
    for(const p of await response.json()) {
      places.push(p);
      byId.set(p.id,p);
    }
    initPage();
  } catch(error) {
    console.error(error);
    document.getElementById("enterWeekend").onclick=()=>alert("请解压整个项目，双击 start_demo.bat 启动本地服务，使用新版 Edge 或 Chrome 打开。");
  }
}
startPage();
