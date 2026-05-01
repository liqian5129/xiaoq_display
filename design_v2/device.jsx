// Device — AI Working Companion
// 480×480 IPS round-cornered screen inside a hardware bezel.
// Direction D: character-left / info-right split.
// 6 states: sleep, idle, busy, attention, failed, celebrate.

const { useState, useEffect, useRef } = React;
const { TweaksPanel, useTweaks, TweakSection, TweakRadio, TweakToggle, TweakButton, TweakSelect } = window;
const PixelClaude = window.PixelClaude;

// Spec colors
const C = {
  ink:'#1a1a1a', shadow:'#4a4a4a', mid:'#9a9a9a', white:'#f5f5f5',
  warm:'#f5e6c8', orange:'#cc785c', orangeShadow:'#8b4d3a',
  green:'#4ade80', amber:'#f59e0b', red:'#ef4444',
  blue:'#3b82f6', purple:'#a855f7', cyan:'#06b6d4',
};

// Unified background — one tone across all states. Mood/state is signaled
// by the character pose, the accent color (state pill, progress bar,
// border ring) and motion. Background stays put so the device reads as
// one continuous object.
// Background tones — 4 unified options. Light tones invert the text palette
// (dark fg on light bg) so readability stays high without changing semantics.
const BG_TONES = {
  cream: { bg: '#f4ecd8', light: true,  label: 'Paper cream' },      // Playdate-ish
  slate: { bg: '#cdd2d9', light: true,  label: 'Soft slate' },       // cool overcast
  sky:   { bg: '#dbe8f5', light: true,  label: 'Sky' },              // pale blue
  warm:  { bg: '#1a140c', light: false, label: 'Warm dark' },
  dark:  { bg: '#0f0f0f', light: false, label: 'Deep dark' },
};

const STATES = {
  sleep:     { text:C.mid,    accent:'#6a7a9e', label:'SLEEP' },
  idle_warm: { text:C.warm,   accent:C.warm,   label:'IDLE'  },
  idle_dark: { text:C.warm,   accent:C.warm,   label:'IDLE'  },
  busy:      { text:C.white,  accent:C.blue,   label:'BUSY'  },
  attention: { text:C.white,  accent:C.amber,  label:'ATTN'  },
  failed:    { text:C.white,  accent:C.red,    label:'FAIL'  },
  celebrate: { text:C.white,  accent:C.green,  label:'SHIP'  },
};

// Idle micro-actions cycle (used only when placeholder mode is on)
const IDLE_VARIANTS = ['idle_open','idle_blink','idle_look_left','idle_yawn','idle_open','idle_blink'];

// GIF map per state — uses imported clawd-on-desk character art
const GIF_MAP = {
  sleep: 'assets/gif/clawd-sleeping.gif',
  idle: 'assets/gif/clawd-idle.gif',
  busy: 'assets/gif/clawd-typing.gif',
  attention: 'assets/gif/clawd-notification.gif',
  failed: 'assets/gif/clawd-error.gif',
  celebrate: 'assets/gif/clawd-happy.gif',
};

// === Screen content (480×480 logical, content padded inside) ===

function MetaLabel({ children, color='#9a9a9a', size=14, mono=true, style }) {
  return <div style={{
    fontFamily: mono ? 'inherit' : 'inherit',
    fontSize: size, color,
    letterSpacing: '0.08em',
    textTransform: 'uppercase',
    fontWeight: 500,
    ...style,
  }}>{children}</div>;
}

function Screen({ state, fontFamily, borderMode, charPlaceholder, bgTone, now }) {
  const tone = BG_TONES[bgTone] || BG_TONES.cream;
  const isLight = tone.light;
  const cfgBase = state === 'idle' ? STATES.idle_warm : STATES[state];
  // Invert text on light bgs — primary text becomes near-black, secondary mid-gray.
  const cfg = isLight
    ? { ...cfgBase, text: cfgBase.text === '#9a9a9a' ? '#4a4a4a' : '#1a1a1a' }
    : cfgBase;
  const showBorder = borderMode === 'always' ||
    (borderMode === 'active-only' && (state === 'attention' || state === 'failed'));
  const borderColor = state === 'attention' ? C.amber : state === 'failed' ? C.red : cfg.accent;
  const borderPulsing = state === 'attention';

  // pose for character
  const [idleIdx, setIdleIdx] = useState(0);
  useEffect(() => {
    if (state !== 'idle') return;
    const t = setInterval(() => setIdleIdx(i => (i+1) % IDLE_VARIANTS.length), 1800);
    return () => clearInterval(t);
  }, [state]);

  const [typingFrame, setTypingFrame] = useState(0);
  useEffect(() => {
    if (state !== 'busy') return;
    const t = setInterval(() => setTypingFrame(f => 1-f), 220);
    return () => clearInterval(t);
  }, [state]);

  // sparkles for celebrate (mounted timestamps)
  const [sparkleKey, setSparkleKey] = useState(0);
  useEffect(() => { if (state === 'celebrate') setSparkleKey(k => k+1); }, [state]);

  let pose = 'idle_open';
  if (state === 'sleep') pose = 'sleep';
  else if (state === 'idle') pose = IDLE_VARIANTS[idleIdx];
  else if (state === 'busy') pose = typingFrame ? 'busy_typing_a' : 'busy_typing_b';
  else if (state === 'attention') pose = 'attention';
  else if (state === 'failed') pose = 'failed';
  else if (state === 'celebrate') pose = 'celebrate';

  const time = now.toLocaleTimeString([], { hour:'2-digit', minute:'2-digit', hour12:false });
  const dateLabel = now.toLocaleDateString([], { weekday:'short', month:'short', day:'numeric' }).toUpperCase();

  // Layout grid: 480×480, 32px outer padding (after 8px border zone)
  // character zone left ~200×200, info column right
  const bg = tone.bg;
  return (
    <div style={{
      position:'relative', width:480, height:480,
      background: bg, color: cfg.text,
      fontFamily,
      overflow:'hidden',
      borderRadius: 28, // matches inner-screen radius
      animation: state === 'failed' ? 'shake-x 320ms cubic-bezier(.36,.07,.19,.97)' : 'none',
    }}>
      {/* breathing background tint for sleep/idle */}
      {(state === 'sleep' || state === 'idle') && (
        <div style={{
          position:'absolute', inset:0,
          background: `radial-gradient(circle at 50% 55%, ${cfg.accent}22 0%, transparent 60%)`,
          animation: 'breath 4000ms ease-in-out infinite',
          pointerEvents:'none',
        }}/>
      )}

      {/* celebrate rainbow burst overlay */}
      {state === 'celebrate' && (
        <CelebrateBurst key={sparkleKey} />
      )}

      {/* state label (top-left, monospace, like a system tag) */}
      <div style={{
        position:'absolute', top: 28, left: 32,
        display:'flex', alignItems:'center', gap:8,
        fontSize: 14, letterSpacing:'0.14em', fontWeight: 600,
        color: state === 'sleep' ? '#5a6a8e' : cfg.accent,
      }}>
        <span style={{
          width:8, height:8, borderRadius: state === 'failed' ? 1 : '50%',
          background: state === 'attention' ? cfg.accent : cfg.accent,
          animation: state === 'busy' || state === 'idle' ? 'breath 2000ms ease-in-out infinite' : 'none',
        }}/>
        {cfg.label}
      </div>

      {/* time top-right */}
      <div style={{
        position:'absolute', top:28, right:32,
        fontSize: 14, letterSpacing:'0.1em', fontWeight: 500,
        color: state === 'sleep' ? '#3a4a6e' : C.mid,
      }}>{time}</div>

      {/* CHARACTER ZONE — left half (1.2× size, shifted further up) */}
      <div style={{
        position:'absolute', left: 0, top: 10, width: 240, height: 280,
        display:'flex', alignItems:'center', justifyContent:'center',
        flexDirection: 'column',
      }}>
        <CharacterPanel
          state={state}
          pose={pose}
          placeholder={charPlaceholder}
          accent={cfg.accent}
        />
      </div>

      {/* INFO COLUMN — right half. Narrower on attention so buttons can
          span the full width below. */}
      <div style={{
        position:'absolute', right: 32, top: 90,
        width: state === 'attention' ? 200 : 220,
        height: state === 'attention' ? 230 : 320,
        display:'flex', flexDirection:'column',
      }}>
        <InfoPanel state={state} cfg={cfg} time={time} dateLabel={dateLabel} />
      </div>

      {/* Bottom buttons for attention */}
      {state === 'attention' && (
        <AttentionButtons />
      )}

      {/* border ring */}
      {showBorder && (
        <div style={{
          position:'absolute', inset:0,
          border: `8px solid ${borderColor}`,
          borderRadius: 28,
          pointerEvents:'none',
          animation: borderPulsing ? 'pulse-border 2000ms ease-in-out infinite' : 'none',
          boxShadow: `inset 0 0 16px ${borderColor}55`,
        }}/>
      )}
    </div>
  );
}

// ─── Character with pose-specific decorations (z's, ?, !, sparkles, thought bubble)
function CharacterPanel({ state, pose, placeholder, accent }) {
  const charBox = (
    <div style={{ position:'relative', width:160, height:160 }}>
      {placeholder ? (
        <div style={{
          width:'100%', height:'100%',
          border:'1.5px dashed #6a6a6a',
          borderRadius:8,
          display:'flex', flexDirection:'column',
          alignItems:'center', justifyContent:'center',
          fontFamily:'JetBrains Mono, monospace',
          fontSize:11, color:'#6a6a6a', letterSpacing:'0.1em',
          background: 'rgba(154,154,154,0.05)',
          gap: 4,
        }}>
          <div style={{opacity:.7}}>CHARACTER</div>
          <div style={{opacity:.5, fontSize:9}}>96 × 96 px</div>
          <div style={{
            marginTop:8, padding:'2px 6px',
            background:'rgba(154,154,154,0.15)', borderRadius:2,
            fontSize:9, color:accent, opacity:.85,
          }}>{pose.replace('_','·')}</div>
        </div>
      ) : (
        <div style={{
          width:'100%', height:'100%',
          display:'flex', alignItems:'center', justifyContent:'center',
        }}>
          <img
            src={GIF_MAP[state] || GIF_MAP.idle}
            alt={state}
            style={{
              width: 240, height: 240,
              imageRendering: 'pixelated',
              objectFit: 'contain',
            }}
          />
        </div>
      )}

      {/* celebrate sparkles overlay (in addition to GIF) */}
      {state === 'celebrate' && !placeholder && false && (
        <>
          {[
            [-10, -10, 0, C.amber], [156, -8, 200, C.green],
            [-14, 100, 400, C.purple], [160, 110, 600, C.amber],
            [70, -16, 100, C.green], [80, 158, 800, C.amber],
          ].map(([x,y,delay,color], i) => (
            <div key={i} style={{
              position:'absolute', left: x, top: y,
              width: 8, height: 8,
              animation: `sparkle 1200ms ease-out ${delay}ms infinite`,
              opacity: 0,
            }}>
              <div style={{
                position:'absolute', left:3, top:0, width:2, height:8, background: color,
              }}/>
              <div style={{
                position:'absolute', left:0, top:3, width:8, height:2, background: color,
              }}/>
            </div>
          ))}
        </>
      )}
    </div>
  );

  return charBox;
}

// ─── Info column for each state
function InfoPanel({ state, cfg, time, dateLabel }) {
  if (state === 'sleep') {
    return (
      <div style={{ marginTop: 60 }}>
        <div style={{ fontSize: 36, fontWeight: 500, color: '#5a6a8e', letterSpacing: '0.04em' }}>{time}</div>
        <div style={{ fontSize: 12, color: '#3a4a6e', marginTop: 12, letterSpacing:'0.14em' }}>ASLEEP · 2H 14M</div>
      </div>
    );
  }
  if (state === 'idle') {
    return (
      <div style={{ marginTop: 30 }}>
        <div style={{ fontSize: 56, fontWeight: 500, color: cfg.text, letterSpacing: '-0.02em', lineHeight: 1 }}>{time}</div>
        <div style={{ fontSize: 13, color: C.mid, marginTop: 12, letterSpacing: '0.14em', fontWeight: 500 }}>{dateLabel}</div>
        <div style={{ height: 1, background: '#3a3a3a', margin: '24px 0 20px', width: 64 }}/>
        <div style={{ fontSize: 11, color: C.mid, letterSpacing: '0.14em', marginBottom: 6 }}>NEXT</div>
        <div style={{ fontSize: 18, fontWeight: 500, color: cfg.text }}>standup</div>
        <div style={{ fontSize: 12, color: C.mid, marginTop: 4 }}>in 36 min</div>
      </div>
    );
  }
  if (state === 'busy') {
    return (
      <div style={{ marginTop: 12 }}>
        <div style={{ fontSize: 11, color: cfg.accent, letterSpacing: '0.14em', marginBottom: 8, fontWeight: 600 }}>WORKING</div>
        <div style={{ fontSize: 22, fontWeight: 500, color: cfg.text, lineHeight: 1.15, letterSpacing: '-0.01em' }}>refactor<br/>auth.ts</div>
        {/* Progress arc */}
        <div style={{ marginTop: 24 }}>
          <ProgressBar value={0.64} color={cfg.accent} />
          <div style={{ display:'flex', justifyContent:'space-between', marginTop: 8 }}>
            <span style={{ fontSize: 12, color: cfg.text, fontWeight:600 }}>64%</span>
            <span style={{ fontSize: 11, color: C.mid }}>0:42</span>
          </div>
        </div>
        <div style={{ marginTop: 22, fontSize: 11, color: C.mid, letterSpacing:'0.1em' }}>
          <span style={{ color: C.purple }}>◆</span> 2.4K TOK
          <span style={{ marginLeft: 14, color: C.cyan }}>◇</span> 14 EDITS
        </div>
      </div>
    );
  }
  if (state === 'attention') {
    return (
      <div style={{ marginTop: 8 }}>
        <div style={{ fontSize: 11, color: cfg.accent, letterSpacing: '0.14em', marginBottom: 8, fontWeight: 700 }}>NEEDS YOU</div>
        <div style={{
          fontSize: 12, color: cfg.accent, marginBottom: 8,
          letterSpacing: '0.1em', fontWeight: 600,
        }}>TOOL · BASH</div>
        <div style={{
          fontSize: 14, color: cfg.text,
          padding: '10px 12px',
          background: 'rgba(245,158,11,0.10)',
          border: `1px solid ${cfg.accent}66`,
          borderRadius: 6,
          fontFamily: 'JetBrains Mono, ui-monospace, monospace',
          wordBreak: 'break-word', lineHeight: 1.3,
        }}>$ rm -rf<br/>node_modules</div>
        <div style={{ fontSize: 11, color: C.mid, marginTop: 12, letterSpacing:'0.1em' }}>
          waiting · 8s
        </div>
      </div>
    );
  }
  if (state === 'failed') {
    return (
      <div style={{ marginTop: 12 }}>
        <div style={{ fontSize: 11, color: cfg.accent, letterSpacing: '0.14em', marginBottom: 8, fontWeight: 700 }}>FAILED</div>
        <div style={{ fontSize: 24, fontWeight: 500, color: cfg.text, lineHeight: 1.1, letterSpacing: '-0.01em' }}>build<br/>broke</div>
        <div style={{ height: 1, background: '#3a1a1a', margin: '24px 0 18px', width: 64 }}/>
        <div style={{ fontSize: 13, color: cfg.text, marginBottom: 4 }}>
          <span style={{ color: cfg.accent }}>3</span> tests failing
        </div>
        <div style={{ fontSize: 12, color: C.mid }}>auth.test.ts</div>
        <div style={{ fontSize: 11, color: C.mid, marginTop: 16, letterSpacing:'0.1em' }}>EXIT 1 · 0:58 ELAPSED</div>
      </div>
    );
  }
  if (state === 'celebrate') {
    return (
      <div style={{ marginTop: 12 }}>
        <div style={{ fontSize: 11, color: cfg.accent, letterSpacing: '0.14em', marginBottom: 8, fontWeight: 700 }}>SHIPPED</div>
        <div style={{ fontSize: 22, fontWeight: 500, color: cfg.text, lineHeight: 1.15, letterSpacing: '-0.01em' }}>pushed<br/>to main</div>
        <div style={{ height: 1, background: '#1a3a28', margin: '24px 0 18px', width: 64 }}/>
        <div style={{ fontSize: 12, color: cfg.text, marginBottom: 4 }}>
          <span style={{ color: cfg.accent }}>✓</span> deploy: prod
        </div>
        <div style={{ fontSize: 12, color: cfg.text }}>
          <span style={{ color: cfg.accent }}>✓</span> 124 tests pass
        </div>
        <div style={{ fontSize: 11, color: C.mid, marginTop: 16, letterSpacing:'0.1em' }}>+842 −317 · a4f29c</div>
      </div>
    );
  }
  return null;
}

function ProgressBar({ value, color }) {
  return (
    <div style={{
      width:'100%', height: 4, background: 'rgba(154,154,154,0.18)',
      borderRadius: 2, overflow: 'hidden', position:'relative',
    }}>
      <div style={{
        width: `${value*100}%`, height:'100%',
        background: color, transition: 'width 400ms ease',
      }}/>
    </div>
  );
}

function AttentionButtons() {
  return (
    <div style={{
      position:'absolute', bottom: 28, left: 32, right: 32,
      display:'flex', gap: 14,
    }}>
      <Button kind="deny" />
      <Button kind="allow" />
    </div>
  );
}

function Button({ kind }) {
  const isAllow = kind === 'allow';
  const color = isAllow ? C.green : C.red;
  return (
    <div style={{
      flex:1, height: 64, borderRadius: 10,
      border: `2px solid ${color}`,
      background: `${color}15`,
      color,
      display:'flex', alignItems:'center', justifyContent:'center',
      fontFamily:'JetBrains Mono, monospace',
      fontSize: 15, fontWeight: 700, letterSpacing:'0.14em',
      gap: 10,
    }}>
      <span style={{ fontSize: 22 }}>{isAllow ? '✓' : '✗'}</span>
      {isAllow ? 'ALLOW' : 'DENY'}
    </div>
  );
}

function CelebrateBurst() {
  // 8 stripes spanning full width — rotated streaks needed to start further
  // left and extend further right so they cover the whole 480px after rotation.
  const stripes = [
    '#cc785c', '#f59e0b', '#4ade80', '#06b6d4',
    '#3b82f6', '#a855f7', '#cc785c', '#f59e0b',
  ];
  return (
    <div style={{
      position:'absolute', inset:0,
      pointerEvents:'none', overflow:'hidden',
      animation: 'rainbow-fade 1500ms ease-out forwards',
      borderRadius: 28,
    }}>
      {stripes.map((color, i) => (
        <div key={i} style={{
          position:'absolute',
          left: `${i * 13 - 5}%`, top: -80,
          width: 28, height: 720,
          background: color, opacity: 0.20,
          transform: 'rotate(15deg)',
          transformOrigin: 'center',
          animation: `breath 900ms ease-out ${i*40}ms`,
        }}/>
      ))}
    </div>
  );
}

// ─── Hardware Bezel ────────────────────────────────────────────
// TE-inspired: brushed neutral chassis, rounded square, screen recessed,
// small cap status pin top, a brand etched at the bottom, and two
// feet at the base.
function DeviceBezel({ children, scale = 1 }) {
  const W = 620, H = 700;
  return (
    <div style={{
      width: W * scale, height: H * scale,
      transformOrigin:'top center',
      transform: `scale(${scale})`,
      position:'relative',
    }}>
      <div style={{
        width: W, height: H,
        background:'linear-gradient(180deg, #d8d4cc 0%, #b8b3a8 100%)',
        borderRadius: 56,
        boxShadow:
          '0 30px 60px rgba(0,0,0,0.5), ' +
          '0 6px 12px rgba(0,0,0,0.3), ' +
          'inset 0 1px 0 rgba(255,255,255,0.5), ' +
          'inset 0 -2px 4px rgba(0,0,0,0.15)',
        position:'relative',
        padding: 60,
        transform: scale === 1 ? 'none' : 'none',
      }}>
        {/* tiny status pin */}
        <div style={{
          position:'absolute', top: 22, left: '50%', transform:'translateX(-50%)',
          width: 6, height: 6, borderRadius: '50%',
          background: '#888', boxShadow:'inset 0 1px 2px rgba(0,0,0,0.4)',
        }}/>

        {/* speaker grille / vent dots */}
        <div style={{
          position:'absolute', top: 36, right: 40,
          display:'flex', gap: 5,
        }}>
          {[0,1,2,3].map(i => (
            <div key={i} style={{
              width: 4, height: 4, borderRadius: '50%',
              background:'#888', boxShadow:'inset 0 1px 1px rgba(0,0,0,0.3)',
            }}/>
          ))}
        </div>

        {/* screen well */}
        <div style={{
          width: 500, height: 500,
          background: '#000',
          borderRadius: 36,
          padding: 10,
          boxShadow:
            'inset 0 4px 12px rgba(0,0,0,0.6), ' +
            'inset 0 -1px 2px rgba(255,255,255,0.05), ' +
            '0 0 0 1px rgba(0,0,0,0.6)',
        }}>
          <div style={{
            width:'100%', height:'100%',
            borderRadius: 28, overflow:'hidden',
            position:'relative',
          }}>
            {children}
          </div>
        </div>

        {/* etched brand */}
        <div style={{
          position:'absolute', bottom: 26, left: '50%', transform:'translateX(-50%)',
          fontFamily:'JetBrains Mono, monospace',
          fontSize: 11, fontWeight:600,
          color:'rgba(60,55,50,0.55)',
          letterSpacing: '0.5em',
          textTransform:'uppercase',
        }}>COMPANION</div>

        {/* model number */}
        <div style={{
          position:'absolute', bottom: 12, right: 28,
          fontFamily:'JetBrains Mono, monospace',
          fontSize: 9, color:'rgba(60,55,50,0.4)',
          letterSpacing: '0.18em',
        }}>CMP-01 · 480²</div>
      </div>

      {/* Feet shadow */}
      <div style={{
        position:'absolute', bottom: -20, left: '15%', width: '70%', height: 30,
        background:'radial-gradient(ellipse, rgba(0,0,0,0.4) 0%, transparent 70%)',
        filter:'blur(4px)',
      }}/>
    </div>
  );
}

// ─── Main App ────────────────────────────────────────────────
const TWEAK_DEFAULTS = /*EDITMODE-BEGIN*/{
  "state": "idle",
  "typeface": "JetBrains Mono",
  "borderMode": "active-only",
  "characterPlaceholder": false,
  "idleDark": false,
  "bgTone": "cream",
  "autoDemo": false
}/*EDITMODE-END*/;

const FONT_MAP = {
  'JetBrains Mono': "'JetBrains Mono', ui-monospace, monospace",
  'IBM Plex Mono': "'IBM Plex Mono', ui-monospace, monospace",
  'Inter': "'Inter', system-ui, sans-serif",
};

const DEMO_SEQUENCE = [
  ['idle', 4000],
  ['busy', 5000],
  ['attention', 5000],
  ['celebrate', 2500],
  ['idle', 3000],
  ['busy', 4000],
  ['failed', 4000],
  ['sleep', 4000],
];

function App() {
  const [tweaks, setTweak] = useTweaks(TWEAK_DEFAULTS);
  const [now, setNow] = useState(new Date());
  useEffect(() => {
    const t = setInterval(() => setNow(new Date()), 1000);
    return () => clearInterval(t);
  }, []);

  // auto-demo cycle
  useEffect(() => {
    if (!tweaks.autoDemo) return;
    let i = 0; let cancelled = false;
    function tick() {
      if (cancelled) return;
      const [s, dur] = DEMO_SEQUENCE[i % DEMO_SEQUENCE.length];
      setTweak('state', s);
      setTimeout(() => { i++; tick(); }, dur);
    }
    tick();
    return () => { cancelled = true; };
    // eslint-disable-next-line
  }, [tweaks.autoDemo]);

  return (
    <div style={{
      minHeight:'100vh', display:'flex', flexDirection:'column',
      alignItems:'center', justifyContent:'center', padding:'48px 24px',
      gap: 32,
    }}>
      <div style={{ textAlign:'center', maxWidth: 760 }}>
        <div style={{ fontSize: 11, letterSpacing:'0.3em', color:'#8a8a8a', marginBottom: 12, fontWeight: 600 }}>AI WORKING COMPANION · CMP-01</div>
        <div style={{ fontSize: 28, fontWeight: 600, color:'#f5f5f5', letterSpacing:'-0.01em' }}>Direction D · Split layout</div>
        <div style={{ fontSize: 14, color:'#9a9a9a', marginTop: 8, fontFamily: 'Inter, system-ui, sans-serif' }}>
          Character left · meta column right · 480×480 IPS · LVGL 9.x render target
        </div>
      </div>

      <DeviceBezel>
        <Screen
          state={tweaks.state}
          fontFamily={FONT_MAP[tweaks.typeface] || FONT_MAP['JetBrains Mono']}
          borderMode={tweaks.borderMode}
          charPlaceholder={tweaks.characterPlaceholder}
          bgTone={tweaks.bgTone || 'warm'}
          now={now}
        />
      </DeviceBezel>

      {/* state pill row beneath device */}
      <div style={{
        display:'flex', gap: 8, flexWrap:'wrap', justifyContent:'center',
        background:'#0e0e0e', padding: '10px 14px', borderRadius: 100,
        border:'1px solid #2a2a2a',
      }}>
        {['sleep','idle','busy','attention','failed','celebrate'].map(s => {
          const cfg = STATES[s] || STATES.idle_warm;
          const active = tweaks.state === s;
          return (
            <button key={s} onClick={() => setTweak('state', s)} style={{
              padding: '8px 14px', borderRadius: 100,
              border: active ? `1px solid ${cfg.accent}` : '1px solid transparent',
              background: active ? `${cfg.accent}22` : 'transparent',
              color: active ? cfg.accent : '#9a9a9a',
              fontFamily:'JetBrains Mono, monospace', fontSize: 12,
              fontWeight: 600, letterSpacing:'0.1em', textTransform:'uppercase',
              cursor:'pointer', transition:'all .15s',
            }}>{s}</button>
          );
        })}
      </div>

      <div style={{
        fontFamily: 'JetBrains Mono, monospace', fontSize: 11, color:'#5a5a5a',
        letterSpacing:'0.1em', textAlign:'center', maxWidth: 600,
      }}>
        // toggle "Tweaks" in the toolbar to swap typeface, border mode,<br/>
        // character placeholder vs. pixel art, idle background, and auto-demo
      </div>

      <TweaksPanel title="Tweaks">
        <TweakSection title="State" subtitle="Current device state">
          <TweakSelect
            label="Active state"
            value={tweaks.state}
            options={[
              {value:'sleep', label:'Sleep — long idle'},
              {value:'idle', label:'Idle — default'},
              {value:'busy', label:'Busy — AI working'},
              {value:'attention', label:'Attention — needs you'},
              {value:'failed', label:'Failed — task errored'},
              {value:'celebrate', label:'Celebrate — shipped'},
            ]}
            onChange={v => setTweak('state', v)}
          />
          <TweakToggle
            label="Auto-demo cycle"
            checked={tweaks.autoDemo}
            onChange={v => setTweak('autoDemo', v)}
            hint="Cycles through states every few seconds"
          />
        </TweakSection>

        <TweakSection title="Typography">
          <TweakRadio
            label="Typeface"
            value={tweaks.typeface}
            options={['JetBrains Mono','IBM Plex Mono','Inter']}
            onChange={v => setTweak('typeface', v)}
          />
        </TweakSection>

        <TweakSection title="Border ring" subtitle="Ambient mood signal">
          <TweakRadio
            label="Mode"
            value={tweaks.borderMode}
            options={[
              {value:'active-only', label:'Active only'},
              {value:'always', label:'Always on'},
              {value:'never', label:'Never'},
            ]}
            onChange={v => setTweak('borderMode', v)}
          />
        </TweakSection>

        <TweakSection title="Character">
          <TweakToggle
            label="Show as placeholder"
            checked={tweaks.characterPlaceholder}
            onChange={v => setTweak('characterPlaceholder', v)}
            hint="Toggle between pixel-art Claude and 96×96 placeholder"
          />
        </TweakSection>

        <TweakSection title="Background tone">
          <TweakRadio
            label="Tone"
            value={tweaks.bgTone || 'cream'}
            options={[
              {value:'cream', label:'Paper cream'},
              {value:'slate', label:'Soft slate'},
              {value:'sky',   label:'Sky'},
              {value:'warm',  label:'Warm dark'},
              {value:'dark',  label:'Deep dark'},
            ]}
            onChange={v => setTweak('bgTone', v)}
            hint="Light tones invert text to dark"
          />
        </TweakSection>

        <TweakSection title="Links">
          <TweakButton onClick={() => window.open('Design System.html','_blank')}>Open design system spec →</TweakButton>
          <TweakButton onClick={() => window.open('Character Sheet.html','_blank')}>Open character sheet →</TweakButton>
        </TweakSection>
      </TweaksPanel>
    </div>
  );
}

ReactDOM.createRoot(document.getElementById('root')).render(<App/>);
