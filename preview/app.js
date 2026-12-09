(() => {
  const cfg = structuredClone(window.PANELDUE_PREVIEW_CONFIG);
  const screen = document.getElementById('screen');
  let page = 'home';
  let adjustment = null;

  const icons = {
    home:'<path d="M3 11.5 12 4l9 7.5"/><path d="M5.5 10.5V21h13V10.5"/><path d="M9.5 21v-6h5v6"/>',
    print:'<path d="M7 3h10v5H7z"/><path d="M6 17H4a2 2 0 0 1-2-2v-4a3 3 0 0 1 3-3h14a3 3 0 0 1 3 3v4a2 2 0 0 1-2 2h-2"/><path d="M6 14h12v7H6z"/>',
    console:'<path d="m4 6 5 5-5 5"/><path d="M11 18h9"/>',
    settings:'<circle cx="12" cy="12" r="3"/><path d="M19 12a7 7 0 0 0-.1-1l2-1.5-2-3.4-2.5 1a7 7 0 0 0-1.7-1L14.3 3h-4.6L9.3 6.1a7 7 0 0 0-1.7 1l-2.5-1-2 3.4 2 1.5a7 7 0 0 0 0 2l-2 1.5 2 3.4 2.5-1a7 7 0 0 0 1.7 1l.4 3.1h4.6l.4-3.1a7 7 0 0 0 1.7-1l2.5 1 2-3.4-2-1.5c.1-.3.1-.7.1-1z"/>',
    stop:'<rect x="5" y="5" width="14" height="14" rx="1"/>',
    close:'<path d="M6 6l12 12M18 6 6 18"/>',
    bed:'<rect x="4" y="7" width="16" height="10" rx="1"/><path d="M7 4v3M12 4v3M17 4v3"/>',
    nozzle:'<path d="M7 4h10l-1 6-4 4-4-4z"/><path d="M10 14h4l-2 6z"/>',
    fan:'<circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="1.3"/><path d="M13 10c1-4 4-5 5-3s-1 5-5 6M14 13c4 1 5 4 3 5s-5-1-6-5M11 14c-1 4-4 5-5 3s1-5 5-6M10 11C6 10 5 7 7 6s5 1 6 5"/>',
    output:'<rect x="4" y="4" width="16" height="16" rx="2"/><path d="m13 5-5 8h4l-1 6 5-8h-4z"/>',
    plus:'<path d="M12 4v16M4 12h16"/>',
    files:'<path d="M3 7h7l2 2h9v10H3z"/>',
    move:'<path d="M12 3v18M3 12h18"/><path d="m8 7 4-4 4 4M17 8l4 4-4 4M8 17l4 4 4-4M7 8l-4 4 4 4"/>',
    extrude:'<path d="M7 3h10v6H7z"/><path d="M8 9h8l-2 5h-4z"/><path d="M10 14h4l-2 7z"/>',
    macro:'<rect x="4" y="5" width="16" height="14" rx="1"/><path d="m7 9 3 3-3 3M12 15h5"/>',
    pause:'<path d="M8 5v14M16 5v14"/>',
    play:'<path d="m8 5 11 7-11 7z"/>',
    shift:'<path d="M12 4 4 12h4v7h8v-7h4z"/>',
    backspace:'<path d="M3 12 8 6h13v12H8z"/><path d="m11 9 6 6M17 9l-6 6"/>',
    enter:'<path d="M20 5v8H5"/><path d="m9 9-4 4 4 4"/>',
    keyboard:'<rect x="2" y="6" width="20" height="12" rx="2"/><path d="M6 10h.01M10 10h.01M14 10h.01M18 10h.01M8 14h8"/>',
    objects:'<rect x="3" y="4" width="18" height="16" rx="2"/><path d="M6 9h5v4H6zM14 8h4v2h-4z"/><path d="M14 13h4v4h-4zM14 13l4 4M18 13l-4 4"/>',
    kbhide:'<rect x="3" y="3" width="18" height="11" rx="2"/><path d="M7 7h.01M11 7h.01M15 7h.01M9 11h6"/><path d="m9 18 3 3 3-3"/>',
    left:'<path d="m15 5-7 7 7 7"/>', right:'<path d="m9 5 7 7-7 7"/>', up:'<path d="m5 15 7-7 7 7"/>', down:'<path d="m5 9 7 7 7-7"/>'
  };
  const svg = n => `<svg viewBox="0 0 24 24">${icons[n] || ''}</svg>`;
  const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));

  function shellHtml() {
    return `<div class="shell">
      <div class="rail">
        ${nav('home','home','Home','nav-home')}
        ${nav('print','print','Print','nav-print')}
        ${nav('console','console','Console','nav-console')}
        ${nav('settings','settings','Settings','nav-settings')}
      </div>
      <div class="topbar"></div>
      <div class="machine-name" id="machineName"></div>
      <button class="stop" id="globalStop">${svg('stop')}<span>STOP</span></button>
      <div class="machine-status" id="machineStatus"></div>
      <div class="page" id="page-home"></div>
      <div class="page" id="page-print"></div>
      <div class="page" id="page-console"></div>
      <div class="page" id="page-settings"></div>
      <div class="motion" id="motion"></div>
      <div class="motion" id="objects"></div>
      <div class="dimmer" id="dimmer"></div>
      <div class="adjust-popup" id="adjustPopup"></div>
      <div class="slot-popup" id="slotPopup"></div>
    </div>`;
  }
  function nav(p, i, label, cls) { return `<button class="nav ${cls}" data-page="${p}">${svg(i)}<span>${label}</span></button>`; }

  function pageBase() {
    document.getElementById('machineName').textContent = page === 'print' ? cfg.printFile : page === 'console' ? 'Console' : page === 'settings' ? 'Settings' : cfg.machineName;
    document.getElementById('machineStatus').textContent = (page === 'home' || page === 'print') ? cfg.status : '';
  }

  function renderHome() {
    const el = document.getElementById('page-home');
    let h = '';
    for (let i=0;i<12;i++) {
      const x = 102 + (i%4)*172;
      const y = 64 + Math.floor(i/4)*92;
      const t = cfg.temperatures[i];
      const isActiveTool = t && t.type === 'tool' && t.index === cfg.activeTool;
      h += `<div class="panel home-card${isActiveTool ? ' act' : ''}" style="left:${x}px;top:${y}px">`;
      if (t) {
        // State-coloured icon chip + left-aligned "T0" / "Bed" label (VectorIconButton iconChip)
        const label = t.type === 'bed' ? 'Bed' : t.type === 'chamber' ? 'Chamber' : `T${t.index ?? i}`;
        h += `<div class="slot-title st-${esc(t.state || 'off')}"><i class="chip">${svg(t.icon || (t.type==='bed'?'bed':'nozzle'))}</i><span>${label}</span></div>`;
        h += `<div class="live-temp">${Number(t.current).toFixed(1)}°C</div>`;
        h += `<button class="setpoint active-temp" data-adjust="temp-active" data-index="${i}">A ${Math.round(t.active)}°</button>`;
        h += `<button class="setpoint standby-temp" data-adjust="temp-standby" data-index="${i}">S ${Math.round(t.standby)}°</button>`;
      } else {
        const aux = cfg.homeSlots[i-cfg.temperatures.length] || {type:'empty'};
        if (aux.type === 'fan' && cfg.fans[aux.index]) {
          const f=cfg.fans[aux.index];
          h += `<div class="aux-name">${esc(f.name || `F${aux.index}`)}</div><button class="aux-value" data-adjust="fan" data-index="${aux.index}">${svg('fan')}<span>${Math.round(f.value)}%</span></button>`;
        } else if (aux.type === 'output' && cfg.outputs[aux.index]) {
          const o=cfg.outputs[aux.index];
          h += `<div class="aux-name">${esc(o.name || `Output ${aux.index}`)}</div><button class="aux-value" data-adjust="output" data-index="${aux.index}">${svg('output')}<span>${Math.round(o.value)}%</span></button>`;
        } else {
          h += `<button class="plus" data-slot="${i}">${svg('plus')}</button>`;
        }
      }
      h += `</div>`;
    }
    const homed = cfg.homed || {x:true,y:true,z:true};
    const notHomed = ['X','Y','Z'].filter(a => !homed[a.toLowerCase()]);
    const machineTitle = notHomed.length ? 'MACHINE' : 'MACHINE POSITION';
    const homedText = notHomed.length ? `NOT HOMED: ${notHomed.join(' ')}` : 'ALL AXES HOMED';
    h += `<button class="hw-button home-axis-button homeall">${svg('home')}</button>`;
    h += `<button class="hw-button home-axis-button noicon homex">X</button><button class="hw-button home-axis-button noicon homey">Y</button><button class="hw-button home-axis-button noicon homez">Z</button>`;
    h += `<div class="panel machine-panel"><div class="caption">${machineTitle}</div><div class="not-homed">${homedText}</div><div class="axis x">X${cfg.position.x.toFixed(1)} mm</div><div class="axis y">Y${cfg.position.y.toFixed(1)} mm</div><div class="axis z">Z${cfg.position.z.toFixed(1)} mm</div></div>`;
    h += `<button class="hw-button home-action act-files">${svg('files')}<span>Files</span></button>`;
    h += `<button class="hw-button home-action act-move" id="openMotion">${svg('move')}<span>Move</span></button>`;
    h += `<button class="hw-button home-action act-macros">${svg('macro')}<span>Macros</span></button>`;
    el.innerHTML = h;
  }

  function renderPrint() {
    const el = document.getElementById('page-print');
    let h='';
    for (let i=0;i<cfg.temperatures.length && i<8;i++) {
      const t=cfg.temperatures[i], x=102+i*85;
      h += `<div class="panel print-temp" style="left:${x}px"><div class="pt-title">${svg(t.icon || (t.type==='bed'?'bed':'nozzle'))}${t.type==='bed' ? '' : `<span>${esc(t.index ?? i)}</span>`}</div><div class="pt-value">${Number(t.current).toFixed(1)}°C</div></div>`;
    }
    h += `<div class="panel job-panel"><div class="job-title">JOB / POSITION</div><div class="job-axis job-x">X${cfg.position.x.toFixed(1)} mm</div><div class="job-axis job-y">Y${cfg.position.y.toFixed(1)} mm</div><div class="job-axis job-z">Z${cfg.position.z.toFixed(1)} mm</div><div class="job-time">Time ${esc(cfg.elapsed)}</div><div class="job-eta">ETA ${esc(cfg.eta)}</div><div class="job-progress">Progress ${Math.round(cfg.progress)}%</div><div class="progress-track"><i style="width:${Math.max(0,Math.min(100,cfg.progress))}%"></i></div></div>`;
    h += `<button class="hw-button print-action pa1">${svg('move')}Baby Z</button><button class="hw-button print-action pa2">${svg('pause')}Pause</button><button class="hw-button print-action pa3">${svg('stop')}Cancel</button><button class="hw-button print-action pa4">${svg('print')}Reprint</button><button class="hw-button print-action pa5" id="openObjects">${svg('objects')}Objects</button>`;
    h += `<div class="io-heading fans-title">FANS</div><div class="io-heading outs-title">OUTPUTS</div>`;
    cfg.fans.slice(0,8).forEach((f,i)=>{ const col=i&3,rowTop=i<4?262:304,x=102+col*172; h += `<div class="io-name" style="left:${x+4}px;top:${rowTop}px">${esc(f.name || `F${i}`)}</div><button class="io-button" style="left:${x}px;top:${rowTop+19}px" data-adjust="fan" data-index="${i}">${svg('fan')}<span>${Math.round(f.value)}%</span></button>`; });
    cfg.outputs.slice(0,8).forEach((o,i)=>{ const col=i&3,rowTop=i<4?369:411,x=102+col*172; h += `<div class="io-name" style="left:${x+4}px;top:${rowTop}px">${esc(o.name || `Output ${i}`)}</div><button class="io-button" style="left:${x}px;top:${rowTop+19}px" data-adjust="output" data-index="${i}">${svg('output')}<span>${Math.round(o.value)}%</span></button>`; });
    el.innerHTML=h;
  }

  // Console: geometry mirrors CreateConsoleKeyboardFields / ApplyConsoleKeyboardLayout (DISPLAY_X == 800)
  const KB = { left:103, top:248, keyW:53, keyH:42, hStep:57, vStep:46, width:680, bar:202, barH:42, hideW:80, enterW:160, spaceW:318 };
  const LOG_ROWS = 16, LOG_ROWS_KB = 6;
  let kbVisible = true, kbShift = false, cmd = 'M106 P0 S0.5';
  const logLines = [['5m12','PanelDue CICHR connected'],['5m11','RepRapFirmware object model ready'],['4m40','M115'],
    ['4m40','FIRMWARE_NAME: RepRapFirmware for Duet 3 MB6HC FIRMWARE_VERSION: 3.5.4'],['3m02','G28'],['2m55','ok'],
    ['2m10','M291 P"Load PETG-CF into T3?" S4'],['1m48','M98 P"Load filament.g"'],['1m30','T3 heating to 260C'],
    ['1m02','Filament loaded'],['0m41','M122'],['0m40','Driver 0: standstill, SG min n/a'],['0m40','Driver 1: standstill, SG min n/a'],
    ['0m22','M114'],['0m22','X:133.000 Y:443.300 Z:35.200 E0:0.0'],['0m05','ok']];
  const keysEN = ["1234567890-+","QWERTYUIOP[]","ASDFGHJKL:@","ZXCVBNM,./","!\"#$%^&*()_=","qwertyuiop{}","asdfghjkl;'","zxcvbnm<>?"];
  function renderConsole() {
    const el=document.getElementById('page-console');
    let h=`<div class="console-title">Console</div>`;
    const first = kbVisible ? LOG_ROWS - LOG_ROWS_KB : 0;
    logLines.slice(first).forEach((l,i)=>{ h+=`<div class="console-line" style="top:${70+i*21}px"><span class="time">${esc(l[0])}</span>${esc(l[1])}</div>`; });
    const L=KB.left, by=KB.top+4*KB.vStep;
    const barL = kbVisible ? L : L+KB.hideW+4+2*KB.hStep, barT = kbVisible ? KB.bar : by, barW = kbVisible ? KB.width : KB.spaceW;
    h+=`<div class="kb-bar" style="left:${barL}px;top:${barT}px;width:${barW}px"><span id="consoleInput">${esc(cmd)}_</span></div>`;
    if (kbVisible) {
      for (let r=0;r<4;r++) {
        const row = keysEN[r + (kbShift?4:0)];
        const x0 = r===2 ? L+Math.floor(KB.hStep/2) : r===3 ? L+KB.hStep : L;
        [...row].forEach((ch,ci)=>{ h+=`<button class="kb-key" data-key="${esc(ch)}" style="left:${x0+ci*KB.hStep}px;top:${KB.top+r*KB.vStep}px;width:${KB.keyW}px">${esc(ch)}</button>`; });
      }
      const sy=KB.top+3*KB.vStep;
      h+=`<button class="kb-key fn${kbShift?' on':''}" data-key="SHIFT" style="left:${L}px;top:${sy}px;width:${KB.keyW}px">${svg('shift')}</button>`;
      h+=`<button class="kb-key fn" data-key="BACK" style="left:${L+KB.width-KB.keyW}px;top:${sy}px;width:${KB.keyW}px">${svg('backspace')}</button>`;
      h+=`<button class="kb-key" data-key="SPACE" style="left:${L+KB.hideW+4+2*KB.hStep}px;top:${by}px;width:${KB.spaceW}px"></button>`;
    }
    h+=`<button class="kb-key fn" data-key="KB" style="left:${L}px;top:${by}px;width:${KB.hideW}px">${svg(kbVisible?'kbhide':'keyboard')}</button>`;
    h+=`<button class="kb-key fn" data-key="UP" style="left:${L+KB.hideW+4}px;top:${by}px;width:${KB.keyW}px">${svg('up')}</button>`;
    h+=`<button class="kb-key fn" data-key="DOWN" style="left:${L+KB.hideW+4+KB.hStep}px;top:${by}px;width:${KB.keyW}px">${svg('down')}</button>`;
    h+=`<button class="kb-key enter" data-key="ENTER" style="left:${L+KB.width-KB.enterW}px;top:${by}px;width:${KB.enterW}px">${svg('enter')}<span>Enter</span></button>`;
    el.innerHTML=h;
  }
  function consoleKey(k){
    if(k==='KB'){kbVisible=!kbVisible;}
    else if(k==='SHIFT'){kbShift=!kbShift;}
    else if(k==='BACK'){cmd=cmd.slice(0,-1);}
    else if(k==='SPACE'){cmd+=' ';}
    else if(k==='ENTER'){if(cmd){logLines.push(['0m00',cmd]);logLines.shift();cmd='';}}
    else if(k!=='UP'&&k!=='DOWN'){cmd+=k;}
    renderConsole();
  }

  // Cancel objects: geometry mirrors CreateObjectsPopup / ObjectMapField (DISPLAY_X == 800)
  let selObj = -1;
  function objMap(fx, fy, fw, fh, view) {
    const w=fw-8, h=fh-8, vw=view[1]-view[0], vh=view[3]-view[2];
    const scale=Math.min(w/vw, h/vh), ox=4+Math.floor((w-vw*scale)/2), oy=4+Math.floor((h-vh*scale)/2);
    const X=v=>ox+Math.floor((v-view[0])*scale), Y=v=>oy+Math.floor((view[3]-v)*scale);
    const b=cfg.bed;
    let h2=`<div class="omap" style="left:${fx}px;top:${fy}px;width:${fw}px;height:${fh}px">`;
    const px1=X(b.xMin),px2=X(b.xMax),py1=Y(b.yMax),py2=Y(b.yMin);
    const step = scale*10>=30 ? 10 : scale*50>=30 ? 50 : 100;
    h2+=`<div class="oplate" style="left:${px1}px;top:${py1}px;width:${px2-px1+1}px;height:${py2-py1+1}px;background-size:${step*scale}px ${step*scale}px;background-position:${(Math.ceil(b.xMin/step)*step-b.xMin)*scale}px ${(b.yMax-Math.floor(b.yMax/step)*step)*scale}px"></div>`;
    const order=cfg.buildObjects.map((o,i)=>i).sort((a,b2)=>((a===selObj||a===cfg.currentObject)?1:0)-((b2===selObj||b2===cfg.currentObject)?1:0));
    for (const i of order) {
      const o=cfg.buildObjects[i];
      let x1=X(o.x[0]),x2=X(o.x[1]),y1=Y(o.y[1]),y2=Y(o.y[0]);
      if(x2-x1<5){const c2=(x1+x2)>>1;x1=c2-2;x2=c2+2;} if(y2-y1<5){const c2=(y1+y2)>>1;y1=c2-2;y2=c2+2;}
      const cls=['oobj', o.cancelled?'cancel':'', i===selObj?'sel':'', i===cfg.currentObject?'cur':''].join(' ');
      const label = !o.cancelled && x2-x1>=30 && y2-y1>=25 ? i : '';
      h2+=`<div class="${cls}" data-obj="${i}" style="left:${x1}px;top:${y1}px;width:${x2-x1+1}px;height:${y2-y1+1}px">${label}${o.cancelled?'<svg viewBox="0 0 10 10" preserveAspectRatio="none"><path d="M0 0 10 10M10 0 0 10"/></svg>':''}</div>`;
    }
    return h2+'</div>';
  }
  function renderObjects() {
    const el=document.getElementById('objects'), b=cfg.bed, n=cfg.buildObjects.length;
    const plate=[b.xMin,b.xMax,b.yMin,b.yMax];
    const focus = selObj>=0 ? selObj : cfg.currentObject;
    let zoom=plate;
    if (focus>=0) { const o=cfg.buildObjects[focus], cx=(o.x[0]+o.x[1])/2, cy=(o.y[0]+o.y[1])/2;
      const hy=Math.max(20,Math.max(o.x[1]-o.x[0],o.y[1]-o.y[0])*1.25), hx=hy*(409/309); zoom=[cx-hx,cx+hx,cy-hy,cy+hy]; }
    let info, canCancel=false;
    if (!n) info='No labelled objects in this job';
    else if (selObj<0) info=`${n} objects - tap one to select it`;
    else { const o=cfg.buildObjects[selObj]; info=`#${selObj} ${o.name}${o.cancelled?' - cancelled':selObj===cfg.currentObject?' - printing':''}`; canCancel=!o.cancelled; }
    let h=`<button class="stop motion-stop">${svg('stop')}<span>STOP</span></button><div class="motion-title">CANCEL OBJECTS</div><button class="motion-close" id="objectsClose">${svg('close')}</button>`;
    h+=`<div class="panel" style="left:14px;top:56px;width:330px;height:352px;border-radius:14px"></div><div class="panel" style="left:352px;top:56px;width:434px;height:352px;border-radius:14px"></div>`;
    h+=`<div class="olabel" style="left:26px">PLATE</div><div class="olabel" style="left:364px">ZOOM</div>`;
    h+=objMap(26,88,306,310,plate)+objMap(364,88,410,310,zoom);
    h+=`<div class="panel" style="left:14px;top:414px;width:772px;height:60px;border-radius:14px"></div>`;
    h+=`<button class="jog-btn" data-ostep="-1" style="left:26px;top:422px;width:56px;height:44px">${svg('left')}</button><button class="jog-btn" data-ostep="1" style="left:88px;top:422px;width:56px;height:44px">${svg('right')}</button>`;
    h+=`<div class="oinfo">${esc(info)}</div>`;
    if (canCancel) h+=`<button class="ocancel" id="cancelObject">${svg('close')}<span>Cancel object</span></button>`;
    el.innerHTML=h;
  }

  function renderSettings() {
    const s=cfg.settings, el=document.getElementById('page-settings');
    const rows=[
      [s.language,`Baud  ${s.baud}`],
      [`Volume  ${s.volume}`,s.colour],
      ['Brightness -','Brightness +'],
      [s.dimming,`Info timeout  ${s.infoTimeout}`],
      [`Screensaver  ${s.screensaver}`,`Babystep ${s.babystep}`],
      [`Feedrate  ${s.feedrate}`,s.heaterCombine],
      [s.logLevel,'Calibrate touch'],
      ['Mirror display','Invert display']
    ];
    let h=`<div class="settings-title">Settings</div><div class="settings-info fwinfo">FW - PanelDue-CICHR v1.1.0 [v3-5.0]</div><div class="settings-info ipinfo">IP ${esc(s.ip)}</div>`;
    rows.forEach((r,i)=>{const y=82+i*39;h+=`<button class="settings-btn left" style="top:${y}px">${esc(r[0])}</button><button class="settings-btn right" style="top:${y}px">${esc(r[1])}</button>`;});
    h+=`<button class="settings-btn left" data-invert-z style="top:${82+8*39}px">Invert Z: ${s.invertZ?'ON':'OFF'}</button>`;
    h+=`<button class="settings-btn factory" style="top:${82+9*39}px">Clear settings</button>`;
    el.innerHTML=h;
  }

  function renderMotion() {
    const m=document.getElementById('motion');
    let h=`<button class="stop motion-stop" id="motionStop">${svg('stop')}<span>STOP</span></button><div class="motion-title">MOTION</div><button class="motion-close" id="motionClose">${svg('close')}</button>`;
    h+=`<div class="panel work-panel"></div><div class="motion-work-label">WORK AREA</div><div class="bedbox"><div class="bedmap" id="bedmap"><div class="bedgrid"></div><div class="tool-dot" id="toolDot"></div></div></div><div class="motion-pos mpx">X${cfg.position.x.toFixed(1)} mm</div><div class="motion-pos mpy">Y${cfg.position.y.toFixed(1)} mm</div><div class="motion-pos mpz">Z${cfg.position.z.toFixed(1)} mm</div>`;
    h+=`<div class="panel jog-panel"></div><div class="jog-label">JOG</div><div class="zlabel">Z</div><button class="jog-btn jyplus" data-jog="Y" data-sign="1">${svg('up')}+Y</button><button class="jog-btn jxminus" data-jog="X" data-sign="-1">${svg('left')}-X</button><button class="jog-btn jxplus" data-jog="X" data-sign="1">${svg('right')}+X</button><button class="jog-btn jyminus" data-jog="Y" data-sign="-1">${svg('down')}-Y</button><button class="jog-btn jzplus" data-jog="Z" data-sign="${cfg.settings.invertZ?-1:1}">${svg('up')}${cfg.settings.invertZ?'-Z':'Z+'}</button><button class="jog-btn jzminus" data-jog="Z" data-sign="${cfg.settings.invertZ?1:-1}">${svg('down')}${cfg.settings.invertZ?'Z+':'-Z'}</button>`;
    h+=`<div class="panel step-panel"></div><div class="step-label">STEP  mm</div><div class="feed-label">SPEED F  mm/s</div>`;
    ['0.1','1','10','100'].forEach((v,i)=>h+=`<button class="seg step" data-v="${v}" style="left:${442+i*76}px;top:274px;width:70px">${v}</button>`);
    ['1','5','10','25','50'].forEach((v,i)=>h+=`<button class="seg feed${v==='25'?' active':''}" data-v="${v}" style="left:${442+i*64}px;top:340px;width:58px">${v}</button>`);
    h+=`<div class="panel extrude-panel"></div><div class="tool-chip">T0</div><button class="extr-btn retract">${svg('extrude')}RETRACT</button><button class="extr-btn extrude">${svg('extrude')}EXTRUDE</button>`;
    m.innerHTML=h;
    updateBedMap();
  }

  function updateBedMap(){
    const b=document.getElementById('bedmap'),d=document.getElementById('toolDot'); if(!b||!d)return;
    const bx=cfg.bed.xMax-cfg.bed.xMin, by=cfg.bed.yMax-cfg.bed.yMin; let w=378,h=310;
    if(cfg.bed.circular){w=h=Math.min(w,h);b.classList.add('circle')}else{const scale=Math.min(378/bx,310/by);w=Math.max(80,Math.round(bx*scale));h=Math.max(80,Math.round(by*scale));b.classList.remove('circle')}
    b.style.width=w+'px';b.style.height=h+'px';b.style.left=Math.floor((378-w)/2)+'px';b.style.top=Math.floor((310-h)/2)+'px';
    const nx=(cfg.position.x-cfg.bed.xMin)/bx,ny=(cfg.position.y-cfg.bed.yMin)/by;d.style.left=(Math.max(0,Math.min(1,nx))*100)+'%';d.style.top=((1-Math.max(0,Math.min(1,ny)))*100)+'%';
  }

  function adjustDescriptor(kind,index){
    if(kind==='fan'){const f=cfg.fans[index];return {name:f?.name||`F${index}`,icon:'fan',unit:'%',get:()=>f.value,set:v=>f.value=v,min:0,max:100};}
    if(kind==='output'){const o=cfg.outputs[index];return {name:o?.name||`Output ${index}`,icon:'output',unit:'%',get:()=>o.value,set:v=>o.value=v,min:0,max:100};}
    if(kind==='speed'){return {name:'Print speed',icon:'print',unit:'%',get:()=>cfg.speed,set:v=>cfg.speed=v,min:1,max:500};}
    const t=cfg.temperatures[index];
    if(kind==='temp-active')return {name:`${t.label} - active`,icon:t.icon||'nozzle',unit:'°C',get:()=>t.active,set:v=>t.active=v,min:0,max:500};
    return {name:`${t.label} - standby`,icon:t.icon||'nozzle',unit:'°C',get:()=>t.standby,set:v=>t.standby=v,min:0,max:500};
  }

  function openAdjust(kind,index=0){
    adjustment=adjustDescriptor(kind,index); renderAdjust(); document.getElementById('dimmer').classList.add('active'); document.getElementById('adjustPopup').classList.add('active');
  }
  function renderAdjust(){
    const p=document.getElementById('adjustPopup'),v=Math.round(adjustment.get());
    const widths=[102,102,102,102,102], xs=[20,134,248,362,476];
    p.innerHTML=`<div class="adjust-icon">${svg(adjustment.icon)}</div><div class="adjust-name">${esc(adjustment.name)}</div><div class="adjust-value">${v} ${adjustment.unit}</div>`+
      [-5,-1,0,1,5].map((n,i)=>`<button class="adjust-step" style="left:${xs[i]}px;width:${widths[i]}px" data-step="${n}">${n===0?'Set':n>0?'+'+n:n}</button>`).join('');
  }
  function closeAdjust(){document.getElementById('dimmer').classList.remove('active');document.getElementById('adjustPopup').classList.remove('active');adjustment=null;renderHome();renderPrint();showPage(page);}

  function openSlot(slot){
    const p=document.getElementById('slotPopup'); let h=`<div class="slot-popup-title">HOME SLOT</div><div class="slot-grid">`;
    for(let i=0;i<8;i++){const f=cfg.fans[i];h+=`<button data-slot-kind="fan" data-index="${i}" data-slot="${slot}">${esc(f?.name||`F${i}`)}</button>`;}
    for(let i=0;i<8;i++){const o=cfg.outputs[i];h+=`<button data-slot-kind="output" data-index="${i}" data-slot="${slot}">${esc(o?.name||`Output ${i}`)}</button>`;}
    h+=`</div>`;p.innerHTML=h;document.getElementById('dimmer').classList.add('active');p.classList.add('active');
  }
  function closeSlot(){document.getElementById('dimmer').classList.remove('active');document.getElementById('slotPopup').classList.remove('active');}

  function showPage(p){
    page=p; document.querySelectorAll('.page').forEach(x=>x.classList.toggle('active',x.id===`page-${p}`));document.querySelectorAll('.nav').forEach(x=>x.classList.toggle('active',x.dataset.page===p));pageBase();
  }

  function bind(){
    screen.addEventListener('click',e=>{
      const nav=e.target.closest('[data-page]'); if(nav){showPage(nav.dataset.page);return;}
      if(e.target.closest('#openMotion')){document.getElementById('motion').classList.add('active');return;}
      if(e.target.closest('#motionClose')){document.getElementById('motion').classList.remove('active');return;}
      if(e.target.closest('#openObjects')){selObj=cfg.currentObject;renderObjects();document.getElementById('objects').classList.add('active');return;}
      if(e.target.closest('#objectsClose')){document.getElementById('objects').classList.remove('active');return;}
      const ob=e.target.closest('[data-obj]'); if(ob){selObj=Number(ob.dataset.obj);renderObjects();return;}
      const os=e.target.closest('[data-ostep]'); if(os){const n=cfg.buildObjects.length;if(n){selObj=selObj<0?(os.dataset.ostep>0?0:n-1):(selObj+Number(os.dataset.ostep)+n)%n;renderObjects();}return;}
      if(e.target.closest('#cancelObject')){if(selObj>=0&&confirm(`Stop printing #${selObj} ${cfg.buildObjects[selObj].name}?`)){cfg.buildObjects[selObj].cancelled=true;renderObjects();}return;}
      const a=e.target.closest('[data-adjust]'); if(a){openAdjust(a.dataset.adjust,Number(a.dataset.index||0));return;}
      const st=e.target.closest('.adjust-step'); if(st&&adjustment){const n=Number(st.dataset.step);if(n===0){closeAdjust();return;}adjustment.set(Math.max(adjustment.min,Math.min(adjustment.max,Math.round(adjustment.get())+n)));renderAdjust();renderHome();renderPrint();return;}
      const slot=e.target.closest('[data-slot]'); if(slot && slot.classList.contains('plus')){openSlot(Number(slot.dataset.slot));return;}
      const pick=e.target.closest('[data-slot-kind]'); if(pick){const slotIndex=Number(pick.dataset.slot),auxIndex=slotIndex-cfg.temperatures.length;if(auxIndex>=0)cfg.homeSlots[auxIndex]={type:pick.dataset.slotKind,index:Number(pick.dataset.index)};closeSlot();renderHome();showPage(page);return;}
      const invertZ=e.target.closest('[data-invert-z]'); if(invertZ){cfg.settings.invertZ=!cfg.settings.invertZ;renderSettings();renderMotion();return;}
      const jog=e.target.closest('[data-jog]'); if(jog){const axis=jog.dataset.jog.toLowerCase(),step=10*Number(jog.dataset.sign);cfg.position[axis]+=step;renderMotion();return;}
      const key=e.target.closest('[data-key]'); if(key){consoleKey(key.dataset.key);return;}
    });
    document.getElementById('dimmer').addEventListener('click',()=>{closeSlot();if(adjustment)closeAdjust();});
  }

  screen.innerHTML=shellHtml();
  renderHome();renderPrint();renderConsole();renderSettings();renderMotion();bind();showPage('home');
})();
