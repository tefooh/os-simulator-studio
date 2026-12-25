import type { AppProps } from '@/kernel/types';

export default function SimulatorApp(_props: AppProps) {
  return (
    <iframe
      title="OS Simulator"
      src="http://127.0.0.1:4319/?embed=1"
      style={{ display: 'block', width: '100%', height: '100%', border: 0, background: '#fff' }}
    />
  );
}

