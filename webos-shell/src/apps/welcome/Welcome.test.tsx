import { act } from 'react';
import { createRoot, type Root } from 'react-dom/client';
import { afterEach, beforeEach, describe, expect, it } from 'vitest';
import '@/apps';
import { useWM, wm } from '@/kernel';
import Help from './index';

(globalThis as { IS_REACT_ACT_ENVIRONMENT?: boolean }).IS_REACT_ACT_ENVIRONMENT = true;

describe('Simulator Help', () => {
  let host: HTMLDivElement;
  let root: Root;

  beforeEach(async () => {
    host = document.createElement('div');
    document.body.appendChild(host);
    root = createRoot(host);
    await act(async () => root.render(<Help windowId="help" pid={1} args={{}} />));
  });

  afterEach(async () => {
    await act(async () => root.unmount());
    host.remove();
    wm.killAll();
  });

  it('explains the three simulator modules', () => {
    expect(host.querySelector('h1')?.textContent).toBe('Simulator Help');
    expect([...host.querySelectorAll('h2')].map((heading) => heading.textContent)).toEqual([
      'CPU Scheduling', 'Virtual Memory', 'Deadlock',
    ]);
  });

  it('opens the simulator from Help', async () => {
    await act(async () => host.querySelector('button')!.click());
    expect(useWM.getState().windows.some((window) => window.appId === 'os-simulator')).toBe(true);
  });
});
