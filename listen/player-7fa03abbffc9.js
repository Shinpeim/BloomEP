'use strict';
const $ = id => document.getElementById(id);
const consolePanel = document.querySelector('.console');
const switches = [...document.querySelectorAll('.switch button')];
const chapters = [...document.querySelectorAll('.chapters button')];
const links = [...document.querySelectorAll('footer a[download]')];
const canvas = document.querySelector('canvas');
const duration = Number($('seek').max);
let context, buffers, nodes = [], active = 1;
let offset = 0, origin = 0, looping = false, from = 0, to = duration;
let frame;
function draw() {
  if (!buffers) return;
  const wave = buffers[active];
  const left = wave.getChannelData(0), right = wave.getChannelData(1);
  const {width, height} = canvas.getBoundingClientRect();
  const ratio = window.devicePixelRatio || 1;
  canvas.width = Math.round(width * ratio);
  canvas.height = Math.round(height * ratio);
  const pen = canvas.getContext('2d');
  pen.scale(ratio, ratio);
  pen.fillStyle = getComputedStyle(consolePanel).getPropertyValue('--accent');
  const count = Math.floor(width / 3);
  for (let i = 0; i < count; i++) {
    let peak = 0;
    for (let j = Math.floor(i * left.length / count); j < (i+1) * left.length / count; j++) {
      peak = Math.max(peak, Math.abs(left[j]), Math.abs(right[j]));
    }
    const h = Math.min(height - 3, Math.max(2, Math.sqrt(peak) * height * 1.55));
    pen.fillRect(i * width / count, (height-h)/2, 1.8, h);
  }
}
function select(i) {
  active = i;
  consolePanel.dataset.active = i;
  switches.forEach((button, k) => button.setAttribute('aria-pressed', k === i));
  const now = context.currentTime;
  nodes.forEach(({gain}, k) => {
    const level = gain.gain;
    level.cancelScheduledValues(now);
    level.setValueAtTime(level.value, now);
    level.linearRampToValueAtTime(k === i ? 1 : 0, now + 0.015);
  });
  draw();
}
function position() {
  if (!nodes.length) return offset;
  const t = offset + Math.max(0, context.currentTime - origin);
  return looping ? from + (t - from) % (to-from) : Math.min(duration, t);
}
function refresh() {
  const time = position();
  $('seek').value = time;
  $('needle').style.left = (100*time/duration) + '%';
  $('clock').textContent = Math.floor(time/60) + ':' + (time%60).toFixed(1).padStart(4,'0');
  if (nodes.length) {
    if (!looping && time >= duration) return stop(0);
    frame = requestAnimationFrame(refresh);
  }
}
function stop(at = position()) {
  cancelAnimationFrame(frame);
  for (const {source, gain} of nodes) {
    source.stop();
    source.disconnect();
    gain.disconnect();
  }
  nodes = [];
  offset = at;
  $('play').setAttribute('aria-label','再生');
  $('play').querySelector('path').setAttribute('d','M6 3 21 12 6 21Z');
  refresh();
}
function play() {
  if (!buffers) return;
  context.resume().catch(failed);
  if (offset >= duration || (looping && (offset < from || offset >= to))) offset = looping ? from : 0;
  origin = context.currentTime + .025;
  nodes = buffers.map((buffer,i) => {
    const source = context.createBufferSource(), gain = context.createGain();
    source.buffer = buffer;
    source.loop = looping;
    source.loopStart = from;
    source.loopEnd = to;
    gain.gain.value = i === active ? 1 : 0;
    source.connect(gain).connect(context.destination);
    source.start(origin,offset);
    return {source,gain};
  });
  $('play').setAttribute('aria-label','一時停止');
  $('play').querySelector('path').setAttribute('d','M5 4h5v16H5zM14 4h5v16h-5z');
  refresh();
}
function jump(at, autoplay = !!nodes.length) {
  stop(at);
  if (autoplay) play();
}
function range(on, start, end, restart = false) {
  const current = position();
  const playing = !!nodes.length;
  looping = on;
  from = start;
  to = end;
  $('loop').setAttribute('aria-pressed',on);
  $('bounds').hidden = !on;
  $('start').value = from;
  $('end').value = to;
  $('shade').style.left = (100*from/duration) + '%';
  $('shade').style.width = on ? (100*(to-from)/duration) + '%' : '0';
  chapters.forEach(button => button.setAttribute('aria-pressed',
    on && from === Number(button.dataset.from) && to === Number(button.dataset.to)));
  const outside = current < from || current >= to;
  jump(restart || (on && outside) ? from : current, restart || playing);
}
switches.forEach((button,i) => button.onclick = () => select(i));
$('play').onclick = () => nodes.length ? stop() : play();
$('back').onclick = () => jump(looping ? from : 0);
$('seek').oninput = event => {
  const t = Number(event.target.value);
  if (looping && (t < from || t >= to)) range(false,from,to);
  jump(t);
};
$('loop').onclick = () => range(!looping,from,to);
$('all').onclick = () => range(true,0,duration);
chapters.forEach(button => button.onclick = () => {
  const at = Number(button.dataset.from);
  range(true, at, Number(button.dataset.to), true);
});
for (const id of ['start','end']) {
  $(id).onchange = () => {
    const a = $('start').valueAsNumber, b = $('end').valueAsNumber;
    if (a >= 0 && b <= duration && b-a >= .099) range(true,a,b);
    else { $('start').value = from; $('end').value = to; }
  };
}
document.addEventListener('keydown',event => {
  if (event.altKey || event.ctrlKey || event.metaKey || event.repeat ||
      event.target.matches('input,textarea')) return;
  if (event.code === 'Space' && !event.target.matches('button,a')) {
    event.preventDefault();
    $('play').click();
  }
  if (event.code === 'KeyA' || event.code === 'KeyB') switches[Number(event.code === 'KeyB')].click();
});
function failed() {
  stop();
  $('status').textContent = '音源を再生できません。再読み込みするか、下の WAV をダウンロードしてください。';
}
async function load() {
  context = new AudioContext();
  const tracks = await Promise.all(links.map(async link => {
    const response = await fetch(link.href);
    if (!response.ok) throw Error('audio unavailable');
    return context.decodeAudioData(await response.arrayBuffer());
  }));
  if (tracks.some(track => track.numberOfChannels !== 2 || Math.abs(track.duration-duration) > .001))
    throw Error('track mismatch');
  buffers = tracks;
  $('status').textContent = '';
  for (const b of [ $('play'), ...chapters ]) b.disabled = false;
  draw();
  window.addEventListener('resize',draw);
}
chapters.forEach(button => button.disabled = true);
load().catch(failed);

for (const button of document.querySelectorAll('.choice button')) {
  button.onclick = async () => {
    const command = button.parentElement.querySelector('code').textContent;
    try {
      await navigator.clipboard.writeText(command);
      $('copied').textContent = command + ' をコピーしました。PR のコメント欄に貼り付けて投稿してください。';
    } catch {
      $('copied').textContent = 'コマンドを選択してコピーし、PR にコメントしてください。';
    }
  };
}
