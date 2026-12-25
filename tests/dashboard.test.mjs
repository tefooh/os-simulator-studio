import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { readFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { createInterface } from 'node:readline';
import { after, before, test } from 'node:test';

let server;
let base;

before(async () => {
  const executable = process.platform === 'win32' ? 'os_sim.exe' : 'os_sim';
  server = spawn(process.execPath, ['dashboard/server.mjs'], {
    env: { ...process.env, OS_SIM_PORT: '0', OS_SIM_EXE: process.env.OS_SIM_EXE || resolve('build', executable) },
    stdio: ['ignore', 'pipe', 'inherit'],
  });
  const log = createInterface({ input: server.stdout });
  const ready = once(log, 'line');
  const exited = once(server, 'exit').then(([code]) => { throw new Error(`Dashboard exited with code ${code}`); });
  const [line] = await Promise.race([ready, exited]);
  base = line.match(/http:\/\/127\.0\.0\.1:\d+/)?.[0];
  assert.ok(base, line);
  log.close();
}, { timeout: 10_000 });

after(async () => {
  if (server?.kill()) await once(server, 'exit');
});

test('runs the three native presets and preserves the scheduling fixture', async () => {
  const original = await readFile('inputs/sched_staggered.txt', 'utf8');
  for (const [query, output] of [
    ['module=schedule&quantum=4', /RR \(quantum 4\)/],
    ['module=paging', /address=513 page=2 offset=1/],
    ['module=deadlock', /Blocked behind a cycle: P3/],
  ]) {
    const response = await fetch(`${base}/api/run?${query}`);
    assert.equal(response.status, 200);
    const result = await response.json();
    assert.match(result.output, output);
    if (query.includes('quantum')) assert.match(result.config, /^rr_quantum 4$/m);
  }
  assert.equal(await readFile('inputs/sched_staggered.txt', 'utf8'), original);
});

test('rejects unsupported presets and invalid quantum values', async () => {
  for (const query of ['module=unknown', 'module=schedule&quantum=0', 'module=paging&quantum=4']) {
    const response = await fetch(`${base}/api/run?${query}`);
    assert.equal(response.status, 400);
    await response.text();
  }
});
