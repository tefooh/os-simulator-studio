import { execFile, spawn } from 'node:child_process';
import { createServer } from 'node:http';
import { mkdtemp, readFile, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { promisify } from 'node:util';

const runFile = promisify(execFile);
const dashboard = dirname(fileURLToPath(import.meta.url));
const project = dirname(dashboard);
const host = '127.0.0.1';
const port = Number(process.env.OS_SIM_PORT || 4319);
const desktopOrigin = 'http://127.0.0.1:4320';
const maxConcurrentRuns = 4;
let activeRuns = 0;
const executable = process.env.OS_SIM_EXE
  ? resolve(process.env.OS_SIM_EXE)
  : join(dashboard, 'build', process.platform === 'win32' ? 'os_sim.exe' : 'os_sim');

const examples = {
  schedule: 'sched_staggered.txt',
  paging: 'paging_demo.txt',
  deadlock: 'deadlock_tail.txt',
};

const files = new Map([
  ['/', ['index.html', 'text/html; charset=utf-8']],
  ['/style.css', ['style.css', 'text/css; charset=utf-8']],
  ['/app.js', ['app.js', 'text/javascript; charset=utf-8']],
  ['/fonts/Outfit.ttf', ['fonts/Outfit.ttf', 'font/ttf']],
  ['/fonts/Parkinsans.ttf', ['fonts/Parkinsans.ttf', 'font/ttf']],
]);

async function simulate(module, quantum) {
  const config = await readFile(join(project, 'inputs', examples[module]), 'utf8');
  const scratch = module === 'schedule' && quantum !== null
    ? await mkdtemp(join(tmpdir(), 'os-sim-'))
    : null;
  const input = scratch ? join(scratch, examples[module]) : join(project, 'inputs', examples[module]);
  try {
    const usedConfig = scratch
      ? config.replace(/^rr_quantum[ \t]+\S+/m, 'rr_quantum ' + quantum)
      : config;
    if (scratch) await writeFile(input, usedConfig, 'utf8');

    try {
      const { stdout } = await runFile(executable, [module, input], {
        cwd: project, timeout: 5000, windowsHide: true,
      });
      return { config: usedConfig, output: stdout };
    } catch (error) {
      if (typeof error.code !== 'number' || !error.stderr) throw error;
      return { config: usedConfig, error: error.stderr.split(input).join(examples[module]).trim() };
    }
  } finally {
    if (scratch) await rm(scratch, { recursive: true, force: true });
  }
}

const server = createServer(async (request, response) => {
  try {
    const localAuthority = `${host}:${server.address().port}`;
    if (request.headers.host !== localAuthority && request.headers.host !== `localhost:${server.address().port}`) {
      response.writeHead(421).end('Use the local dashboard address.');
      return;
    }
    const url = new URL(request.url, `http://${localAuthority}`);
    response.setHeader('X-Content-Type-Options', 'nosniff');
    if (request.method !== 'GET') {
      response.writeHead(405, { Allow: 'GET' }).end();
      return;
    }
    if (url.pathname === '/api/run') {
      const module = url.searchParams.get('module');
      const quantum = url.searchParams.get('quantum');
      if (!Object.hasOwn(examples, module) || (quantum !== null && (
        module !== 'schedule' || !/^[0-9]{1,6}$/.test(quantum) || Number(quantum) === 0
      ))) {
        response.writeHead(400).end('Unknown preset or invalid quantum.');
        return;
      }
      const fetchSite = request.headers['sec-fetch-site'];
      if ((fetchSite && fetchSite !== 'same-origin' && fetchSite !== 'none') || request.headers.origin) {
        response.writeHead(403).end('Run simulations from the local dashboard.');
        return;
      }
      if (activeRuns >= maxConcurrentRuns) {
        response.writeHead(503, { 'Retry-After': '1' }).end('The simulator is busy. Try again shortly.');
        return;
      }
      activeRuns += 1;
      try {
        const result = await simulate(module, quantum);
        response.writeHead(result.error ? 422 : 200, {
          'Content-Type': 'application/json', 'Cache-Control': 'no-store',
        }).end(JSON.stringify({ ...result, file: examples[module] }));
      } finally {
        activeRuns -= 1;
      }
      return;
    }
    const file = files.get(url.pathname);
    if (!file) {
      response.writeHead(404).end();
      return;
    }
    const [name, type] = file;
    const content = await readFile(join(dashboard, 'public', name));
    if (name === 'index.html') {
      response.setHeader('Content-Security-Policy', [
        "default-src 'self'", "img-src 'self' data:", "object-src 'none'", "base-uri 'none'",
        `frame-ancestors 'self' ${desktopOrigin}`,
      ].join('; '));
    }
    response.writeHead(200, { 'Content-Type': type }).end(content);
  } catch (error) {
    console.error(error.message);
    response.writeHead(500, { 'Content-Type': 'application/json' })
      .end(JSON.stringify({ error: 'The simulator could not run. Check the local server console.' }));
  }
});

server.listen(port, host, () => {
  const url = `http://${host}:${server.address().port}`;
  console.log('OS Simulator Studio · ' + url);
  if (process.argv.includes('--open') && process.platform === 'win32') {
    const browser = spawn('rundll32.exe', ['url.dll,FileProtocolHandler', url], {
      stdio: 'ignore', windowsHide: true,
    });
    browser.on('error', (error) => console.error(error.message));
    browser.unref();
  }
});


