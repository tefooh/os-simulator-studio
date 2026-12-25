if (new URLSearchParams(location.search).has('embed')) document.documentElement.classList.add('embedded');

const $ = (id) => document.getElementById(id);
const modules = {
  schedule: ['Staggered arrivals', 'Round Robin', 'CPU timeline', 'readScheduling()', 'Check quantum and process records', 'simulateScheduling()', 'printScheduling()'],
  paging: ['Address reference trace', 'FIFO & LRU', 'Page faults', 'readPaging()', 'Check address and page-table widths', 'simulatePaging()', 'printPaging()'],
  deadlock: ['Cycle with a blocked waiter', 'Wait-for graph', 'Deadlock classification', 'readDeadlock()', 'Check process and resource records', 'detectDeadlock()', 'printDeadlock()'],
};
const state = { module: 'schedule', baseline: null, request: null };
const colors = ['#c9dbff', '#cde8eb', '#e2dbfb', '#ffe1cb', '#cde4d6'];

function showConfig(config) {
  const lines = config.trimEnd().split(/\r?\n/).filter((line) => !line.startsWith('#'));
  $('config').replaceChildren();
  for (const line of lines) {
    const row = document.createElement(line.startsWith('rr_quantum ') ? 'mark' : 'div');
    row.textContent = line;
    $('config').append(row);
  }
}

function readSchedule(output) {
  const section = output.match(/RR \(quantum (\d+)\)\r?\nTimeline\r?\n([\s\S]+?)\r?\nProcess\t/);
  const comparison = output.match(/^RR\t\t([^\r\n]+)/m);
  if (!section || !comparison) throw new Error('Unexpected Round Robin output.');
  const segments = [...section[2].matchAll(/^\s+\[(\d+),(\d+)\) (.+)$/gm)].map(
    ([, start, end, job]) => ({ start: Number(start), end: Number(end), job }),
  );
  const [waiting, turnaround, response, , elapsed] = comparison[1].split('\t');
  return { quantum: Number(section[1]), segments, waiting, turnaround, response, elapsed: Number(elapsed) };
}

function timeline(run, current) {
  const group = document.createElement('div');
  group.className = 'timeline' + (current ? ' is-current' : '');
  const label = document.createElement('span');
  label.className = 'timeline-label';
  label.textContent = (current ? 'Current run' : 'Baseline') + ' · Quantum ' + run.quantum;
  const track = document.createElement('div');
  track.className = 'timeline-track';
  const axis = document.createElement('div');
  axis.className = 'axis';
  const jobs = [...new Set(run.segments.map(({ job }) => job))].sort();
  for (const { start, end, job } of run.segments) {
    const block = document.createElement('span');
    block.style.flex = (end - start) + ' 0 0';
    block.style.backgroundColor = job === 'P1' && start === 0
      ? '#1967da'
      : colors[jobs.indexOf(job) % colors.length];
    block.textContent = job;
    block.title = job + ' · ' + start + '–' + end;
    track.append(block);
  }
  for (const tick of [...run.segments.map(({ start }) => start), run.elapsed]) {
    const marker = document.createElement('span');
    marker.style.left = (tick / run.elapsed * 100) + '%';
    marker.textContent = tick;
    axis.append(marker);
  }
  group.append(label, track, axis);
  return group;
}

function showMetrics(entries) {
  $('metrics').replaceChildren(...entries.map(([label, value]) => {
    const div = document.createElement('div');
    const name = document.createElement('dt');
    const data = document.createElement('dd');
    name.textContent = label;
    data.textContent = value;
    div.append(name, data);
    return div;
  }));
}

function showSchedule(run) {
  if (run.quantum === 2) state.baseline = run;
  const comparing = run.quantum !== 2 && state.baseline;
  const first = run.segments[0];
  const duration = first.end - first.start;
  const baseline = comparing && state.baseline.segments[0];
  const change = document.createElement('strong');
  change.textContent = (comparing ? (baseline.end - baseline.start) + ' → ' : '') + duration + ' units';
  const label = document.createElement('span');
  label.textContent = first.job + '’s first CPU slice';
  $('comparison').replaceChildren(change, label);
  $('chart').replaceChildren(
    ...(comparing ? [timeline(state.baseline, false)] : []),
    timeline(run, true),
  );
  $('elapsed').textContent = '0–' + run.elapsed + ' time units';
  showMetrics([['Mean waiting', run.waiting], ['Mean turnaround', run.turnaround], ['Mean response', run.response]]);
}

function setModule(module) {
  state.module = module;
  document.querySelectorAll('[data-module]').forEach((button) => {
    if (button.dataset.module === module) button.setAttribute('aria-current', 'page');
    else button.removeAttribute('aria-current');
  });
  const ids = ['module-context', 'module-title', 'results-title', 'reader', 'validation', 'engine', 'printer'];
  ids.forEach((id, index) => { $(id).textContent = modules[module][index]; });
  $('quantum-selector').hidden = module !== 'schedule';
  $('reset').hidden = module !== 'schedule';
  $('config').replaceChildren();
  $('command').textContent = '';
  $('filename').textContent = 'Loading input…';
  $('output-details').open = module !== 'schedule';
  run();
}

async function run() {
  state.request?.abort();
  const request = new AbortController();
  state.request = request;
  const { module } = state;
  const params = new URLSearchParams({ module });
  if (module === 'schedule') params.set('quantum', document.forms.controls.elements.quantum.value);
  $('run').disabled = true;
  $('status').classList.remove('error');
  $('status').textContent = 'Running C++ simulator…';
  $('elapsed').textContent = '';
  $('chart').replaceChildren();
  $('metrics').replaceChildren();
  $('comparison').replaceChildren();
  $('output').textContent = '';
  const stages = [...document.querySelectorAll('.pipeline li')];
  stages.forEach((stage) => stage.classList.remove('done'));
  try {
    const response = await fetch('/api/run?' + params, { signal: request.signal });
    if (!response.headers.get('content-type')?.includes('application/json')) {
      throw new Error((await response.text()) || 'Simulator run failed.');
    }
    const data = await response.json();
    if (request.signal.aborted) return;
    if (data.config) {
      showConfig(data.config);
      $('filename').textContent = data.file;
      $('command').textContent = 'os_sim ' + module + ' ' + data.file;
    }
    if (!response.ok) throw new Error(data.error || 'Simulator run failed.');
    $('output').textContent = data.output.trim();
    if (module === 'schedule') showSchedule(readSchedule(data.output));
    else $('output-details').open = true;
    stages.forEach((stage, index) => {
      stage.style.setProperty('--step', index);
      stage.classList.add('done');
    });
    $('status').textContent = '';
  } catch (error) {
    if (request.signal.aborted) return;
    $('status').classList.add('error');
    $('status').textContent = error.message;
  } finally {
    if (!request.signal.aborted) $('run').disabled = false;
  }
}

document.querySelectorAll('[data-module]').forEach((button) =>
  button.addEventListener('click', () => setModule(button.dataset.module)),
);
$('controls').addEventListener('submit', (event) => {
  event.preventDefault();
  run();
});
$('reset').addEventListener('click', () => {
  $('controls').reset();
  $('output-details').open = false;
  run();
});
$('fullscreen').addEventListener('click', toggleFullscreen);
const clock = new Intl.DateTimeFormat(undefined, { weekday: 'short', hour: 'numeric', minute: '2-digit' });
const updateClock = () => { $('clock').textContent = clock.format(new Date()); };
updateClock();
setInterval(updateClock, 15000);
setModule('schedule');



const simulatorWindow = $('window');
const titlebar = $('titlebar');
let drag = null;
let windowOffset = { x: 0, y: 0 };

function moveWindow(x, y) {
  windowOffset = { x, y };
  simulatorWindow.style.setProperty('--window-x', x + 'px');
  simulatorWindow.style.setProperty('--window-y', y + 'px');
}

function focusSimulator() {
  simulatorWindow.focus({ preventScroll: true });
  simulatorWindow.scrollIntoView({ block: 'nearest' });
  simulatorWindow.classList.remove('is-focused');
  requestAnimationFrame(() => simulatorWindow.classList.add('is-focused'));
}

function toggleFullscreen() {
  if (document.fullscreenElement) document.exitFullscreen();
  else if (document.fullscreenEnabled) simulatorWindow.requestFullscreen();
}

titlebar.addEventListener('pointerdown', (event) => {
  if (event.button !== 0 || event.target.closest('button') || document.fullscreenElement ||
      !matchMedia('(min-width: 781px) and (pointer: fine)').matches) return;
  drag = {
    id: event.pointerId, x: event.clientX, y: event.clientY,
    origin: windowOffset, bounds: simulatorWindow.getBoundingClientRect(),
  };
  titlebar.setPointerCapture(event.pointerId);
  titlebar.classList.add('is-dragging');
});

titlebar.addEventListener('pointermove', (event) => {
  if (!drag || event.pointerId !== drag.id) return;
  const dx = Math.max(12 - drag.bounds.left, Math.min(
    innerWidth - 12 - drag.bounds.right, event.clientX - drag.x,
  ));
  const dy = Math.max(38 - drag.bounds.top, Math.min(
    innerHeight - 100 - drag.bounds.top, event.clientY - drag.y,
  ));
  moveWindow(drag.origin.x + dx, drag.origin.y + dy);
});

titlebar.addEventListener('lostpointercapture', () => {
  drag = null;
  titlebar.classList.remove('is-dragging');
});
titlebar.addEventListener('dblclick', (event) => {
  if (!event.target.closest('button')) toggleFullscreen();
});
window.addEventListener('resize', () => moveWindow(0, 0));

const desktopActions = {
  focus: focusSimulator,
  center() {
    moveWindow(0, 0);
    focusSimulator();
  },
  fullscreen: toggleFullscreen,
  run() {
    focusSimulator();
    $('controls').requestSubmit();
  },
  reset() {
    $('controls').reset();
    if (state.module === 'schedule') $('reset').click();
    else setModule('schedule');
    focusSimulator();
  },
  config() {
    const config = $('config-card');
    config.focus({ preventScroll: true });
    config.scrollIntoView({ block: 'nearest' });
  },
  output() {
    const output = $('output-details');
    output.open = !output.open;
    output.querySelector('summary').focus({ preventScroll: true });
    if (output.open) output.scrollIntoView({ block: 'nearest' });
  },
};

const desktopMenus = [...document.querySelectorAll('.desktop-menu')];
document.addEventListener('click', (event) => {
  const action = event.target.closest('[data-desktop-action]');
  for (const menu of desktopMenus) {
    if (action || !menu.contains(event.target)) menu.open = false;
  }
  if (action) desktopActions[action.dataset.desktopAction]();
});
document.addEventListener('keydown', (event) => {
  if (event.key !== 'Escape') return;
  const menu = desktopMenus.find((item) => item.open);
  if (menu) {
    menu.open = false;
    menu.querySelector('summary').focus();
  }
});

