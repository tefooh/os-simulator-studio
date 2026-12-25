import type { AppProps } from '@/kernel/types';
import { wm } from '@/kernel/wm';

export default function Help(_props: AppProps) {
  return (
    <main style={{ height: '100%', overflow: 'auto', padding: '32px 28px', color: 'inherit', lineHeight: 1.6 }}>
      <p style={{ opacity: .7 }}>OS Simulator · Team 5</p>
      <h1>Simulator Help</h1>
      <p>Open OS Simulator from the Dock, then select a module.</p>
      <h2>CPU Scheduling</h2>
      <p>Select a time quantum and run the simulator to compare Round Robin timelines.</p>
      <h2>Virtual Memory</h2>
      <p>Inspect FIFO and LRU page replacement results for the included address references.</p>
      <h2>Deadlock</h2>
      <p>Inspect the wait-for graph and the classification of deadlocked and blocked processes.</p>
      <button onClick={() => wm.launch('os-simulator')}>Open OS Simulator</button>
    </main>
  );
}

