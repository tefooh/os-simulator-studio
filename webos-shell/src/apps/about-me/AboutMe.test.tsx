import { act, type ComponentType } from 'react';
import { createRoot, type Root } from 'react-dom/client';
import { afterEach, describe, expect, it } from 'vitest';
import '@/apps';
import { WindowContext, useWM, wm, type AppProps } from '@/kernel';
import { projects } from '@/data/project';
import AboutMe from './index';

(globalThis as { IS_REACT_ACT_ENVIRONMENT?: boolean }).IS_REACT_ACT_ENVIRONMENT = true; /** Marks this as an act() test environment so React does not warn about act() usage. */

let root: Root | null = null; /** React root of the currently mounted window component; unmounted in afterEach. */
let host: HTMLDivElement | null = null; /** DOM container the current window component renders into; removed in afterEach. */

/**
 * Opens a window for an app and renders its component into a fresh DOM host.
 *
 * Asks the window manager to open a new window with the given args, looks up
 * the resulting window record, then renders the component inside a
 * `WindowContext` provider (so kernel hooks like `useWindow()` resolve) within
 * `act()`. The created root and host are stored in the module-level `root` and
 * `host` variables so `afterEach` can unmount and remove them.
 *
 * @async
 * @param {string} appId - Registered app id to open a window for.
 * @param {ComponentType<AppProps>} Component - The app's window component to render.
 * @param {Record<string, unknown>} [args={}] - Launch args passed to the window (e.g. `{ tab: 'skills' }`).
 * @returns {Promise<{ id: string; host: HTMLDivElement }>} The new window id and the host element it rendered into.
 *
 * @example
 * const { host } = await mount('about-me', AboutMe, { tab: 'skills' });
 * host.querySelector('[role="tablist"]'); // the rendered tab bar
 */
async function mount(appId: string, Component: ComponentType<AppProps>, args: Record<string, unknown> = {}) {
  const id = wm.openWindow(appId, args)!;
  const win = useWM.getState().windows.find((w) => w.id === id)!;
  host = document.createElement('div');
  document.body.appendChild(host);
  root = createRoot(host);
  await act(async () => {
    root!.render(
      <WindowContext.Provider value={{ id, pid: win.pid, appId }}>
        <Component windowId={id} pid={win.pid} args={win.args} />
      </WindowContext.Provider>,
    );
  });
  return { id, host };
}

describe('Project Team app', () => {
  afterEach(async () => {
    await act(async () => root?.unmount());
    host?.remove();
    root = host = null;
  });

  it('shows Team 5 and the simulator modules', async () => {
    const { host } = await mount('about-me', AboutMe);
    expect(host.textContent).toContain('Team 5');
    for (const project of projects) expect(host.textContent).toContain(project.name);
  });

  it('opens the simulator from the team overview', async () => {
    const { host } = await mount('about-me', AboutMe);
    const button = [...host.querySelectorAll('button')].find((item) => item.textContent === 'Open OS Simulator')!;
    await act(async () => button.click());
    expect(useWM.getState().windows.some((window) => window.appId === 'os-simulator')).toBe(true);
  });
});

