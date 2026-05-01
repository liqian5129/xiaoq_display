// Pixel Clawd — restyled to match the rullerzhou-afk/clawd-on-desk character.
// Silhouette: simple flat-front body block, no antenna. Two black bar eyes.
// Tiny arm pixels poking out left/right, two stub legs at base, occasional
// floor shadow line. Renders on a 16-wide × 12-tall logical grid (16:12),
// scaled up. Color codes match the GIF reference closely.

const PALETTE = {
  '.': 'transparent',
  o: '#dd866c',  // body
  s: '#b85a44',  // body shadow / arm
  k: '#1a1a1a',  // ink (eyes, mouth)
  w: '#f5f5f5',  // white (sleep eyes / teeth)
  G: '#4ade80',  // green
  y: '#f59e0b',  // amber
  r: '#ef4444',  // red
  b: '#3b82f6',  // blue
  p: '#a855f7',  // purple
  c: '#06b6d4',  // cyan
  g: '#9aa9b5',  // gray (z letters / antenna of sleep)
};

// Each pose: 16 wide × 12 tall = 12 rows of 16 chars.
const W = 16, H = 12;
const pad = (rows) => rows.map(r => (r + '................').slice(0, W));

const POSES = {
  idle_open: pad([
    '................',
    '................',
    '................',
    '................',
    '....oooooooo....',
    '...ooooooooooo..',
    '...oookoookooo..',
    '...oookoookooo..',  // bar eyes
    '..sooooooooooos.',
    '..sooooooooooos.',
    '....oo....oo....',
    '...kkk....kkk...',  // floor shadow line under feet
  ]),
  idle_blink: pad([
    '................',
    '................',
    '................',
    '................',
    '....oooooooo....',
    '...ooooooooooo..',
    '...ooooooooooo..',
    '...ooooooooooo..',  // closed eyes
    '..sooooooooooos.',
    '..sooooooooooos.',
    '....oo....oo....',
    '...kkk....kkk...',
  ]),
  idle_look_left: pad([
    '................',
    '................',
    '................',
    '................',
    '....oooooooo....',
    '...ooooooooooo..',
    '...okoookoooo o.',
    '...okoookoooo o.',  // pupils shifted left
    '..sooooooooooos.',
    '..sooooooooooos.',
    '....oo....oo....',
    '...kkk....kkk...',
  ]),
  idle_yawn: pad([
    '................',
    '................',
    '................',
    '................',
    '....oooooooo....',
    '...ooooooooooo..',
    '...oookoookooo..',
    '...oookoookooo..',
    '..sooooooooooos.',
    '..soookkkkooosos',  // open mouth
    '....oo....oo....',
    '...kkk....kkk...',
  ]),
  sleep: pad([
    '................',
    '................',
    '...........gg...',  // tiny "z" floating
    '............gg..',
    '...........g....',
    '..........gg....',
    '....oooooooo....',
    '...okoookoookoo.',  // closed slits (k = - shape via line)
    '...ooooooooooo..',
    '..sooooooooooos.',
    '....oo....oo....',
    '...kkk....kkk...',
  ]),
  busy_typing_a: pad([
    '................',
    '................',
    '....bbbbbbbbb...',  // thought bubble / monitor top hint
    '....b.bbbbb...b.',
    '....oooooooo....',
    '...ooooooooooo..',
    '...oookoookooo..',
    '...oookoookooo..',
    '..sooooooooooos.',
    '..ssoooooooooss.',
    '...sso....oss...',  // arms reaching forward (alt frame A)
    '....k........k..',
  ]),
  busy_typing_b: pad([
    '................',
    '................',
    '....bbbbbbbbb...',
    '....b.bbbbb...b.',
    '....oooooooo....',
    '...ooooooooooo..',
    '...oookoookooo..',
    '...oookoookooo..',
    '..sooooooooooos.',
    '..oosoooooooos..',
    '....so....os....',  // arms shifted (alt frame B)
    '...kkk....kkk...',
  ]),
  attention: pad([
    '..............y.',
    '..............y.',  // ! tail
    '..............y.',
    '..............y.',
    '....oooooooo....',
    '...ooooooooooo..',
    '...oo k.. k oo..',  // wide concerned eyes
    '...oo k.. k oo..',
    '..sooooooooooos.',
    '..soookkkooooss.',  // small mouth / worried
    '....oo....oo....',
    '...kkk....kkk...',
  ]),
  failed: pad([
    '..............r.',
    '..............rr',  // ! mark
    '..............r.',
    '..............r.',
    '................',
    '....oooooooo....',  // shifted down (slumped)
    '...ooooooooooo..',
    '...okkookkooooo.',  // x eyes
    '...okkookkooooo.',
    '..sssssssssssss.',
    '....s......s....',
    '...kkkkkkkkkkk..',
  ]),
  celebrate: pad([
    '...y.........y..',  // sparkles around top
    '..yy..G......y..',
    '...y.........G..',
    '....oooooooo....',
    '...ooooooooooo..',
    '...ookoookoooo..',  // happy eyes (closed arc here represented as bar)
    '...ookoookoooo..',
    '..sooooooooooos.',
    '..soowwwwwoooss.',  // open smile
    '...sso....oss...',
    '....oo....oo....',
    '..yy.kkkkkkk.yy.',
  ]),
};

function PixelClaude({ pose = 'idle_open', size = 96, glow = null, style }) {
  const rows = POSES[pose] || POSES.idle_open;
  const unit = size / W;
  const pixels = [];
  for (let y = 0; y < H; y++) {
    const row = rows[y] || '';
    for (let x = 0; x < W; x++) {
      const c = row[x] || '.';
      if (c === '.') continue;
      const color = PALETTE[c] || '#000';
      pixels.push(
        <div key={`${x}-${y}`} style={{
          position: 'absolute',
          left: x * unit,
          top: y * unit,
          width: Math.ceil(unit + 0.6),
          height: Math.ceil(unit + 0.6),
          background: color,
        }}/>
      );
    }
  }
  return (
    <div className="px-stage" style={{
      position: 'relative',
      width: size,
      height: size * (H / W),
      filter: glow ? `drop-shadow(0 0 ${unit*1.5}px ${glow})` : 'none',
      ...style,
    }}>
      {pixels}
    </div>
  );
}

window.PixelClaude = PixelClaude;
window.POSES = POSES;
window.PIXEL_PALETTE = PALETTE;
