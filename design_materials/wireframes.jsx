// Wireframes — AI Working Companion device UI
// Low-fi sketch exploration. 4 layout directions × 6 device states.
// Sketchy aesthetic: hand-drawn vibe, monochrome with sparing color accents,
// placeholder rectangles for the pixel-art character.

const SIZE = 240; // wireframe artboard renders at half-scale of 480 for canvas density

// Sketchy SVG primitives -----------------------------------------------------
const sketchStroke = { stroke: '#1a1a1a', strokeWidth: 1.5, strokeLinecap: 'round', strokeLinejoin: 'round', fill: 'none' };

const Pen = ({ children, style }) => (
  <div style={{
    width: SIZE, height: SIZE, position: 'relative',
    background: '#fbf8f1',
    border: '1.5px solid #1a1a1a',
    borderRadius: 24,
    overflow: 'hidden',
    fontFamily: "'Kalam', cursive",
    color: '#1a1a1a',
    ...style,
  }}>{children}</div>
);

// rough sketchy box (jiggled rectangle)
const Box = ({ x, y, w, h, r=4, dashed=false, accent=null, label=null, labelPos='tl' }) => {
  const stroke = accent || '#1a1a1a';
  const sw = accent ? 2 : 1.4;
  // hand-drawn feel: slightly offset double stroke
  return (
    <div style={{
      position: 'absolute', left: x, top: y, width: w, height: h,
      border: `${sw}px ${dashed ? 'dashed' : 'solid'} ${stroke}`,
      borderRadius: r,
      background: 'transparent',
      display: 'flex', alignItems:'center', justifyContent:'center',
      fontSize: 11, color: stroke,
    }}>
      {label && <span style={{ opacity:.7, fontFamily:"'JetBrains Mono', monospace", fontSize:9 }}>{label}</span>}
    </div>
  );
};

const Scribble = ({ x, y, w, h=8, n=3 }) => {
  const lines = [];
  for (let i=0; i<n; i++) {
    const ww = w * (0.7 + Math.random()*0.3);
    lines.push(<div key={i} style={{
      position:'absolute', left:x, top:y+i*(h+2),
      width: ww, height:2, background:'#1a1a1a', opacity:.55, borderRadius:2,
    }}/>);
  }
  return <>{lines}</>;
};

const Label = ({ x, y, children, size=11, opacity=0.8, mono=false, color='#1a1a1a' }) => (
  <div style={{
    position:'absolute', left:x, top:y, color, opacity, fontSize:size,
    fontFamily: mono ? "'JetBrains Mono', monospace" : "'Kalam', cursive",
    whiteSpace:'nowrap',
  }}>{children}</div>
);

const Pill = ({ x, y, w, h=16, children, fill='transparent', stroke='#1a1a1a' }) => (
  <div style={{
    position:'absolute', left:x, top:y, width:w, height:h,
    border:`1.4px solid ${stroke}`, borderRadius:h/2,
    background:fill, display:'flex', alignItems:'center', justifyContent:'center',
    fontFamily:"'JetBrains Mono', monospace", fontSize:9, color:stroke,
  }}>{children}</div>
);

const CharPlaceholder = ({ cx, cy, size=64, pose='idle' }) => (
  <div style={{
    position:'absolute', left:cx-size/2, top:cy-size/2,
    width:size, height:size,
    border:'1.4px dashed #1a1a1a', borderRadius:6,
    display:'flex', flexDirection:'column', alignItems:'center', justifyContent:'center',
    fontFamily:"'JetBrains Mono', monospace", fontSize:8, opacity:.7, lineHeight:1.2,
  }}>
    <div>character</div>
    <div>96×96</div>
    <div style={{marginTop:2, fontSize:7, opacity:.7}}>[{pose}]</div>
  </div>
);

const Border = ({ color, dashed=false, width=4 }) => (
  <div style={{
    position:'absolute', inset:0, pointerEvents:'none',
    border:`${width}px ${dashed?'dashed':'solid'} ${color}`,
    borderRadius:24,
  }}/>
);

// Soft tinted background fill for the sketch (suggesting mood color)
const Tint = ({ color, opacity=0.35 }) => (
  <div style={{ position:'absolute', inset:0, background:color, opacity }}/>
);

// Colors (per spec) ----------------------------------------------------------
const C = {
  ink:'#1a1a1a', cream:'#f5e6c8', warm:'#cc785c', shadowOrange:'#8b4d3a',
  green:'#4ade80', amber:'#f59e0b', red:'#ef4444', blue:'#3b82f6',
  purple:'#a855f7', cyan:'#06b6d4',
  sleepBg:'#1e2a4a', idleBg:'#f5e6c8', busyBg:'#dbe8f5', attnBg:'#3a2a1a',
  failBg:'#3a1a1a', celebBg:'#fff4d6',
};

// =============================================================================
// DIRECTION A — "Big Character" (character dominant, info below)
// =============================================================================
const DirA = {
  Sleep: () => (
    <Pen>
      <Tint color={C.sleepBg} opacity={0.18}/>
      <CharPlaceholder cx={120} cy={100} size={88} pose="zzz"/>
      <Label x={100} y={155} mono size={10} opacity={.5}>03:42</Label>
      <Label x={6} y={6} size={9} mono opacity={.4}>SLEEP</Label>
    </Pen>
  ),
  Idle: () => (
    <Pen>
      <Tint color={C.idleBg} opacity={0.45}/>
      <CharPlaceholder cx={120} cy={100} size={88} pose="idle·blink"/>
      <Label x={92} y={155} mono size={11}>10:24 AM</Label>
      <Label x={70} y={175} mono size={9} opacity={.6}>standup · 11:00</Label>
      <Label x={6} y={6} size={9} mono opacity={.4}>IDLE</Label>
    </Pen>
  ),
  Busy: () => (
    <Pen>
      <Tint color={C.busyBg} opacity={0.45}/>
      <CharPlaceholder cx={120} cy={100} size={88} pose="typing"/>
      {/* progress arc placeholder */}
      <div style={{position:'absolute', left:96, top:76, width:48, height:48, border:'2px solid #1a1a1a', borderTopColor:'transparent', borderRightColor:'transparent', borderRadius:'50%', opacity:.4}}/>
      <Label x={56} y={155} mono size={11}>refactor auth.ts</Label>
      <Label x={66} y={175} mono size={9} opacity={.6}>2.4k tok · 0:42</Label>
      <Label x={6} y={6} size={9} mono opacity={.4}>BUSY · 64%</Label>
    </Pen>
  ),
  Attention: () => (
    <Pen>
      <Border color={C.amber} width={5}/>
      <Tint color={C.attnBg} opacity={0.15}/>
      <CharPlaceholder cx={120} cy={84} size={72} pose="look-up·?"/>
      <Label x={88} y={132} mono size={10}>Bash</Label>
      <Pill x={44} y={148} w={152} h={18}>rm -rf node_modules</Pill>
      <Box x={28} y={178} w={72} h={36} accent={C.red} r={6} label="✗"/>
      <Box x={140} y={178} w={72} h={36} accent={C.green} r={6} label="✓"/>
    </Pen>
  ),
  Failed: () => (
    <Pen>
      <Border color={C.red} width={5}/>
      <Tint color={C.failBg} opacity={0.2}/>
      <CharPlaceholder cx={120} cy={100} size={84} pose="slumped·!"/>
      <Label x={70} y={158} mono size={11}>build failed</Label>
      <Label x={66} y={178} mono size={9} opacity={.6}>3 tests · exit 1</Label>
    </Pen>
  ),
  Celebrate: () => (
    <Pen>
      <Tint color={C.celebBg} opacity={0.55}/>
      {/* sparkle dots */}
      {[[40,40],[200,50],[60,180],[190,170],[30,110],[210,110]].map(([x,y],i)=>(
        <div key={i} style={{position:'absolute', left:x, top:y, width:4, height:4, background:C.amber, borderRadius:'50%'}}/>
      ))}
      <CharPlaceholder cx={120} cy={92} size={84} pose="jump✨"/>
      <Label x={70} y={150} mono size={11}>pushed to main</Label>
      <Label x={66} y={170} mono size={9} opacity={.6}>deploy: prod ✓</Label>
    </Pen>
  ),
};

// =============================================================================
// DIRECTION B — "Status Bar" (top thin bar with state + meta, character body)
// =============================================================================
const DirB = {
  Sleep: () => (
    <Pen>
      <Tint color={C.sleepBg} opacity={0.18}/>
      <Box x={0} y={0} w={240} h={20} r={0}/>
      <Label x={8} y={4} mono size={9} opacity={.5}>· · ·</Label>
      <Label x={210} y={4} mono size={9} opacity={.5}>03:42</Label>
      <CharPlaceholder cx={120} cy={130} size={88} pose="zzz"/>
    </Pen>
  ),
  Idle: () => (
    <Pen>
      <Tint color={C.idleBg} opacity={0.45}/>
      <Box x={0} y={0} w={240} h={20} r={0}/>
      <Label x={8} y={4} mono size={9}>IDLE</Label>
      <Label x={200} y={4} mono size={9}>10:24</Label>
      <CharPlaceholder cx={120} cy={120} size={84} pose="stretch"/>
      <Label x={62} y={188} mono size={9} opacity={.6}>next: standup 11:00</Label>
    </Pen>
  ),
  Busy: () => (
    <Pen>
      <Tint color={C.busyBg} opacity={0.45}/>
      <Box x={0} y={0} w={240} h={20} r={0}/>
      <Label x={8} y={4} mono size={9}>BUSY · 64%</Label>
      <Label x={170} y={4} mono size={9}>2.4k · 0:42</Label>
      {/* linear progress */}
      <div style={{position:'absolute', left:0, top:18, width:240*0.64, height:2, background:C.blue}}/>
      <CharPlaceholder cx={120} cy={120} size={84} pose="typing"/>
      <Label x={56} y={188} mono size={10}>refactor auth.ts</Label>
    </Pen>
  ),
  Attention: () => (
    <Pen>
      <Border color={C.amber} width={5}/>
      <Box x={0} y={0} w={240} h={20} r={0}/>
      <Label x={8} y={4} mono size={9}>ATTN · Bash</Label>
      <Label x={200} y={4} mono size={9}>?</Label>
      <CharPlaceholder cx={120} cy={70} size={62} pose="look-up"/>
      <Pill x={36} y={120} w={168} h={20}>rm -rf node_modules</Pill>
      <Box x={28} y={156} w={88} h={56} accent={C.red} r={8} label="✗ deny"/>
      <Box x={124} y={156} w={88} h={56} accent={C.green} r={8} label="✓ allow"/>
    </Pen>
  ),
  Failed: () => (
    <Pen>
      <Border color={C.red} width={5}/>
      <Box x={0} y={0} w={240} h={20} r={0}/>
      <Label x={8} y={4} mono size={9}>FAILED · exit 1</Label>
      <Label x={184} y={4} mono size={9}>3 tests</Label>
      <CharPlaceholder cx={120} cy={120} size={84} pose="slumped"/>
      <Label x={68} y={188} mono size={10}>build failed</Label>
    </Pen>
  ),
  Celebrate: () => (
    <Pen>
      <Tint color={C.celebBg} opacity={0.55}/>
      <Box x={0} y={0} w={240} h={20} r={0}/>
      <Label x={8} y={4} mono size={9}>SHIP ✨</Label>
      <Label x={172} y={4} mono size={9}>deploy:prod</Label>
      <CharPlaceholder cx={120} cy={120} size={84} pose="jump"/>
      <Label x={66} y={188} mono size={10}>pushed to main</Label>
    </Pen>
  ),
};

// =============================================================================
// DIRECTION C — "Concentric" (character center, info ringed around it)
// =============================================================================
const DirC = {
  Sleep: () => (
    <Pen>
      <Tint color={C.sleepBg} opacity={0.18}/>
      {/* breathing ring */}
      <div style={{position:'absolute', left:60, top:60, width:120, height:120, border:'1px dashed #9a9a9a', borderRadius:'50%', opacity:.4}}/>
      <CharPlaceholder cx={120} cy={120} size={72} pose="zzz"/>
    </Pen>
  ),
  Idle: () => (
    <Pen>
      <Tint color={C.idleBg} opacity={0.45}/>
      <div style={{position:'absolute', left:50, top:50, width:140, height:140, border:'1.2px solid #1a1a1a', borderRadius:'50%', opacity:.35}}/>
      <CharPlaceholder cx={120} cy={120} size={72} pose="idle"/>
      <Label x={102} y={28} mono size={10}>10:24</Label>
      <Label x={70} y={206} mono size={9} opacity={.6}>standup · 11:00</Label>
    </Pen>
  ),
  Busy: () => (
    <Pen>
      <Tint color={C.busyBg} opacity={0.45}/>
      {/* progress arc 64% */}
      <svg style={{position:'absolute', inset:0}} width={240} height={240}>
        <circle cx={120} cy={120} r={86} fill="none" stroke="#1a1a1a" strokeWidth="2" opacity=".15"/>
        <circle cx={120} cy={120} r={86} fill="none" stroke={C.blue} strokeWidth="3"
          strokeDasharray={`${2*Math.PI*86*0.64} 999`} transform="rotate(-90 120 120)" strokeLinecap="round"/>
      </svg>
      <CharPlaceholder cx={120} cy={120} size={72} pose="typing"/>
      <Label x={108} y={20} mono size={10}>64%</Label>
      <Label x={56} y={210} mono size={9}>refactor auth.ts</Label>
      <Label x={68} y={224} mono size={8} opacity={.6}>2.4k tok · 0:42</Label>
    </Pen>
  ),
  Attention: () => (
    <Pen>
      <Border color={C.amber} width={5}/>
      <CharPlaceholder cx={120} cy={88} size={64} pose="look-up·?"/>
      {/* command in middle ring */}
      <Pill x={32} y={130} w={176} h={20}>$ rm -rf node_modules</Pill>
      <Label x={104} y={154} mono size={9} opacity={.6}>Bash</Label>
      <Box x={26} y={172} w={88} h={50} accent={C.red} r={25} label="✗"/>
      <Box x={126} y={172} w={88} h={50} accent={C.green} r={25} label="✓"/>
    </Pen>
  ),
  Failed: () => (
    <Pen>
      <Border color={C.red} width={5}/>
      <Tint color={C.failBg} opacity={0.18}/>
      <CharPlaceholder cx={120} cy={108} size={72} pose="slumped·!"/>
      <Label x={70} y={170} mono size={10}>build failed</Label>
      <Label x={66} y={188} mono size={9} opacity={.6}>3 tests · exit 1</Label>
      <Label x={86} y={206} mono size={8} opacity={.5}>auth.test.ts</Label>
    </Pen>
  ),
  Celebrate: () => (
    <Pen>
      <Tint color={C.celebBg} opacity={0.55}/>
      <svg style={{position:'absolute',inset:0}} width={240} height={240}>
        {[0,45,90,135,180,225,270,315].map((a,i)=>{
          const r=98, x=120+Math.cos(a*Math.PI/180)*r, y=120+Math.sin(a*Math.PI/180)*r;
          return <circle key={i} cx={x} cy={y} r={3} fill={C.amber}/>;
        })}
      </svg>
      <CharPlaceholder cx={120} cy={108} size={72} pose="jump✨"/>
      <Label x={70} y={172} mono size={10}>pushed to main</Label>
      <Label x={70} y={190} mono size={9} opacity={.6}>deploy: prod ✓</Label>
    </Pen>
  ),
};

// =============================================================================
// DIRECTION D — "Split" (character left, info right column)
// =============================================================================
const DirD = {
  Sleep: () => (
    <Pen>
      <Tint color={C.sleepBg} opacity={0.18}/>
      <CharPlaceholder cx={70} cy={120} size={80} pose="zzz"/>
      <Label x={140} y={108} mono size={11} opacity={.5}>03:42</Label>
      <Label x={140} y={126} mono size={8} opacity={.4}>asleep · 2h</Label>
    </Pen>
  ),
  Idle: () => (
    <Pen>
      <Tint color={C.idleBg} opacity={0.45}/>
      <CharPlaceholder cx={70} cy={120} size={80} pose="idle"/>
      <Label x={138} y={70} mono size={14}>10:24</Label>
      <Label x={138} y={94} mono size={9} opacity={.7}>Mon · Apr 28</Label>
      <div style={{position:'absolute', left:138, top:118, width:80, height:1, background:'#1a1a1a', opacity:.3}}/>
      <Label x={138} y={130} mono size={9} opacity={.7}>NEXT</Label>
      <Label x={138} y={146} mono size={10}>standup</Label>
      <Label x={138} y={162} mono size={9} opacity={.6}>in 36 min</Label>
    </Pen>
  ),
  Busy: () => (
    <Pen>
      <Tint color={C.busyBg} opacity={0.45}/>
      <CharPlaceholder cx={70} cy={110} size={76} pose="typing"/>
      <Label x={138} y={64} mono size={9} opacity={.7}>WORKING</Label>
      <Label x={138} y={80} mono size={11}>refactor</Label>
      <Label x={138} y={96} mono size={11}>auth.ts</Label>
      <div style={{position:'absolute', left:138, top:118, width:80, height:4, background:'#1a1a1a', opacity:.15, borderRadius:2}}/>
      <div style={{position:'absolute', left:138, top:118, width:80*0.64, height:4, background:C.blue, borderRadius:2}}/>
      <Label x={138} y={128} mono size={9}>64%</Label>
      <Label x={138} y={146} mono size={9} opacity={.6}>2.4k tok</Label>
      <Label x={138} y={162} mono size={9} opacity={.6}>0:42 elapsed</Label>
    </Pen>
  ),
  Attention: () => (
    <Pen>
      <Border color={C.amber} width={5}/>
      <CharPlaceholder cx={56} cy={70} size={56} pose="?"/>
      <Label x={104} y={38} mono size={9} opacity={.7}>NEEDS YOU</Label>
      <Label x={104} y={54} mono size={11}>Bash</Label>
      <Pill x={104} y={72} w={120} h={18}>rm -rf node_modules</Pill>
      <Box x={20} y={130} w={94} h={84} accent={C.red} r={10} label="✗ deny"/>
      <Box x={126} y={130} w={94} h={84} accent={C.green} r={10} label="✓ allow"/>
    </Pen>
  ),
  Failed: () => (
    <Pen>
      <Border color={C.red} width={5}/>
      <Tint color={C.failBg} opacity={0.18}/>
      <CharPlaceholder cx={70} cy={120} size={76} pose="slumped"/>
      <Label x={138} y={70} mono size={9} opacity={.7} color={C.red}>FAILED</Label>
      <Label x={138} y={88} mono size={11}>build</Label>
      <Label x={138} y={104} mono size={11}>broke</Label>
      <div style={{position:'absolute', left:138, top:124, width:80, height:1, background:'#1a1a1a', opacity:.3}}/>
      <Label x={138} y={132} mono size={9} opacity={.7}>3 tests</Label>
      <Label x={138} y={148} mono size={9} opacity={.7}>exit 1</Label>
    </Pen>
  ),
  Celebrate: () => (
    <Pen>
      <Tint color={C.celebBg} opacity={0.55}/>
      <CharPlaceholder cx={70} cy={110} size={76} pose="jump✨"/>
      <Label x={138} y={70} mono size={9} opacity={.7} color={C.green}>SHIPPED</Label>
      <Label x={138} y={88} mono size={11}>pushed</Label>
      <Label x={138} y={104} mono size={11}>to main</Label>
      <Label x={138} y={132} mono size={9} opacity={.7}>deploy</Label>
      <Label x={138} y={148} mono size={9} opacity={.7}>prod ✓</Label>
    </Pen>
  ),
};

// =============================================================================
// Section header / annotation card
// =============================================================================
const StickyNote = ({ children, w=280, color='#fef4a8' }) => (
  <div style={{
    width:w, padding:'14px 16px',
    background:color, borderRadius:4,
    boxShadow:'2px 4px 0 rgba(0,0,0,0.08)',
    fontFamily:"'Kalam', cursive", fontSize:14, lineHeight:1.4,
    color:'#5a4a2a', whiteSpace:'pre-wrap',
  }}>{children}</div>
);

const DirectionCaption = ({ name, tagline, pros, cons }) => (
  <StickyNote w={240}>
    <div style={{fontWeight:700, fontSize:16, marginBottom:4}}>{name}</div>
    <div style={{fontStyle:'italic', opacity:.85, marginBottom:8}}>{tagline}</div>
    <div style={{fontSize:12, marginBottom:2}}><b>+ </b>{pros}</div>
    <div style={{fontSize:12}}><b>− </b>{cons}</div>
  </StickyNote>
);

// =============================================================================
// Render
// =============================================================================
const States = ['Sleep','Idle','Busy','Attention','Failed','Celebrate'];

const StateRow = ({ dir, dirName }) => (
  <DCSection id={`row-${dirName}`} title={`Direction ${dirName}`} subtitle={DIR_META[dirName].tagline}>
    {States.map(s => (
      <DCArtboard key={s} id={`${dirName}-${s}`} label={s} width={SIZE} height={SIZE}>
        {React.createElement(dir[s])}
      </DCArtboard>
    ))}
  </DCSection>
);

const DIR_META = {
  A: { tagline: 'BIG CHARACTER · info under feet · character is the screen' },
  B: { tagline: 'STATUS BAR · thin top bar carries state + meta · character body' },
  C: { tagline: 'CONCENTRIC · character center · info on rings around it' },
  D: { tagline: 'SPLIT · character left · meta column right · most data-dense' },
};

function App() {
  return (
    <DesignCanvas>
      <DCSection id="readme" title="AI Working Companion · Wireframe Pass" subtitle="4 layout directions × 6 device states. 480×480 IPS, embedded display.">
        <StickyNote w={520}>
          {`Goal: pick ONE layout direction, then build hi-fi.

Each direction handles the same 6 states (sleep / idle / busy / attention / failed / celebrate) but distributes the character ↔ info ↔ mood differently.

Border ring shows only on ATTENTION (orange, pulsing) + FAILED (red, steady) per your "subtle 8px ring" answer. Mood color shows as a soft tint on the bg in all other states.

Character is a dashed 96×96 placeholder labeled with its pose — Aseprite art slots in later.

After review I'll commit to one direction and ship the hi-fi spec sheet, interactive prototype with the device bezel, and pixel-Claude character sheet.`}
        </StickyNote>
        <DCArtboard id="legend" label="Legend" width={240} height={240}>
          <Pen>
            <Label x={14} y={14} mono size={10} opacity={.7}>LEGEND</Label>
            <Box x={14} y={36} w={64} h={28} r={6}/>
            <Label x={86} y={42} size={11}>UI element</Label>
            <Box x={14} y={72} w={64} h={28} accent={C.amber} r={6}/>
            <Label x={86} y={78} size={11}>state accent</Label>
            <CharPlaceholder cx={42} cy={132} size={48} pose="pose"/>
            <Label x={80} y={120} size={11}>character</Label>
            <Label x={80} y={136} size={10} opacity={.6}>(96×96 pixel art)</Label>
            <div style={{position:'absolute', left:14, top:170, width:64, height:14, border:`3px solid ${C.red}`, borderRadius:4}}/>
            <Label x={86} y={170} size={11}>border ring</Label>
            <Label x={86} y={186} size={10} opacity={.6}>= mood signal</Label>
          </Pen>
        </DCArtboard>
      </DCSection>

      <DCSection id="dirA" title="Direction A · Big Character" subtitle="Character is hero · info as a small caption below · most peripheral-vision friendly">
        {States.map(s => (
          <DCArtboard key={s} id={`A-${s}`} label={s.toLowerCase()} width={SIZE} height={SIZE}>
            {React.createElement(DirA[s])}
          </DCArtboard>
        ))}
        <DCArtboard id="A-note" label="notes" width={240} height={240}>
          <DirectionCaption
            name="A · Big Character"
            tagline="character dominates · info as caption"
            pros="most peripheral-readable · character is the brand · feels alive"
            cons="busy/attention info gets squeezed · ✓✗ buttons cramped"
          />
        </DCArtboard>
      </DCSection>

      <DCSection id="dirB" title="Direction B · Status Bar" subtitle="Thin top bar carries state name + meta · character has full body below">
        {States.map(s => (
          <DCArtboard key={s} id={`B-${s}`} label={s.toLowerCase()} width={SIZE} height={SIZE}>
            {React.createElement(DirB[s])}
          </DCArtboard>
        ))}
        <DCArtboard id="B-note" label="notes" width={240} height={240}>
          <DirectionCaption
            name="B · Status Bar"
            tagline="OS-like top bar + character below"
            pros="state always legible · meta has a fixed home · big buttons fit"
            cons="bar feels too 'computer' · less ambient/emotional"
          />
        </DCArtboard>
      </DCSection>

      <DCSection id="dirC" title="Direction C · Concentric" subtitle="Character at center · info as rings & arcs · progress IS the layout">
        {States.map(s => (
          <DCArtboard key={s} id={`C-${s}`} label={s.toLowerCase()} width={SIZE} height={SIZE}>
            {React.createElement(DirC[s])}
          </DCArtboard>
        ))}
        <DCArtboard id="C-note" label="notes" width={240} height={240}>
          <DirectionCaption
            name="C · Concentric"
            tagline="round screen treated as a dial"
            pros="progress arc is gorgeous · feels like a proper hardware face · TE-coded"
            cons="text on a circle is hard · attention buttons fight the geometry"
          />
        </DCArtboard>
      </DCSection>

      <DCSection id="dirD" title="Direction D · Split" subtitle="Character left · meta column right · most info-dense">
        {States.map(s => (
          <DCArtboard key={s} id={`D-${s}`} label={s.toLowerCase()} width={SIZE} height={SIZE}>
            {React.createElement(DirD[s])}
          </DCArtboard>
        ))}
        <DCArtboard id="D-note" label="notes" width={240} height={240}>
          <DirectionCaption
            name="D · Split"
            tagline="character left · data-card right"
            pros="most data-dense · clean for busy state · character + meta both shown"
            cons="character feels sidelined · less Playdate, more smartwatch"
          />
        </DCArtboard>
      </DCSection>

      <DCSection id="recommendation" title="Recommendation" subtitle="My pick after sketching all four">
        <DCArtboard id="rec" label="pick" width={520} height={300}>
          <div style={{
            width:520, height:300, padding:'20px 24px',
            background:'#fbf8f1', border:'1.5px solid #1a1a1a', borderRadius:24,
            fontFamily:"'Kalam', cursive", fontSize:15, lineHeight:1.5, color:'#1a1a1a',
          }}>
            <div style={{fontSize:20, fontWeight:700, marginBottom:8}}>→ Direction A · Big Character (with a touch of B)</div>
            <div style={{marginBottom:10}}>
              The character IS the product. TE/Playdate/Nothing all win by giving the hero
              element room to breathe. A reads from peripheral vision — you see the pose
              and the mood-color tint and you know the state without parsing text.
            </div>
            <div style={{marginBottom:6}}><b>Borrowing from B:</b> a tiny 12px footer for the meta line on Busy / Failed / Celebrate. State + time live there. No top bar — the character keeps the spotlight.</div>
            <div style={{marginBottom:6}}><b>Borrowing from C:</b> a thin progress arc behind the character on Busy. The arc is geometry, not chrome.</div>
            <div style={{opacity:.7, fontSize:13, marginTop:10, fontFamily:"'JetBrains Mono', monospace"}}>// next: hi-fi at 480×480 with the full design system, motion, character sheet</div>
          </div>
        </DCArtboard>
      </DCSection>
    </DesignCanvas>
  );
}

ReactDOM.createRoot(document.getElementById('root')).render(<App/>);
