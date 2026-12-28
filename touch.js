// Touch is another pad. The court still owns aim, timing, charge and movement.
if (touchMode) Module.touch = (() => {
  const body = document.body;
  body.classList.add("phone");
  const overlay = element("div", "pad");
  overlay.id = "pad";
  overlay.hidden = true;
  const zone = element("div", "steer");
  const stick = element("div", "stick");
  const actions = element("div", "strokes");
  const route = element("div", "route");
  const tip = element("div", "serve-tip", "Hold a shot to serve · lift to hit");
  const turn = element("div", "turn");
  turn.innerHTML = '<span aria-hidden="true">↻</span>Turn your phone sideways';
  const knob = element("i");
  for (let i=0; i<8; i++) {
    const tick = element("b");
    tick.style.transform = "rotate("+i*45+"deg)";
    stick.append(tick);
  }
  stick.append(knob);
  overlay.append(zone,stick,actions,route,tip);
  body.append(overlay,turn);
  const defaults = { size:100, opacity:72, dead:16, reach:100, left:3, right:2, base:5, floating:true };
  const prefs = {...defaults,...kept.touch};
  const clamp = (x,lo,hi) => Math.max(lo,Math.min(x,hi));
  const controls = [
    ["topspin","Topspin","#7df4a6","M3 18Q12 -2 29 11 M23 12l6 -1 -1 -6"],
    ["flat","Flat","#ff8f75","M3 16L29 7 M22 4l7 3 -4 6"],
    ["slice","Slice","#80caff","M3 5Q15 20 29 12 M22 10l7 2 -3 6"],
    ["dropshot","Drop","#ffb5da","M4 12Q12 -1 17 18Q20 10 25 17"],
    ["lob","Lob","#ffdb78","M3 18Q14 -11 29 17"]
  ];
  let dx=0, dy=0, aim=0, joystick=null, shot=null, anchor=null, routeBits=0;
  let pending=null, release=null, consumed=false, frame=0;
  const dirBits=[RIGHT,RIGHT|DOWN,DOWN,LEFT|DOWN,LEFT,LEFT|UP,UP,RIGHT|UP];
  function layout() {
    const unit = Math.min(1.28,innerWidth/715,innerHeight/350) * prefs.size/100;
    overlay.style.fontSize = Math.min(unit,innerWidth/535,innerHeight/282)+"px";
    overlay.style.setProperty("--alpha",prefs.opacity/100);
    overlay.style.setProperty("--left",prefs.left+"vw");
    overlay.style.setProperty("--right",prefs.right+"vw");
    overlay.style.setProperty("--base",prefs.base+"dvh");
  }
  function move(e) {
    if (!anchor) return;
    const x=e.clientX-anchor.x, y=e.clientY-anchor.y, d=Math.hypot(x,y);
    const radius=stick.offsetWidth*.36, travel=radius*prefs.reach/100;
    const dead=travel*prefs.dead/100;
    const sector=d<=dead ? -1 : (Math.round(Math.atan2(y,x)*4/Math.PI)+8)%8;
    const amount=sector<0 ? 0 : clamp((d-dead)/(travel-dead),0,1);
    // The native stick starts just outside its 40% dead zone.
    const gain=amount ? (.41+.59*amount)/d : 0;
    dx=Math.round(x*gain*127); dy=-Math.round(y*gain*127);
    aim=dirBits[sector] || 0;
    knob.style.transform="translate("+dx*radius/127+"px,"+(-dy*radius/127)+"px)";
    for(let i=0;i<8;i++)stick.children[i].classList.toggle("lit",i===sector);
  }
  function neutral() {
    joystick=anchor=null;
    aim=dx=dy=0;
    stick.style.translate=""; knob.style.transform="";
    for(const tick of stick.children)tick.classList.remove("lit");
  }
  zone.onpointerdown=e=>{
    if(joystick!==null || e.button!==0)return;
    e.preventDefault(); zone.setPointerCapture(e.pointerId); joystick=e.pointerId;
    const box=stick.getBoundingClientRect();
    anchor={x:box.left+box.width/2,y:box.top+box.height/2};
    if(prefs.floating) {
      stick.style.translate=(e.clientX-anchor.x)+"px "+(e.clientY-anchor.y)+"px";
      anchor={x:e.clientX,y:e.clientY};
    }
    move(e);
  };
  zone.onpointermove=e=>{ if(e.pointerId===joystick)move(e); };
  zone.onpointerup=zone.onlostpointercapture=zone.onpointercancel=e=>{ if(e.pointerId===joystick)neutral(); };

  function meter() {
    if(!shot)return;
    const value=clamp(Module._touch_meter(0),0,1), threshold=Module._touch_meter(1);
    shot.ring.style.strokeDashoffset=100-100*value;
    shot.ring.style.stroke=threshold>0 && value>=threshold ? "#ff493e" : "#f3ff85";
    frame=requestAnimationFrame(meter);
  }
  function finish() {
    if(!shot)return;
    cancelAnimationFrame(frame);
    shot.button.classList.remove("pressed");
    shot.ring.style.strokeDashoffset=100;
    shot=null;
  }
  for(const [key,title,tint,curve] of controls) {
    const b=element("button","stroke "+key);
    b.style.setProperty("--tint",tint);
    b.setAttribute("aria-label",title);
    b.innerHTML='<svg class="power-ring" viewBox="0 0 100 100"><circle cx="50" cy="50" r="46" pathLength="100"/></svg>'+
      '<svg class="flight" viewBox="0 0 32 22"><path d="'+curve+'"/></svg><span>'+title+'</span>';
    const ring=b.querySelector("circle");
    b.onpointerdown=e=>{
      if(shot || e.button!==0)return;
      e.preventDefault(); b.setPointerCapture(e.pointerId);
      shot={id:e.pointerId,button:b,ring,bits:DOES[key].bits};
      consumed=false; b.classList.add("pressed"); tip.hidden=true;
      meter();
    };
    b.onpointerup=e=>{
      if(shot?.id!==e.pointerId)return;
      // Preserve even a tap shorter than a simulation tick and latch its release aim.
      if(!consumed)pending=shot.bits | aim;
      release=aim;
      finish();
    };
    b.onlostpointercapture=b.onpointercancel=e=>{
      if(e.pointerId===shot?.id){reset();pause();}
    };
    actions.append(b);
  }
  for(const [title,bits] of [["Net",TO_NET],["Back",TO_BASELINE]]) {
    const b=element("button"); b.append(element("span","",title));
    b.setAttribute("aria-pressed","false");
    b.onpointerdown=e=>{
      e.preventDefault();
      routeBits=routeBits===bits ? 0 : bits;
      for(const other of route.children)other.setAttribute("aria-pressed",String(other===b && !!routeBits));
    };
    route.append(b);
  }
  function sample() {
    if(release!==null) {
      if(pending!==null){ const first=pending; pending=null; return routeBits|first; }
      const last=release; release=null; return routeBits|last;
    }
    if(shot){consumed=true;return routeBits|aim|shot.bits;}
    if(!aim)return routeBits;
    return routeBits|aim|(1<<27)|((dx+127)<<11)|((dy+127)<<19);
  }
  function reset() {
    neutral();finish();pending=release=null;routeBits=0;
    for(const b of route.children)b.setAttribute("aria-pressed","false");
  }
  function configure() {
    reset();
    const panel=element("div","touch-panel");
    page.replaceChildren(panel);
    page.dataset.view="touch";
    body.classList.add("arrange");
    const top=element("div","touch-header");
    const back=element("button","","Done"), restore=element("button","","Reset");
    top.append(restore,element("strong","","Touch controls"),back);
    panel.append(top);
    back.onclick=()=>{body.classList.remove("arrange");go("main","Touch controls");};
    restore.onclick=()=>{Object.assign(prefs,defaults);save();configure();};
    function save(){kept.touch={...prefs};keep();layout();}
    for(const [key,title,min,max] of [
      ["size","Size",80,120],["opacity","Opacity",35,100],["dead","Dead zone",5,35],
      ["reach","Travel",60,140],["left","Stick inset",0,14],["right","Shots inset",0,14],
      ["base","Bottom inset",0,17],["floating","Floating stick"]
    ]) {
      const label=element("label","",title), input=element("input"), out=element("output");
      if(key==="floating"){input.type="checkbox";input.checked=prefs[key];}
      else {input.type="range";input.min=min;input.max=max;input.value=prefs[key];out.textContent=prefs[key]+"%";}
      input.oninput=()=>{
        prefs[key]=input.type==="checkbox"?input.checked:+input.value;
        if(input.type!=="checkbox")out.textContent=prefs[key]+"%";
        save();
      };
      label.append(input,out);panel.append(label);
    }
    panel.append(element("p","","Drag to move. Hold a shot, aim in one of eight directions and lift to strike. Tap Net or Back to toggle a run."));
  }
  let turnPaused=false;
  function rotate(){
    layout();
    if(innerHeight>innerWidth && !screen && !$("pause").hidden) {
      turnPaused=true;
      pause();
    } else if(innerHeight<=innerWidth && turnPaused && !document.hidden) {
      turnPaused=false;
      if(screen==="main")resume();
    }
  }
  function ready(asked) {
    if(asked.has("watch"))return;
    overlay.hidden=false;
    tip.hidden=!!kept.seenTouch;
    kept.seenTouch=true;keep();
    setTimeout(()=>tip.hidden=true,9000);
    rotate();
  }
  layout();
  addEventListener("resize",rotate);
  addEventListener("blur",reset);
  document.addEventListener("visibilitychange",()=>{if(document.hidden){turnPaused=false;reset();pause();}});
  for(const node of [overlay,canvas])node.oncontextmenu=e=>e.preventDefault();
  return {sample,reset,configure,ready};
})();
